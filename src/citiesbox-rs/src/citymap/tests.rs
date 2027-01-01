use super::models::RustTile;
use super::persistence::sidecar_path;
use super::{
    analyze_connectable_network, connectable, connectable_categories_can_connect,
    connectable_categories_match, connectable_crossing_type, ffi, new_city_map,
    plan_connectable_connection, plan_connectable_removal,
};
use std::fs;
use std::path::{Path, PathBuf};
use std::time::{SystemTime, UNIX_EPOCH};

#[test]
fn connectable_bridge_uses_value_only_decisions() {
    let connection = plan_connectable_connection(ffi::ConnectableConnectionRequest {
        from_x: 3,
        from_y: 4,
        to_x: 4,
        to_y: 4,
        current_direction: connectable::direction_id::NORTH,
        current_type: connectable::type_id::DEAD_END,
        allow_diagonal: false,
        from_here: false,
        connection_slot_occupied: false,
        force_type: false,
        forced_type: connectable::type_id::DISABLED,
    });
    assert_eq!(connection.status, ffi::ConnectableConnectionStatus::Apply);
    assert_eq!(
        connection.relative_direction,
        connectable::direction_id::EAST
    );
    assert_eq!(
        connection.updated_direction,
        connectable::direction_id::NORTH_EAST
    );
    assert_eq!(connection.updated_type, connectable::type_id::TURN);

    let removal = plan_connectable_removal(
        connectable::direction_id::NORTH_SOUTH,
        connectable::direction_id::SOUTH,
    );
    assert_eq!(removal.updated_direction, connectable::direction_id::NORTH);
    assert_eq!(removal.updated_type, connectable::type_id::DEAD_END);
    assert!(!removal.isolated);

    let road = [
        connectable::category_id::CONNECTABLE,
        connectable::category_id::ROAD,
    ];
    let other_road = [
        connectable::category_id::CONNECTABLE,
        connectable::category_id::ROAD,
    ];
    assert!(connectable_categories_can_connect(&road, &other_road));
    assert!(connectable_categories_match(
        &road,
        &other_road,
        connectable::category_id::CONNECTABLE
    ));
    assert_eq!(
        connectable_crossing_type(
            connectable::category_id::ROAD,
            connectable::category_id::RAILROAD
        ),
        connectable::type_id::TRAIN_CROSSING
    );
}

#[test]
fn connectable_network_bridge_uses_value_only_snapshots() {
    let analysis = analyze_connectable_network(
        vec![
            ffi::ConnectableNetworkNode {
                object_id: 11,
                x: 2,
                y: 3,
                connectable_kind: connectable::category_id::ROAD,
                direction_id: connectable::direction_id::EAST,
                category_ids: vec![
                    connectable::category_id::CONNECTABLE,
                    connectable::category_id::ROAD,
                ],
                under_construction: false,
            },
            ffi::ConnectableNetworkNode {
                object_id: 12,
                x: 3,
                y: 3,
                connectable_kind: connectable::category_id::ROAD,
                direction_id: connectable::direction_id::WEST,
                category_ids: vec![
                    connectable::category_id::CONNECTABLE,
                    connectable::category_id::ROAD,
                ],
                under_construction: false,
            },
        ],
        vec![ffi::ConnectableNetworkEdge {
            from_object_id: 11,
            to_object_id: 12,
            from_direction: connectable::direction_id::EAST,
            to_direction: connectable::direction_id::WEST,
        }],
    );

    assert_eq!(analysis.component_count, 1);
    assert_eq!(analysis.component_ids, vec![0, 0]);
    assert!(analysis.isolated_object_ids.is_empty());
    assert!(analysis.invalid_edge_indices.is_empty());
}

