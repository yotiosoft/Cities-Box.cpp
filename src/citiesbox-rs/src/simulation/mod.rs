mod demand;
mod employment;
mod finance;
mod population;
mod random;
mod state;
mod statistics;
mod temperature;
mod time;
mod time_control;
mod weather;

#[cfg(test)]
mod test_support;

use crate::citymap::{RustCityMap, ffi};
pub(crate) use demand::tile_happiness;
use random::{RandomSimulationSource, SimulationRandomSource};
pub(crate) use state::SimulationState;
pub(crate) use state::normalize_budget;
pub(crate) use state::normalize_tax;

impl RustCityMap {
    pub(crate) fn consume_elapsed_time(&mut self, elapsed_ns: u64) -> i32 {
        self.simulation.time_control.consume_elapsed(elapsed_ns)
    }

    pub(crate) fn toggle_simulation_pause(&mut self) {
        self.simulation.time_control.paused = !self.simulation.time_control.paused;
    }

    pub(crate) fn cycle_simulation_speed(&mut self) {
        self.simulation.time_control.cycle_speed();
    }

    #[cfg(test)]
    pub(crate) fn set_simulation_speed(&mut self, speed: ffi::SimulationSpeed) {
        self.simulation.time_control.speed = speed;
    }

    pub(crate) fn simulation_snapshot(&self) -> ffi::SimulationSnapshot {
        self.simulation.snapshot()
    }

    pub(crate) fn set_finance_settings(
        &mut self,
        budget: ffi::BudgetSettings,
        tax: ffi::TaxSettings,
    ) -> ffi::SimulationSnapshot {
        self.simulation.set_finance_settings(budget, tax);
        self.simulation.snapshot()
    }

    pub(crate) fn charge_construction_cost(&mut self) {
        self.simulation.charge_construction_cost();
    }

    pub(crate) fn will_run_daily_update(&self, minutes_delta: i32) -> bool {
        let mut time = self.simulation.time.clone();
        time.advance_clock(minutes_delta) > 0
    }

    // Stop at midnight so C++ can apply this step's map changes and hand them
    // back for serialization before Rust advances to another date.
    pub(crate) fn simulation_step_minutes(&self, minutes: i32) -> i32 {
        if self.simulation.time_control.paused || self.autosave.pending.is_some() {
            return 0;
        }
        if self.autosave.enabled {
            return minutes.min(self.simulation.time.minutes_to_next_month());
        }
        minutes
    }

    // C++が所有する現在の住宅タイルを値として受け取り、更新結果を返す。
    // 保存用のRustマップ写像は参照しないため、古いマップ状態では計算しない。
    #[allow(clippy::too_many_arguments)]
    pub(crate) fn update_world(
        &mut self,
        minutes_delta: i32,
        mut residential_tiles: Vec<ffi::ResidentialTileState>,
        mut work_place_tiles: Vec<ffi::WorkPlaceTileState>,
        mut school_tiles: Vec<ffi::SchoolTileState>,
        demand_tiles: Vec<ffi::DemandTileState>,
        special_demand: ffi::SpecialDemandState,
        simulation_objects: Vec<ffi::SimulationObjectState>,
        zoning: ffi::ZoningInputs,
    ) -> ffi::SimulationUpdate {
        let consumed_minutes = self.simulation_step_minutes(minutes_delta);
        let previous_month = (self.simulation.time.year, self.simulation.time.month);
        let minutes_delta = consumed_minutes;
        let mut random = RandomSimulationSource::new();
        let zoning_rounds = self.zoning_rounds(minutes_delta);
        self.simulation.update_world_with_demand_inputs(
            minutes_delta,
            &mut residential_tiles,
            &mut work_place_tiles,
            &mut school_tiles,
            &demand_tiles,
            &special_demand,
            &simulation_objects,
            &mut random,
        );
        if self.change_weather {
            self.simulation.weather.advance(minutes_delta);
        }
        let zone_buildings =
            self.grow_zones(zoning_rounds, zoning, |upper| random.random_below(upper));
        let month = (self.simulation.time.year, self.simulation.time.month);
        if self.autosave.enabled && month != previous_month {
            self.autosave.pending = Some(month);
        }
        ffi::SimulationUpdate {
            consumed_minutes,
            snapshot: self.simulation.snapshot(),
            residential_tiles,
            work_place_tiles,
            school_tiles,
            zone_buildings,
        }
    }
}
