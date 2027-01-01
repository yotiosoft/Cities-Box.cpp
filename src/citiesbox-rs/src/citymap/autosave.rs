#[cfg(target_os = "emscripten")]
use super::persistence::sidecar_path;
use super::{
    RustCityMap,
    ffi::AutosaveEntry,
    persistence::{atomic_write_with_backup, read_save_time},
};
use std::{fs, path::PathBuf};

#[derive(Default)]
pub(super) struct MonthlyAutosave {
    enabled: bool,
    pending: Option<(i32, i32)>,
    status: Option<Result<String, String>>,
    #[cfg(target_os = "emscripten")]
    writes: std::collections::VecDeque<(i32, (i32, i32))>,
}

impl MonthlyAutosave {
    pub(super) fn reset_city(&mut self) {
        self.pending = None;
        self.status = None;
    }

    fn report(&mut self, (year, month): (i32, i32), result: Result<(), String>) {
        // Several boundaries can finish in one frame. Keep a failure visible
        // even if a later boundary in that frame saves successfully.
        if !matches!(self.status, Some(Err(_))) || result.is_err() {
            self.status = Some(match result {
                Ok(()) => Ok(format!("{year}年{month}月のオートセーブを保存しました。")),
                Err(error) => Err(format!(
                    "{year}年{month}月のオートセーブに失敗しました。{error}"
                )),
            });
        }
    }
}

pub(super) fn new_city_id() -> String {
    format!("{:032x}", rand::random::<u128>())
}

// Legacy files do not carry an ID. Derive one from the original file so that
// reopening it can update the same slot before the first manual save.
pub(super) fn legacy_city_id(path: &std::path::Path, bytes: &[u8]) -> String {
    #[cfg(not(target_os = "emscripten"))]
    let path = fs::canonicalize(path).unwrap_or_else(|_| path.to_owned());
    #[cfg(target_os = "emscripten")]
    let path = std::path::Path::new(path.file_name().unwrap_or_default());
    let path = path.to_string_lossy();
    let hash = path
        .bytes()
        .chain([0])
        .chain(bytes.iter().copied())
        .fold(0x6c62272e07bb014262b821756295c58du128, |hash, byte| {
            (hash ^ u128::from(byte)).wrapping_mul(0x0000000001000000000000000000013b)
        });
    format!("{hash:032x}")
}

pub(super) fn valid_city_id(id: &str) -> bool {
    id.len() == 32
        && id
            .bytes()
            .all(|c| c.is_ascii_digit() || (b'a'..=b'f').contains(&c))
}

#[cfg(not(target_os = "emscripten"))]
fn storage_root() -> PathBuf {
    let home = std::env::var_os("HOME").map(PathBuf::from);
    let base = if cfg!(windows) {
        std::env::var_os("LOCALAPPDATA").map(PathBuf::from)
    } else if cfg!(target_os = "macos") {
        home.map(|path| path.join("Library/Application Support"))
    } else {
        std::env::var_os("XDG_DATA_HOME")
            .map(PathBuf::from)
            .or_else(|| home.map(|path| path.join(".local/share")))
    };
    base.unwrap_or_else(|| PathBuf::from(".")).join("CitiesBox")
}

fn autosave_folder() -> PathBuf {
    #[cfg(target_os = "emscripten")]
    return PathBuf::from("/tmp/citiesbox-autosaves");
    #[cfg(not(target_os = "emscripten"))]
    storage_root().join("autosaves")
}

pub(super) fn autosave_directory() -> String {
    autosave_folder().to_string_lossy().into_owned()
}

pub(super) fn autosave_files() -> Vec<AutosaveEntry> {
    list_autosaves(&autosave_folder())
}

fn autosave_slots(folder: &std::path::Path) -> impl Iterator<Item = (fs::DirEntry, String)> {
    fs::read_dir(folder)
        .into_iter()
        .flatten()
        .filter_map(Result::ok)
        .filter(|entry| entry.file_type().is_ok_and(|kind| kind.is_file()))
        .filter_map(|entry| {
            let filename = entry.file_name().into_string().ok()?;
            let (_, id) = filename
                .strip_prefix("都市_")?
                .strip_suffix(".cbj")?
                .rsplit_once("--")?;
            valid_city_id(id).then_some((entry, filename))
        })
}

