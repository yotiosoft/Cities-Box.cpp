use super::{SimulationState, demand::average_happiness, finance::count_workers};
use crate::citymap::{RustCityMap, ffi};

impl SimulationState {
    fn city_statistics(
        &self,
        residential_tiles: &[ffi::ResidentialTileState],
        work_place_tiles: &[ffi::WorkPlaceTileState],
        demand_tiles: &[ffi::DemandTileState],
    ) -> (ffi::CityStatistics, i64) {
        let mut male_population = 0i32;
        let mut female_population = 0i32;
        for tile in residential_tiles {
            for gender in tile.genders.iter().take(tile.residents.max(0) as usize) {
                match gender.as_str() {
                    "m" | "male" => male_population = male_population.saturating_add(1),
                    "f" | "female" => female_population = female_population.saturating_add(1),
                    _ => {}
                }
            }
        }
        let workers = count_workers(work_place_tiles);
        (
            ffi::CityStatistics {
                population: self.population,
                male_population,
                female_population,
                money: self.money,
                approval: average_happiness(demand_tiles),
                commercial_workers: workers.commercial,
                office_workers: workers.office,
                industrial_workers: workers.industrial,
                farm_workers: workers.farm,
            },
            workers.public,
        )
    }

    pub(super) fn record_month(
        &mut self,
        residential_tiles: &[ffi::ResidentialTileState],
        work_place_tiles: &[ffi::WorkPlaceTileState],
        demand_tiles: &[ffi::DemandTileState],
    ) {
        let (year, month) = (self.time.year, self.time.month);
        let Err(index) = self
            .monthly_history
            .binary_search_by_key(&(year, month), |record| (record.year, record.month))
        else {
            return;
        };
        let (statistics, _) =
            self.city_statistics(residential_tiles, work_place_tiles, demand_tiles);
        self.monthly_history.insert(
            index,
            ffi::MonthlyCityRecord {
                year,
                month,
                statistics,
            },
        );
        self.monthly_history_revision += 1;
    }

    pub(crate) fn replace_monthly_history(&mut self, mut history: Vec<ffi::MonthlyCityRecord>) {
        history.sort_by_key(|record| (record.year, record.month));
        history.dedup_by_key(|record| (record.year, record.month));
        self.monthly_history = history;
        self.monthly_history_revision += 1;
    }
}

impl RustCityMap {
    pub(crate) fn city_information(
        &self,
        residential_tiles: &[ffi::ResidentialTileState],
        work_place_tiles: &[ffi::WorkPlaceTileState],
        demand_tiles: &[ffi::DemandTileState],
    ) -> ffi::CityInformation {
        let (statistics, public_workers) =
            self.simulation
                .city_statistics(residential_tiles, work_place_tiles, demand_tiles);
        ffi::CityInformation {
            city_name: self.city_name.clone(),
            mayor_name: self.mayor_name.clone(),
            statistics,
            public_workers,
        }
    }

    pub(crate) fn monthly_history_revision(&self) -> u64 {
        self.simulation.monthly_history_revision
    }

    pub(crate) fn monthly_history(&self) -> Vec<ffi::MonthlyCityRecord> {
        self.simulation.monthly_history.clone()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::simulation::{
        employment::{COMMERCIAL, PUBLIC},
        test_support::{FixedRandom, advance, residential_tile, state_at},
    };

    fn workplace(kind: i32, serial_number: i32, workers: i32) -> ffi::WorkPlaceTileState {
        ffi::WorkPlaceTileState {
            x: 0,
            y: 0,
            kind,
            serial_number,
            maximum_capacity: 50,
            workers,
        }
    }

    #[test]
    fn statistics_include_unknown_gender_in_total_and_count_each_facility_once() {
        let mut state = SimulationState::new();
        state.population = 8;
        let mut home = residential_tile(6, 8);
        home.genders = ["m", "male", "female", "unknown"]
            .map(String::from)
            .to_vec();
        let mut second_home = residential_tile(2, 2);
        second_home.genders = ["f", "m", "f"].map(String::from).to_vec();
        let workplaces = [
            workplace(COMMERCIAL, 1, 4),
            ffi::WorkPlaceTileState {
                x: 1,
                ..workplace(COMMERCIAL, 1, 4)
            },
            workplace(COMMERCIAL, 2, 5),
            workplace(PUBLIC, 3, 3),
            ffi::WorkPlaceTileState {
                y: 1,
                ..workplace(PUBLIC, 3, 3)
            },
        ];
        let demand = [
            ffi::DemandTileState {
                land_price: 200,
                crime_rate: 0,
                education_rate: 0,
                noise_rate: 0,
            },
            ffi::DemandTileState {
                land_price: 0,
                crime_rate: 0,
                education_rate: 0,
                noise_rate: 0,
            },
        ];

        let (statistics, public_workers) =
            state.city_statistics(&[home, second_home], &workplaces, &demand);
        assert_eq!(statistics.population, 8);
        assert_eq!(statistics.male_population, 3);
        assert_eq!(statistics.female_population, 2);
        assert_eq!(statistics.commercial_workers, 9);
        assert_eq!(public_workers, 3);
        assert_eq!(statistics.approval, 20);
    }

    #[test]
    fn records_each_crossed_month_after_its_finances_and_daily_updates() {
        let mut state = state_at(2024, 1, 31, 23, 59);
        let mut homes = [residential_tile(1, 1)];
        let mut workplaces = [workplace(COMMERCIAL, 1, 0)];
        homes[0].work_place_kinds.push(COMMERCIAL);
        homes[0].work_place_serial_numbers.push(1);
        state.money = -20;

        state.update_world_with_source(
            30 * 24 * 60 + 1,
            &mut homes,
            &mut workplaces,
            &mut [],
            &[],
            &[],
            &mut FixedRandom::new([]),
        );

        let records: Vec<_> = state
            .monthly_history
            .iter()
            .map(|record| {
                let stats = record.statistics;
                (
                    record.year,
                    record.month,
                    stats.population,
                    stats.commercial_workers,
                    stats.money,
                )
            })
            .collect();
        // Each monthly settlement collects 7 from one resident and 7 from one worker.
        assert_eq!(records, [(2024, 2, 1, 1, -6), (2024, 3, 1, 1, 8)]);
        assert_eq!(state.monthly_history_revision, 2);
    }

    #[test]
    fn opening_a_city_or_updating_within_the_same_month_does_not_add_records() {
        let mut state = state_at(2024, 1, 1, 0, 0);
        advance(&mut state, 24 * 60);
        assert!(state.monthly_history.is_empty());

        advance(&mut state, 30 * 24 * 60);
        let first = state.monthly_history[0];
        advance(&mut state, 5 * 24 * 60);
        state.money += 1;
        state.record_month(&[], &[], &[]);
        assert_eq!(state.monthly_history, [first]);
        assert_eq!(state.monthly_history_revision, 1);
    }
}
