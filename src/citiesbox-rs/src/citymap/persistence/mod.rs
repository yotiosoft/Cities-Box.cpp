mod load;
mod save;
#[cfg(test)]
mod tests;

use super::ffi;
#[cfg(all(test, not(target_os = "emscripten")))]
pub(super) use load::xor_bytes;
pub(super) use save::atomic_write_with_backup;
#[cfg(any(test, target_os = "emscripten"))]
pub(super) use save::sidecar_path;
use serde::{Deserialize, Serialize};
use std::collections::HashMap;

fn default_enabled() -> bool {
    true
}

// セーブデータ用の構造体（serde用）
#[derive(Serialize, Deserialize, Debug)]
pub(super) struct SaveDataJson {
    #[serde(rename = "Version")]
    version: i32,
    #[serde(rename = "Zoning_Reservation_Version", default)]
    zoning_reservation_version: Option<u32>,
    #[serde(rename = "Addon_Set")]
    addon_set: String,
    #[serde(rename = "City_Name")]
    city_name: String,
    #[serde(rename = "City_ID", default, skip_serializing_if = "Option::is_none")]
    city_id: Option<String>,
    #[serde(rename = "Mayor_Name")]
    mayor_name: String,
    #[serde(rename = "Total_Population")]
    total_population: i32,
    #[serde(rename = "Change_Weather", default = "default_enabled")]
    change_weather: bool,
    #[serde(rename = "Temperature")]
    temperature: i32,
    #[serde(rename = "Dark_on_Night", default = "default_enabled")]
    dark_on_night: bool,
    #[serde(rename = "Map_size")]
    map_size: MapSizeJson,
    #[serde(rename = "Time")]
    time: TimeJson,
    #[serde(rename = "Demand")]
    demand: DemandJson,
    #[serde(rename = "Money")]
    money: i32,
    #[serde(rename = "Monthly_History", default)]
    monthly_history: Vec<MonthlyCityRecordJson>,
    #[serde(rename = "Budget")]
    budget: BudgetJson,
    #[serde(rename = "Tax")]
    tax: TaxJson,
    #[serde(rename = "Objects")]
    objects: Vec<ObjectEntryJson>,
    #[serde(rename = "Map")]
    map: Vec<Vec<TileJson>>,
}

// --- 基本プロパティ用 ---
#[derive(Serialize, Deserialize, Debug)]
struct MapSizeJson {
    width: i32,
    height: i32,
}

#[derive(Serialize, Deserialize, Debug)]
struct TimeJson {
    year: i32,
    month: i32,
    date: i32,
    hour: i32,
    minutes: i32,
}

#[derive(Serialize, Deserialize, Debug)]
struct DemandJson {
    residential: f64,
    commercial: f64,
    office: f64,
    industrial: f64,
    farm: f64,
}

#[derive(Serialize, Deserialize, Debug)]
struct BudgetJson {
    police: i32,
    fire_depertment: i32, // C++側のスペルミス（depertment）に合わせる
    post_office: i32,
    education: i32,
}

#[derive(Serialize, Deserialize, Debug)]
struct TaxJson {
    residential: f64,
    commercial: f64,
    office: f64,
    industrial: f64,
    farm: f64,
}

// --- オブジェクト管理用 (m_objects) ---
#[derive(Serialize, Deserialize, Debug)]
struct ObjectEntryJson {
    #[serde(rename = "objectID")]
    object_id: i32,
    addon_name: String,
    original_name: String,
    #[serde(rename = "typeID")]
    type_id: String,
    #[serde(rename = "directionID")]
    direction_id: String,
    origin_coordinate: CoordinateJson,
    visible: bool,
}

// --- タイルデータ用 (m_tiles[y][x]) ---
#[derive(Serialize, Deserialize, Debug)]
struct TileJson {
    coordinate: CoordinateJson,
    objects: Vec<TileObjectJson>,
    residents: i32,
    workers: WorkersJson,
    students: i32,
    rate: HashMap<String, i32>, // 存在する値のみ保存
    age: Vec<i32>,
    gender: Vec<String>,
    work_places: Vec<WorkPlaceJson>,
    school: Vec<SchoolJson>,
    reservation: i32,
    original_name: String,
}

#[derive(Serialize, Deserialize, Debug)]
struct TileObjectJson {
    #[serde(rename = "objectID")]
    object_id: i32,
    relative_coordinate: CoordinateJson,
    visible: bool,
}

#[derive(Serialize, Deserialize, Debug)]
struct CoordinateJson {
    x: i32,
    y: i32,
}

#[derive(Serialize, Deserialize, Debug)]
struct WorkersJson {
    commercial: i32,
    office: i32,
    industrial: i32,
    farm: i32,
    public: i32,
}

#[derive(Serialize, Deserialize, Debug)]
struct WorkPlaceJson {
    work_kind: i32,
    serial_number: i32,
}

#[derive(Serialize, Deserialize, Debug)]
struct SchoolJson {
    school_kind: i32,
    serial_number: i32,
}

#[derive(Serialize, Deserialize, Debug)]
struct MonthlyCityRecordJson {
    year: i32,
    month: i32,
    #[serde(with = "CityStatisticsJson")]
    statistics: ffi::CityStatistics,
}

#[derive(Serialize, Deserialize)]
#[serde(remote = "ffi::CityStatistics")]
struct CityStatisticsJson {
    population: i32,
    male_population: i32,
    female_population: i32,
    money: i32,
    approval: i32,
    commercial_workers: i64,
    office_workers: i64,
    industrial_workers: i64,
    farm_workers: i64,
}

impl From<ffi::MonthlyCityRecord> for MonthlyCityRecordJson {
    fn from(record: ffi::MonthlyCityRecord) -> Self {
        Self {
            year: record.year,
            month: record.month,
            statistics: record.statistics,
        }
    }
}

impl From<MonthlyCityRecordJson> for ffi::MonthlyCityRecord {
    fn from(record: MonthlyCityRecordJson) -> Self {
        Self {
            year: record.year,
            month: record.month,
            statistics: record.statistics,
        }
    }
}

pub(super) fn read_save_time(bytes: &[u8]) -> Option<ffi::TimeStruct> {
    #[derive(Deserialize)]
    struct Header {
        #[serde(rename = "Time")]
        time: TimeJson,
    }

    let json = load::xor_bytes(bytes, b"citiesboxmapdatafilexor");
    let time = serde_json::from_slice::<Header>(&json).ok()?.time;
    Some(ffi::TimeStruct {
        year: time.year,
        month: time.month,
        date: time.date,
        hour: time.hour,
        minutes: time.minutes,
    })
}