fn list_autosaves(folder: &std::path::Path) -> Vec<AutosaveEntry> {
    let mut files: Vec<_> = autosave_slots(folder)
        .map(|(entry, filename)| autosave_entry(entry, filename))
        .collect();
    files.sort_by(|a, b| a.filename.cmp(&b.filename));
    files
}

fn autosave_entry(entry: fs::DirEntry, filename: String) -> AutosaveEntry {
    #[cfg(target_os = "emscripten")]
    {
        #[derive(serde::Deserialize)]
        struct BrowserMetadata {
            game_time: String,
            modified_unix_seconds: i64,
        }
        let metadata_path = sidecar_path(&entry.path(), ".meta");
        if let Ok(bytes) = fs::read(metadata_path) {
            if let Ok(metadata) = serde_json::from_slice::<BrowserMetadata>(&bytes) {
                return AutosaveEntry {
                    filename,
                    game_time: metadata.game_time,
                    modified_unix_seconds: metadata.modified_unix_seconds,
                };
            }
        }
    }
    #[cfg(not(target_os = "emscripten"))]
    let modified_unix_seconds = entry
        .metadata()
        .and_then(|meta| meta.modified())
        .ok()
        .and_then(|time| time.duration_since(std::time::UNIX_EPOCH).ok())
        .and_then(|duration| i64::try_from(duration.as_secs()).ok())
        .unwrap_or(-1);
    // Legacy IndexedDB entries contain only bytes. A temporary file's mtime
    // would show the time the list was opened, so leave it unknown.
    #[cfg(target_os = "emscripten")]
    let modified_unix_seconds = -1;
    let game_time = fs::read(entry.path())
        .ok()
        .and_then(|bytes| read_save_time(&bytes))
        .map(|time| format_game_time(time.year, time.month, time.date, time.hour, time.minutes))
        .unwrap_or_default();
    AutosaveEntry {
        filename,
        game_time,
        modified_unix_seconds,
    }
}

fn format_game_time(year: i32, month: i32, date: i32, hour: i32, minutes: i32) -> String {
    format!("{year:04}/{month:02}/{date:02} {hour:02}:{minutes:02}")
}

#[cfg(target_os = "emscripten")]
unsafe extern "C" {
    fn citiesBoxAutosavePreference(value: i32) -> i32;
    fn citiesBoxFontPreference(value: i32) -> i32;
    fn citiesBoxAutosaveWrite(
        name: *const u8,
        name_len: usize,
        data: *const u8,
        len: usize,
        game_time: *const u8,
        game_time_len: usize,
    ) -> i32;
    fn citiesBoxAutosavePoll(ticket: i32) -> i32;
}

pub(super) fn monthly_autosave_enabled() -> bool {
    #[cfg(target_os = "emscripten")]
    return unsafe { citiesBoxAutosavePreference(-1) == 1 };
    #[cfg(not(target_os = "emscripten"))]
    read_preference(&storage_root())
}

pub(super) fn set_monthly_autosave_enabled(enabled: bool) -> String {
    #[cfg(target_os = "emscripten")]
    let saved = unsafe { citiesBoxAutosavePreference(i32::from(enabled)) >= 0 };
    #[cfg(not(target_os = "emscripten"))]
    let saved = write_preference(&storage_root(), enabled).is_ok();
    if saved {
        String::new()
    } else {
        "月次オートセーブの設定を保存できませんでした。".into()
    }
}

pub(super) fn display_font() -> i32 {
    #[cfg(target_os = "emscripten")]
    return unsafe { citiesBoxFontPreference(-1) }.max(0);
    #[cfg(not(target_os = "emscripten"))]
    fs::read_to_string(storage_root().join("display-font"))
        .ok()
        .and_then(|value| value.parse().ok())
        .unwrap_or(0)
}

pub(super) fn set_display_font(value: i32) -> bool {
    if value < 0 {
        return false;
    }
    #[cfg(target_os = "emscripten")]
    return unsafe { citiesBoxFontPreference(value) } == value;
    #[cfg(not(target_os = "emscripten"))]
    {
        let root = storage_root();
        fs::create_dir_all(&root)
            .and_then(|()| {
                atomic_write_with_backup(&root.join("display-font"), value.to_string().as_bytes())
            })
            .is_ok()
    }
}

#[cfg(not(target_os = "emscripten"))]
fn read_preference(root: &std::path::Path) -> bool {
    fs::read(root.join("monthly-autosave")).is_ok_and(|bytes| bytes == b"1")
}

