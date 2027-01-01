use super::ffi;
use std::collections::HashMap;

// タイルデータ
#[derive(Clone)]
pub(super) struct RustTile {
    pub(super) residents: i32,
    pub(super) workers_commercial: i32,
    pub(super) workers_office: i32,
    pub(super) workers_industrial: i32,
    pub(super) workers_farm: i32,
    pub(super) workers_public: i32,
    pub(super) students: i32,
    pub(super) reservation: i32,
    pub(super) original_name: String,

    // 存在するレート名とその値 (UnitaryTools::rateIDToRateName 相当)
    pub(super) rate: HashMap<String, i32>,

    // 配列データ
    pub(super) age: Vec<i32>,
    pub(super) gender: Vec<String>,
    pub(super) work_places: Vec<RustWorkPlace>,
    pub(super) schools: Vec<RustSchool>,

    // タイル上のオブジェクト情報 (ObjectStruct相当)
    pub(super) object_structs: Vec<RustTileObjectReference>,
}

impl Default for RustTile {
    fn default() -> Self {
        Self {
            residents: 0,
            workers_commercial: 0,
            workers_office: 0,
            workers_industrial: 0,
            workers_farm: 0,
            workers_public: 0,
            students: 0,
            reservation: ffi::ZoneKind::None.repr,
            original_name: String::new(),
            rate: HashMap::new(),
            age: Vec::new(),
            gender: Vec::new(),
            work_places: Vec::new(),
            schools: Vec::new(),
            object_structs: Vec::new(),
        }
    }
}

pub(super) struct RustObject {
    pub(super) addon_name_en: String,
    pub(super) original_name: String,
    pub(super) type_id: String,
    pub(super) direction_id: String,
    pub(super) origin_coordinate: [i32; 2],
    pub(super) visible: bool,
}

impl RustObject {
    // アドオンの英語名を取得
    pub(super) fn get_addon_name_en(&self) -> String {
        self.addon_name_en.clone()
    }

    // オリジナル名を取得
    pub(super) fn get_original_name(&self) -> String {
        self.original_name.clone()
    }
}

#[derive(Clone)]
pub(super) struct RustTileObjectReference {
    pub(super) object_id: i32,
    pub(super) relative_x: i32,
    pub(super) relative_y: i32,
    pub(super) visible: bool,
}

#[derive(Clone)]
pub(super) struct RustWorkPlace {
    pub(super) kind: i32,
    pub(super) serial_number: i32,
}

#[derive(Clone)]
pub(super) struct RustSchool {
    pub(super) kind: i32,
    pub(super) serial_number: i32,
}
