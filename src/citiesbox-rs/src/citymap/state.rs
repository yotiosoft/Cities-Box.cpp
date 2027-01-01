use super::*;

impl RustCityMap {
    pub(super) fn set_new_city_metadata(&mut self, city_name: String, addon_set_name: String) {
        self.simulation.time_control = Default::default();
        self.simulation.weather = Default::default();
        self.change_weather = true;
        self.dark_on_night = true;
        self.tiles.clear();
        self.simulation.replace_monthly_history(Vec::new());
        self.city_id = super::autosave::new_city_id();
        self.autosave.reset_city();
        self.city_name = city_name;
        self.addon_set_name = addon_set_name;
    }

    pub(super) fn city_settings(&self) -> ffi::CitySettings {
        ffi::CitySettings {
            city_name: self.city_name.clone(),
            mayor_name: self.mayor_name.clone(),
            change_weather: self.change_weather,
            dark_on_night: self.dark_on_night,
        }
    }

    pub(super) fn update_city_settings(&mut self, settings: ffi::CitySettings) -> String {
        let city_name = settings.city_name.trim();
        let mayor_name = settings.mayor_name.trim();
        for (input, current, label) in [
            (&settings.city_name, &self.city_name, "都市名"),
            (&settings.mayor_name, &self.mayor_name, "市長名"),
        ] {
            let name = input.trim();
            if input != current
                && (name.is_empty()
                    || name.chars().count() > 64
                    || input.chars().any(char::is_control))
            {
                return format!("{label}は制御文字を含まない1～64文字で入力してください。");
            }
        }

        if settings.city_name != self.city_name {
            self.city_name = city_name.into();
        }
        if settings.mayor_name != self.mayor_name {
            self.mayor_name = mayor_name.into();
        }
        if self.change_weather != settings.change_weather {
            self.simulation.weather = Default::default();
        }
        self.change_weather = settings.change_weather;
        self.dark_on_night = settings.dark_on_night;
        String::new()
    }

    pub(super) fn bulk_set_tiles(&mut self, data: &[ffi::RawTileData], width: i32, height: i32) {
        let old_tiles = std::mem::take(&mut self.tiles);
        self.map_size = [width, height];
        // データを流し込む（統計やレート等は別途Setterを呼ぶか、一旦クリア）
        self.tiles = data
            .iter()
            .enumerate()
            .map(|(i, d)| RustTile {
                residents: d.residents,
                workers_commercial: d.workers_commercial,
                workers_office: d.workers_office,
                workers_industrial: d.workers_industrial,
                workers_farm: d.workers_farm,
                workers_public: d.workers_public,
                students: d.students,
                reservation: old_tiles
                    .get(i / width as usize)
                    .and_then(|row| row.get(i % width as usize))
                    .map_or(ffi::ZoneKind::None.repr, |tile| tile.reservation),
                ..Default::default()
            })
            .collect::<Vec<_>>() // 一旦フラットなリストとして作り
            .chunks(width as usize) // widthごとに分割して Vec<Vec<RustTile>> に
            .map(|chunk| chunk.to_vec())
            .collect();
    }

    pub(super) fn add_object(
        &mut self,
        id: i32,
        addon_en: String,
        orig_name: String,
        type_id: String,
        dir_id: String,
        x: i32,
        y: i32,
        visible: bool,
    ) {
        self.objects.insert(
            id,
            RustObject {
                id,
                addon_name_en: addon_en,
                original_name: orig_name,
                type_id,
                direction_id: dir_id,
                origin_coordinate: CoordinateJson { x, y },
                visible,
            },
        );
    }

    pub(super) fn set_tile_basic(
        &mut self,
        x: i32,
        y: i32,
        residents: i32,
        students: i32,
        orig_name: String,
    ) {
        if let Some(tile) = self
            .tiles
            .get_mut(y as usize)
            .and_then(|row| row.get_mut(x as usize))
        {
            tile.residents = residents;
            tile.students = students;
            tile.original_name = orig_name;
        }
    }

    pub(super) fn add_tile_object_ref(
        &mut self,
        x: i32,
        y: i32,
        obj_id: i32,
        rel_x: i32,
        rel_y: i32,
        visible: bool,
    ) {
        if let Some(tile) = self
            .tiles
            .get_mut(y as usize)
            .and_then(|row| row.get_mut(x as usize))
        {
            tile.object_structs.push(RustTileObjectReference {
                object_id: obj_id,
                relative_x: rel_x,
                relative_y: rel_y,
                visible,
            });
        }
    }

    pub(super) fn add_tile_rate(&mut self, x: i32, y: i32, key: String, value: i32) {
        if let Some(tile) = self
            .tiles
            .get_mut(y as usize)
            .and_then(|row| row.get_mut(x as usize))
        {
            tile.rate.insert(key, value);
        }
    }

    // オブジェクトリストを空にする（同期の開始時に呼ぶ）
    pub(super) fn clear_objects(&mut self) {
        self.objects.clear();
    }

    // タイルの統計データ（年齢・性別）を設定
    // cxxbridge を介して Vec<i32> を直接受け取る
    pub(super) fn set_tile_stats(&mut self, x: i32, y: i32, ages: Vec<i32>, genders: Vec<String>) {
        if let Some(tile) = self
            .tiles
            .get_mut(y as usize)
            .and_then(|row| row.get_mut(x as usize))
        {
            tile.age = ages;
            tile.gender = genders;
        }
    }

    pub(super) fn add_tile_work_place(&mut self, x: i32, y: i32, kind: i32, serial_number: i32) {
        if let Some(tile) = self
            .tiles
            .get_mut(y as usize)
            .and_then(|row| row.get_mut(x as usize))
        {
            tile.work_places.push(RustWorkPlace {
                kind,
                serial_number,
            });
        }
    }

    pub(super) fn add_tile_school(&mut self, x: i32, y: i32, kind: i32, serial_number: i32) {
        if let Some(tile) = self
            .tiles
            .get_mut(y as usize)
            .and_then(|row| row.get_mut(x as usize))
        {
            tile.schools.push(RustSchool {
                kind,
                serial_number,
            });
        }
    }

    // ステータス取得
}