#[test]
fn connectable_shape_and_tile_reference_survive_save_and_reload() {
    let unique = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_nanos();
    let path = sample_map_path(&format!(
        "citiesbox-connectable-roundtrip-{}-{unique}.cbj",
        std::process::id()
    ));

    let mut source = new_city_map();
    source.set_save_version(142);
    source.addon_set_name = "Normal".to_string();
    source.map_size = [1, 1];
    source.tiles = vec![vec![RustTile::default()]];
    source.add_object(
        42,
        "Two_lane_normal_road(white_line)".to_string(),
        "".to_string(),
        "IntersectionT".to_string(),
        "NorthSouthEast".to_string(),
        0,
        0,
        true,
    );
    source.add_tile_object_ref(0, 0, 42, 0, 0, true);
    source.add_object(
        43,
        "Two_lane_normal_road(white_line)".to_string(),
        "".to_string(),
        "IntersectionCross".to_string(),
        "All".to_string(),
        0,
        0,
        true,
    );
    source.add_tile_object_ref(0, 0, 43, 0, 0, true);
    assert!(source.save_to_file(path.to_string_lossy().into_owned()));

    let mut loaded = new_city_map();
    let result = loaded.load_city_map(path.to_string_lossy().into_owned());
    assert!(result.success, "{}", result.error_message);
    assert_eq!(result.city.objects.len(), 2);
    assert_eq!(result.city.objects[0].id, 42);
    assert_eq!(result.city.objects[0].type_name, "IntersectionT");
    assert_eq!(result.city.objects[0].direction_name, "NorthSouthEast");
    assert_eq!(result.city.objects[1].type_name, "IntersectionCross");
    assert_eq!(result.city.objects[1].direction_name, "All");
    assert_eq!(result.city.tiles[0].objects.len(), 2);
    assert_eq!(result.city.tiles[0].objects[0].object_id, 42);

    assert!(loaded.commit_loaded_city_map());
    let object = loaded.objects.get(&42).unwrap();
    assert_eq!(object.type_id, "IntersectionT");
    assert_eq!(object.direction_id, "NorthSouthEast");
    let crossing = loaded.objects.get(&43).unwrap();
    assert_eq!(crossing.type_id, "IntersectionCross");
    assert_eq!(crossing.direction_id, "All");
    assert_eq!(loaded.tiles[0][0].object_structs[0].object_id, 42);

    let _ = fs::remove_file(path);
}

#[test]
fn construction_cost_is_visible_in_the_cpp_snapshot() {
    let mut city = new_city_map();

    city.charge_construction_cost();

    assert_eq!(city.simulation_snapshot().money, 99_995);
}

pub(super) fn budget_settings(
    police: i32,
    fire: i32,
    post: i32,
    education: i32,
) -> ffi::BudgetSettings {
    ffi::BudgetSettings {
        police,
        fire,
        post,
        education,
    }
}

pub(super) fn tax_settings(
    residential: f64,
    commercial: f64,
    office: f64,
    industrial: f64,
    farm: f64,
) -> ffi::TaxSettings {
    ffi::TaxSettings {
        residential,
        commercial,
        office,
        industrial,
        farm,
    }
}

pub(super) fn no_special_demand() -> ffi::SpecialDemandState {
    ffi::SpecialDemandState {
        residential: 0,
        commercial: 0,
        office: 0,
        industrial: 0,
        farm: 0,
    }
}

#[test]
fn set_finance_settings_normalizes_and_returns_the_snapshot() {
    let mut city = new_city_map();

    let snapshot = city.set_finance_settings(
        budget_settings(-1, 201, -30, i32::MAX),
        tax_settings(-1.0, 200.0, f64::NAN, f64::INFINITY, f64::NEG_INFINITY),
    );

    assert_eq!(
        (
            snapshot.budget_police,
            snapshot.budget_fire,
            snapshot.budget_post,
            snapshot.budget_education
        ),
        (0, 200, 0, 200)
    );
    assert_eq!(
        (
            snapshot.tax_residential,
            snapshot.tax_commercial,
            snapshot.tax_office,
            snapshot.tax_industrial,
            snapshot.tax_farm
        ),
        (0.0, 100.0, 0.0, 0.0, 0.0)
    );
}

#[test]
fn finance_settings_survive_update_world() {
    let mut city = new_city_map();
    city.set_finance_settings(
        budget_settings(11, 22, 33, 44),
        tax_settings(1.0, 2.0, 3.0, 4.0, 5.0),
    );

    let update = city.update_world(
        1,
        Vec::new(),
        Vec::new(),
        Vec::new(),
        Vec::new(),
        no_special_demand(),
        Vec::new(),
        ffi::ZoningInputs::default(),
    );

    assert_eq!(
        (
            update.snapshot.budget_police,
            update.snapshot.budget_fire,
            update.snapshot.budget_post,
            update.snapshot.budget_education,
            update.snapshot.tax_residential,
            update.snapshot.tax_commercial,
            update.snapshot.tax_office,
            update.snapshot.tax_industrial,
            update.snapshot.tax_farm,
        ),
        (11, 22, 33, 44, 1.0, 2.0, 3.0, 4.0, 5.0)
    );
}