#[cfg(not(target_os = "emscripten"))]
fn write_preference(root: &std::path::Path, enabled: bool) -> std::io::Result<()> {
    fs::create_dir_all(root)?;
    atomic_write_with_backup(
        &root.join("monthly-autosave"),
        if enabled { b"1" } else { b"0" },
    )
}

#[cfg(not(target_os = "emscripten"))]
fn write_autosave(folder: &std::path::Path, name: &str, bytes: &[u8]) -> Result<(), String> {
    fs::create_dir_all(folder)
        .and_then(|()| atomic_write_with_backup(&folder.join(name), bytes))
        .map_err(|error| format!("保存先を確認してください。 ({error})"))
}

impl RustCityMap {
    pub(super) fn use_monthly_autosave(&mut self, enabled: bool) {
        self.autosave.enabled = enabled;
    }

    pub(crate) fn autosave_enabled(&self) -> bool {
        self.autosave.enabled
    }

    pub(crate) fn schedule_monthly_autosave(
        &mut self,
        previous_month: (i32, i32),
        month: (i32, i32),
    ) {
        if self.autosave.enabled && month != previous_month {
            self.autosave.pending = Some(month);
        }
    }

    pub(crate) fn autosave_pending(&self) -> bool {
        self.autosave.pending.is_some()
    }

    fn autosave_filename(&self) -> String {
        let name: String = self
            .city_name
            .chars()
            .take(36)
            .map(|c| {
                if c.is_control() || "/\\:*?\"<>|".contains(c) {
                    '_'
                } else {
                    c
                }
            })
            .collect();
        // The prefix also avoids reserved Windows device names.
        format!("都市_{name}--{}.cbj", self.city_id)
    }

    fn take_autosave_data(&mut self, sync_error: String) -> Option<((i32, i32), String, Vec<u8>)> {
        let month = self.autosave.pending.take()?;
        let bytes = if sync_error.is_empty() {
            self.cbj_bytes()
        } else {
            Err(sync_error)
        };
        match bytes {
            Ok(bytes) => Some((month, self.autosave_filename(), bytes)),
            Err(error) => {
                self.autosave.report(month, Err(error));
                None
            }
        }
    }

    #[cfg(not(target_os = "emscripten"))]
    fn finish_autosave_in(&mut self, directory: &std::path::Path, sync_error: String) {
        if let Some((month, name, bytes)) = self.take_autosave_data(sync_error) {
            // Keep the original slot when the display name changes.
            let suffix = format!("--{}.cbj", self.city_id);
            let name = if directory.join(&name).is_file() {
                name
            } else {
                autosave_slots(directory)
                    .filter(|(_, filename)| filename.ends_with(&suffix))
                    .map(|(entry, filename)| {
                        let modified = entry.metadata().and_then(|meta| meta.modified()).ok();
                        (modified, filename)
                    })
                    .max()
                    .map_or(name, |(_, filename)| filename)
            };
            self.autosave
                .report(month, write_autosave(directory, &name, &bytes));
        }
    }

    pub(super) fn finish_monthly_autosave(&mut self, sync_error: String) {
        #[cfg(not(target_os = "emscripten"))]
        self.finish_autosave_in(&autosave_folder(), sync_error);

        #[cfg(target_os = "emscripten")]
        if let Some((month, name, bytes)) = self.take_autosave_data(sync_error) {
            let time = self.simulation.time();
            let game_time =
                format_game_time(time.year, time.month, time.date, time.hour, time.minutes);
            let ticket = unsafe {
                citiesBoxAutosaveWrite(
                    name.as_ptr(),
                    name.len(),
                    bytes.as_ptr(),
                    bytes.len(),
                    game_time.as_ptr(),
                    game_time.len(),
                )
            };
            if ticket > 0 {
                self.autosave.writes.push_back((ticket, month));
            } else {
                self.autosave
                    .report(month, Err("ブラウザに書き込めませんでした。".into()));
            }
        }
    }

    pub(super) fn take_autosave_status(&mut self) -> String {
        #[cfg(target_os = "emscripten")]
        if let Some(&(ticket, month)) = self.autosave.writes.front() {
            let status = unsafe { citiesBoxAutosavePoll(ticket) };
            if status != 0 {
                self.autosave.writes.pop_front();
                let result = if status == 1 {
                    Ok(())
                } else {
                    Err("ブラウザに書き込めませんでした。".into())
                };
                self.autosave.report(month, result);
            }
        }
        match self.autosave.status.take() {
            Some(Ok(message) | Err(message)) => message,
            None => String::new(),
        }
    }
}

