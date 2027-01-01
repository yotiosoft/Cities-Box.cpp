mod city_map;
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

use crate::citymap::ffi;
pub(crate) use demand::tile_happiness;
use time_control::TimeControl;
use weather::WeatherCycle;

// 保存・読み込みでやりとりする値。時刻制御と天候の実行時状態は含めない。
pub(crate) struct SimulationSaveState {
    pub(crate) time: ffi::TimeStruct,
    pub(crate) population: i32,
    pub(crate) money: i32,
    pub(crate) temperature: i32,
    pub(crate) demand: ffi::RCOIFstruct,
    pub(crate) budget: ffi::BudgetSettings,
    pub(crate) tax: ffi::TaxSettings,
}

pub(crate) struct SimulationState {
    time_control: TimeControl,
    time: ffi::TimeStruct,
    population: i32,
    monthly_history: Vec<ffi::MonthlyCityRecord>,
    monthly_history_revision: u64,
    money: i32,
    temperature: i32,
    weather: WeatherCycle,
    demand: ffi::RCOIFstruct,
    budget_police: i32,
    budget_fire: i32,
    budget_post: i32,
    budget_education: i32,
    tax_residential: f64,
    tax_commercial: f64,
    tax_office: f64,
    tax_industrial: f64,
    tax_farm: f64,
}