#[test]
fn finance_settings_survive_save_and_reload() {
    let unique = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_nanos();
    let path = sample_map_path(&format!(
        "citiesbox-finance-roundtrip-{}-{unique}.cbj",
        std::process::id()
    ));
    let backup = sidecar_path(&path, ".bak");
    let mut city = new_city_map();
    city.addon_set_name = "Normal".to_string();
    city.map_size = [1, 1];
    city.tiles = vec![vec![RustTile::default()]];
    city.set_finance_settings(
        budget_settings(11, 22, 33, 44),
        tax_settings(1.0, 2.0, 3.0, 4.0, 5.0),
    );
    assert!(city.save_to_file(path.to_string_lossy().into_owned()));

    let mut reloaded = new_city_map();
    let load = reloaded.load_city_map(path.to_string_lossy().into_owned());
    assert!(load.success, "{}", load.error_message);
    assert!(reloaded.commit_loaded_city_map());
    let snapshot = reloaded.simulation_snapshot();

    assert_eq!(
        (
            snapshot.budget_police,
            snapshot.budget_fire,
            snapshot.budget_post,
            snapshot.budget_education,
            snapshot.tax_residential,
            snapshot.tax_commercial,
            snapshot.tax_office,
            snapshot.tax_industrial,
            snapshot.tax_farm,
        ),
        (11, 22, 33, 44, 1.0, 2.0, 3.0, 4.0, 5.0)
    );

    let _ = fs::remove_file(path);
    let _ = fs::remove_file(backup);
}

#[test]
fn monthly_finances_use_the_updated_settings() {
    let mut city = new_city_map();
    let mut simulation = city.simulation.save_state();
    simulation.time = ffi::TimeStruct {
        year: 2024,
        month: 1,
        date: 31,
        hour: 23,
        minutes: 59,
    };
    simulation.money = 100_000;
    city.simulation.restore_save_state(simulation, Vec::new());
    city.set_finance_settings(
        budget_settings(10, 20, 30, 40),
        tax_settings(1.0, 2.0, 3.0, 4.0, 5.0),
    );
    let simulation_objects = [19, 20, 21, 22, 23, 26, 25, 27, 28]
        .into_iter()
        .enumerate()
        .map(|(index, category_id)| ffi::SimulationObjectState {
            object_id: index as i32,
            category_ids: vec![category_id],
            monthly_maintenance_police: 1_000,
            monthly_maintenance_fire: 1_000,
            monthly_maintenance_post: 1_000,
            monthly_maintenance_education: 1_000,
            has_monthly_maintenance_police: true,
            has_monthly_maintenance_fire: true,
            has_monthly_maintenance_post: true,
            has_monthly_maintenance_education: true,
        })
        .collect();

    let update = city.update_world(
        1,
        Vec::new(),
        Vec::new(),
        Vec::new(),
        Vec::new(),
        no_special_demand(),
        simulation_objects,
        ffi::ZoningInputs::default(),
    );

    assert_eq!(update.snapshot.money, 99_000);
}

#[test]
fn monthly_history_round_trips_and_is_replaced_only_on_commit() {
    let unique = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_nanos();
    let path = sample_map_path(&format!(
        "citiesbox-history-{}-{unique}.cbj",
        std::process::id()
    ));
    let mut city = new_city_map();
    assert!(city.monthly_history().is_empty());
    city.map_size = [1, 1];
    city.tiles = vec![vec![RustTile::default()]];
    city.addon_set_name = "Normal".to_string();
    let first = ffi::MonthlyCityRecord {
        year: 2024,
        month: 2,
        statistics: ffi::CityStatistics {
            population: 11,
            male_population: 4,
            female_population: 5,
            money: -42,
            approval: 15,
            commercial_workers: 1,
            office_workers: 2,
            industrial_workers: 3,
            farm_workers: 4,
        },
    };
    let second = ffi::MonthlyCityRecord { month: 3, ..first };
    city.simulation
        .restore_save_state(city.simulation.save_state(), vec![first, second]);
    let path_string = path.to_string_lossy().into_owned();
    assert!(city.save_to_file(path_string.clone()));

    let mut reloaded = new_city_map();
    reloaded.simulation.restore_save_state(
        reloaded.simulation.save_state(),
        vec![ffi::MonthlyCityRecord {
            year: 1999,
            ..first
        }],
    );
    let old_revision = reloaded.monthly_history_revision();
    let load = reloaded.load_city_map(path_string);
    assert!(load.success, "{}", load.error_message);
    assert_eq!(reloaded.monthly_history()[0].year, 1999);
    assert_eq!(reloaded.monthly_history_revision(), old_revision);
    assert!(reloaded.commit_loaded_city_map());
    assert_eq!(reloaded.monthly_history(), [first, second]);
    assert_ne!(reloaded.monthly_history_revision(), old_revision);

    reloaded.set_new_city_metadata("New City".to_string(), "Normal".to_string());
    assert!(reloaded.monthly_history().is_empty());
    fs::remove_file(path).unwrap();
}