#[cfg(all(test, not(target_os = "emscripten")))]
mod tests {
    use super::{list_autosaves, new_city_id, read_preference, write_preference};
    use crate::citymap::{
        RustCityMap, ffi, new_city_map,
        persistence::{sidecar_path, xor_bytes},
    };
    use std::{fs, path::PathBuf};

    struct TestStorage(PathBuf);

    impl TestStorage {
        fn new() -> Self {
            let root = std::env::temp_dir().join(format!("citiesbox-autosave-{}", new_city_id()));
            fs::create_dir_all(root.join("addons")).unwrap();
            fs::write(
                root.join("addons/test.adj"),
                r#"{"name":"test","Belong_addon_set_name":["AutosaveTest"]}"#,
            )
            .unwrap();
            Self(root)
        }

        fn autosaves(&self) -> PathBuf {
            self.0.join("data/maps")
        }
    }

    impl Drop for TestStorage {
        fn drop(&mut self) {
            let _ = fs::remove_dir_all(&self.0);
        }
    }

    fn test_city() -> Box<RustCityMap> {
        let mut city = new_city_map();
        city.set_new_city_metadata("同名の都市".into(), "AutosaveTest".into());
        city.map_size = [1, 1];
        city.tiles = vec![vec![Default::default()]];
        let mut simulation = city.simulation.save_state();
        simulation.time = ffi::TimeStruct {
            year: 2023,
            month: 12,
            date: 31,
            hour: 23,
            minutes: 59,
        };
        city.simulation.restore_save_state(simulation, Vec::new());
        city
    }

    fn advance(city: &mut RustCityMap, minutes: i32) -> ffi::SimulationUpdate {
        city.update_world(
            minutes,
            vec![],
            vec![],
            vec![],
            vec![],
            ffi::SpecialDemandState {
                residential: 0,
                commercial: 0,
                office: 0,
                industrial: 0,
                farm: 0,
            },
            vec![ffi::SimulationObjectState {
                object_id: 1,
                category_ids: vec![26],
                monthly_maintenance_police: 100,
                monthly_maintenance_fire: 0,
                monthly_maintenance_post: 0,
                monthly_maintenance_education: 0,
                has_monthly_maintenance_police: true,
                has_monthly_maintenance_fire: false,
                has_monthly_maintenance_post: false,
                has_monthly_maintenance_education: false,
            }],
            ffi::ZoningInputs::default(),
        )
    }

    fn reload(path: &std::path::Path) -> Box<RustCityMap> {
        let mut city = new_city_map();
        city.use_monthly_autosave(true);
        let result = city.load_city_map(path.to_string_lossy().into_owned());
        assert!(result.success, "{}", result.error_message);
        assert!(city.commit_loaded_city_map());
        city
    }

    #[test]
    fn paused_and_disabled_weather_does_not_advance() {
        let mut city = test_city();
        city.advance_weather_with_roll(3, 180, |_| 0);
        assert_eq!(city.simulation_snapshot().weather, ffi::Weather::Rain);

        city.toggle_simulation_pause();
        let paused = advance(&mut city, 360);
        assert_eq!(paused.consumed_minutes, 0);
        assert_eq!(paused.snapshot.temperature, 3);
        assert_eq!(paused.snapshot.weather, ffi::Weather::Rain);

        let mut settings = city.city_settings();
        settings.change_weather = false;
        assert!(city.update_city_settings(settings).is_empty());
        assert_eq!(city.simulation_snapshot().weather, ffi::Weather::Sunny);
        city.toggle_simulation_pause();
        assert_eq!(
            advance(&mut city, 360).snapshot.weather,
            ffi::Weather::Sunny
        );
    }

    #[test]
    fn city_settings_validate_as_one_update_and_round_trip_without_changing_save_identity() {
        let storage = TestStorage::new();
        let directory = storage.autosaves();
        fs::create_dir_all(&directory).unwrap();
        let manual = directory.join("manual.cbj");
        let mut city = test_city();
        city.use_monthly_autosave(true);
        let id = city.city_id.clone();
        advance(&mut city, 1);
        let autosave = directory.join(city.autosave_filename());
        city.finish_autosave_in(&directory, String::new());
        assert!(autosave.is_file());

        let mut settings = city.city_settings();
        settings.city_name = "新しい都市".into();
        settings.mayor_name = "  ".into();
        settings.change_weather = false;
        settings.dark_on_night = false;
        assert!(!city.update_city_settings(settings).is_empty());
        let settings = city.city_settings();
        assert_eq!(settings.city_name, "同名の都市");
        assert_eq!(settings.mayor_name, "Mayor");
        assert!(settings.change_weather && settings.dark_on_night);

        let settings = ffi::CitySettings {
            city_name: " 新しい都市 ".into(),
            mayor_name: "山田".into(),
            change_weather: true,
            dark_on_night: false,
        };
        assert!(city.update_city_settings(settings).is_empty());
        city.advance_weather_with_roll(2, 180, |_| 0);
        assert_eq!(city.simulation_snapshot().weather, ffi::Weather::Snow);
        assert!(city.save_to_file(manual.to_string_lossy().into_owned()));

        let mut city = reload(&manual);
        let settings = city.city_settings();
        assert_eq!(settings.city_name, "新しい都市");
        assert_eq!(settings.mayor_name, "山田");
        assert!(settings.change_weather);
        assert!(!settings.dark_on_night);
        assert_eq!(city.simulation_snapshot().temperature, 2);
        assert_eq!(city.simulation_snapshot().weather, ffi::Weather::Sunny);
        assert_eq!(city.city_id, id);

        let mut settings = settings;
        settings.change_weather = false;
        assert!(city.update_city_settings(settings).is_empty());
        advance(&mut city, 31 * 24 * 60);
        city.finish_autosave_in(&directory, String::new());
        assert_eq!(list_autosaves(&directory).len(), 1);
        let city = reload(&autosave);
        assert_eq!(city.city_settings().city_name, "新しい都市");
        assert!(!city.city_settings().change_weather);
        assert_eq!(city.simulation.time().month, 2);
        assert_eq!(city.city_id, id);
    }

    #[test]
    fn new_city_enables_weather_and_night_shading() {
        let mut city = new_city_map();
        let mut settings = city.city_settings();
        settings.change_weather = false;
        settings.dark_on_night = false;
        assert!(city.update_city_settings(settings).is_empty());

        city.set_new_city_metadata("新しい都市".into(), "Normal".into());
        let settings = city.city_settings();
        assert!(settings.change_weather && settings.dark_on_night);
    }

    #[test]
    fn legacy_map_defaults_to_weather_and_night_shading_enabled() {
        let storage = TestStorage::new();
        let directory = storage.autosaves();
        fs::create_dir_all(&directory).unwrap();
        let path = directory.join("legacy.cbj");
        let mut value: serde_json::Value =
            serde_json::from_str(&test_city().generate_save_json()).unwrap();
        let object = value.as_object_mut().unwrap();
        object.remove("Change_Weather");
        object.remove("Dark_on_Night");
        let json = serde_json::to_vec(&value).unwrap();
        fs::write(&path, xor_bytes(&json, b"citiesboxmapdatafilexor")).unwrap();
        let city = reload(&path);
        let settings = city.city_settings();
        assert!(settings.change_weather && settings.dark_on_night);
        assert_eq!(settings.city_name, "同名の都市");
        assert_eq!(settings.mayor_name, "Mayor");
        assert_eq!(city.simulation_snapshot().weather, ffi::Weather::Sunny);
    }

    #[test]
    fn missing_preference_is_off_and_both_values_persist() {
        let storage = TestStorage::new();
        assert!(!read_preference(&storage.0));
        write_preference(&storage.0, true).unwrap();
        assert!(read_preference(&storage.0));
        write_preference(&storage.0, false).unwrap();
        assert!(!read_preference(&storage.0));
    }

    #[test]
    fn stays_off_and_does_not_save_while_paused_or_on_a_loaded_first() {
        let storage = TestStorage::new();
        let mut city = test_city();
        assert_eq!(advance(&mut city, 1).consumed_minutes, 1);
        assert!(!city.autosave_pending());
        city.finish_autosave_in(&storage.autosaves(), String::new());
        assert!(!storage.autosaves().exists());

        fs::create_dir_all(storage.autosaves()).unwrap();
        let path = storage.autosaves().join("manual.cbj");
        assert!(city.save_to_file(path.to_string_lossy().into_owned()));
        let mut city = reload(&path);
        assert!(!city.autosave_pending());
        assert_eq!(advance(&mut city, 1).consumed_minutes, 1);
        assert!(!city.autosave_pending());
        city.toggle_simulation_pause();
        assert_eq!(advance(&mut city, 31 * 24 * 60).consumed_minutes, 0);
        assert!(!city.autosave_pending());
        assert_eq!(city.simulation.time().month, 1);
    }