#[test]
fn atomic_save_keeps_the_previous_file_as_backup() {
    let unique = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_nanos();
    let path = std::env::temp_dir().join(format!(
        "citiesbox-save-test-{}-{unique}.cbj",
        std::process::id()
    ));
    let backup = sidecar_path(&path, ".bak");
    let temp = sidecar_path(&path, &format!(".tmp.{}", std::process::id()));
    let path_string = path.to_string_lossy().into_owned();

    let mut city = new_city_map();
    city.city_name = "First".to_string();
    city.mayor_name = "Mayor".to_string();
    city.addon_set_name = "Normal".to_string();
    assert!(city.save_to_file(path_string.clone()));
    let first_save = fs::read(&path).unwrap();

    city.city_name = "Second".to_string();
    assert!(city.save_to_file(path_string));

    assert_eq!(fs::read(&backup).unwrap(), first_save);
    assert_ne!(fs::read(&path).unwrap(), first_save);

    let second_save = fs::read(&path).unwrap();
    city.city_name = "Third".to_string();
    assert!(city.save_to_file(path.to_string_lossy().into_owned()));
    assert_eq!(fs::read(&backup).unwrap(), second_save);
    assert_ne!(fs::read(&path).unwrap(), second_save);
    assert!(!temp.exists());

    let _ = fs::remove_file(path);
    let _ = fs::remove_file(backup);
}

#[test]
fn save_error_identifies_missing_destination_folder() {
    let unique = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_nanos();
    let path = std::env::temp_dir()
        .join(format!(
            "citiesbox-missing-folder-{}-{unique}",
            std::process::id()
        ))
        .join("city.cbj");
    let city = new_city_map();
    let error = city.save_to_file_with_error(path.to_string_lossy().into_owned());
    assert!(error.contains("保存先のフォルダが存在するか確認してください。"));
}

pub(super) fn sample_map_path(file_name: &str) -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("../../Mac/Cities-Box/App/Cities-Box.app/Contents/Resources/assets/data/maps")
        .join(file_name)
}

fn assert_batch_load(file_name: &str) {
    let mut city = new_city_map();
    let path = sample_map_path(file_name);
    let result = city.load_city_map(path.to_string_lossy().into_owned());
    assert!(result.success, "{}", result.error_message);
    assert_eq!((result.city.map_width, result.city.map_height), (100, 100));
    assert_eq!(result.city.tiles.len(), 10_000);
    assert!(!result.city.objects.is_empty());
    assert!(
        result
            .city
            .tiles
            .iter()
            .all(|tile| tile.reservation == ffi::ZoneKind::None.repr)
    );

    assert!(city.commit_loaded_city_map());
    assert_eq!(city.version, 142);
    assert!(city.monthly_history().is_empty());
    assert_eq!(city.map_size, [100, 100]);
    assert_eq!(city.tiles.len(), 100);
    assert!(!city.objects.is_empty());
    assert!(!city.will_run_zoning(60));
    assert!(!city.commit_loaded_city_map());
}

#[test]
fn loads_current_map_into_rust_state() {
    assert_batch_load("Sample_City.cbd.cbj");
}

#[test]
fn loads_original_r142_map_into_rust_state() {
    assert_batch_load("Sample_City_220520.cbd.cbj");
}

#[test]
fn converts_legacy_map_to_current_rust_state() {
    assert_batch_load("Sample_City.cbd.cbj.cbj");
}

#[test]
fn failed_batch_load_returns_only_an_error() {
    let mut city = new_city_map();
    let result = city.load_city_map(
        sample_map_path("missing.cbj")
            .to_string_lossy()
            .into_owned(),
    );
    assert!(!result.success);
    assert!(!result.error_message.is_empty());
    assert!(result.city.objects.is_empty());
    assert!(result.city.tiles.is_empty());
    assert!(!city.commit_loaded_city_map());
}