    #[test]
    fn saves_each_crossed_month_at_midnight_after_finances_and_statistics() {
        let storage = TestStorage::new();
        let mut city = test_city();
        city.use_monthly_autosave(true);
        let path = storage.autosaves().join(city.autosave_filename());
        let mut remaining = 1 + (31 + 29) * 24 * 60 + 1;
        for month in 1..=3 {
            let step = advance(&mut city, remaining);
            remaining -= step.consumed_minutes;
            assert!(city.autosave_pending());
            assert_eq!(advance(&mut city, remaining).consumed_minutes, 0);
            // Simulate the synchronized map from the C++ side of the boundary.
            city.tiles[0][0].original_name = format!("month-{month}");
            city.finish_autosave_in(&storage.autosaves(), String::new());
            assert!(city.take_autosave_status().contains("保存しました"));
            assert!(city.take_autosave_status().is_empty());
            let entries = list_autosaves(&storage.autosaves());
            assert_eq!(entries.len(), 1);
            assert_eq!(entries[0].filename, city.autosave_filename());
            assert_eq!(entries[0].game_time, format!("2024/{month:02}/01 00:00"));
            let modified = fs::metadata(&path).unwrap().modified().unwrap();
            assert_eq!(
                entries[0].modified_unix_seconds,
                modified
                    .duration_since(std::time::UNIX_EPOCH)
                    .unwrap()
                    .as_secs() as i64
            );
            let loaded = reload(&path);
            let time = loaded.simulation.time();
            assert_eq!(
                (time.year, time.month, time.date, time.hour, time.minutes),
                (2024, month, 1, 0, 0)
            );
            assert_eq!(loaded.simulation_snapshot().money, 100_000 - month * 100);
            assert_eq!(loaded.monthly_history().len(), month as usize);
            assert_eq!(
                loaded.monthly_history().last().unwrap().statistics.money,
                loaded.simulation_snapshot().money
            );
            assert_eq!(loaded.tiles[0][0].original_name, format!("month-{month}"));
            assert_eq!(loaded.autosave_filename(), city.autosave_filename());
            assert!(!loaded.autosave_pending());
        }
        assert_eq!(remaining, 1);
        assert_eq!(advance(&mut city, remaining).consumed_minutes, 1);
        assert!(!city.autosave_pending());
    }

    #[test]
    fn same_name_cities_are_independent_and_failed_update_keeps_previous_save() {
        let storage = TestStorage::new();
        let directory = storage.autosaves();
        fs::create_dir_all(&directory).unwrap();
        let manual = directory.join("manual.cbj");
        let mut first = test_city();
        let mut second = test_city();
        assert!(first.save_to_file(manual.to_string_lossy().into_owned()));
        let manual_bytes = fs::read(&manual).unwrap();
        let first_path = directory.join(first.autosave_filename());
        let second_path = directory.join(second.autosave_filename());
        assert_ne!(first_path, second_path);
        for city in [&mut first, &mut second] {
            city.use_monthly_autosave(true);
            advance(city, 1);
            city.finish_autosave_in(&directory, String::new());
        }
        let first_bytes = fs::read(&first_path).unwrap();
        let second_bytes = fs::read(&second_path).unwrap();
        let backup = sidecar_path(&first_path, ".bak");
        fs::create_dir(&backup).unwrap();
        advance(&mut first, 31 * 24 * 60);
        first.finish_autosave_in(&directory, String::new());
        assert!(first.take_autosave_status().contains("失敗"));
        assert_eq!(fs::read(&first_path).unwrap(), first_bytes);
        assert!(!first.autosave_pending());
        first.finish_autosave_in(&directory, String::new());
        assert!(first.take_autosave_status().is_empty());

        fs::remove_dir(&backup).unwrap();
        advance(&mut first, 29 * 24 * 60);
        first.finish_autosave_in(&directory, String::new());
        assert_eq!(reload(&first_path).simulation.time().month, 3);
        assert_eq!(fs::read(&backup).unwrap(), first_bytes);
        assert_eq!(fs::read(&second_path).unwrap(), second_bytes);
        assert_eq!(fs::read(&manual).unwrap(), manual_bytes);
    }
}
