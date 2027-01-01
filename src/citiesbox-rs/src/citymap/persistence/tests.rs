use super::SaveDataJson;
use crate::citymap::{
    ffi,
    models::RustTile,
    new_city_map,
    tests::{budget_settings, no_special_demand, sample_map_path, tax_settings},
};
use std::fs;
use std::time::{SystemTime, UNIX_EPOCH};

#[test]
fn save_json_uses_the_cpp_loader_compatible_schema() {
    let mut city = new_city_map();
    city.set_save_version(142);
    city.map_size = [1, 1];
    city.tiles = vec![vec![RustTile::default()]];
    city.add_object(
        7,
        "road".to_string(),
        "".to_string(),
        "IntersectionT".to_string(),
        "NorthSouthEast".to_string(),
        0,
        0,
        false,
    );
    city.set_tile_stats(
        0,
        0,
        vec![12, 34],
        vec!["male".to_string(), "female".to_string()],
    );
    city.add_tile_work_place(0, 0, 2, 101);
    city.add_tile_school(0, 0, 1, 202);

    let saved: SaveDataJson = serde_json::from_str(&city.generate_save_json()).unwrap();

    assert_eq!(saved.version, 142);
    assert_eq!(saved.objects[0].type_id, "IntersectionT");
    assert_eq!(saved.objects[0].direction_id, "NorthSouthEast");
    assert!(!saved.objects[0].visible);
    assert_eq!(saved.map[0][0].gender, ["male", "female"]);
    assert_eq!(saved.map[0][0].work_places.len(), 1);
    assert_eq!(saved.map[0][0].school.len(), 1);
}

#[test]
fn loaded_simulation_state_survives_update_save_and_reload() {
    let unique = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_nanos();
    let first_path = sample_map_path(&format!(
        "citiesbox-state-roundtrip-{}-{unique}-first.cbj",
        std::process::id()
    ));
    let second_path = sample_map_path(&format!(
        "citiesbox-state-roundtrip-{}-{unique}-second.cbj",
        std::process::id()
    ));

    let mut source = new_city_map();
    let source_load = source.load_city_map(
        sample_map_path("Sample_City.cbd.cbj")
            .to_string_lossy()
            .into_owned(),
    );
    assert!(source_load.success, "{}", source_load.error_message);
    assert!(source.commit_loaded_city_map());
    let mut simulation = source.simulation.save_state();
    simulation.time = ffi::TimeStruct {
        year: 2032,
        month: 2,
        date: 29,
        hour: 12,
        minutes: 34,
    };
    simulation.population = 12_345;
    simulation.money = 678_901;
    simulation.temperature = -7;
    simulation.demand = ffi::RCOIFstruct {
        residential: 11.0,
        commercial: 22.0,
        office: 33.0,
        industrial: 44.0,
        farm: 55.0,
    };
    simulation.budget = budget_settings(61, 62, 63, 64);
    simulation.tax = tax_settings(1.1, 2.2, 3.3, 4.4, 5.5);
    let monthly_history = source.monthly_history();
    source
        .simulation
        .restore_save_state(simulation, monthly_history);
    assert!(source.save_to_file(first_path.to_string_lossy().into_owned()));

    let mut updated = new_city_map();
    let load = updated.load_city_map(first_path.to_string_lossy().into_owned());
    assert!(load.success, "{}", load.error_message);
    assert!(updated.commit_loaded_city_map());
    let update = updated.update_world(
        1,
        Vec::new(),
        Vec::new(),
        Vec::new(),
        Vec::new(),
        no_special_demand(),
        Vec::new(),
        ffi::ZoningInputs::default(),
    );
    updated.set_simulation_speed(ffi::SimulationSpeed::Maximum);
    updated.toggle_simulation_pause();
    assert_eq!(updated.consume_elapsed_time(1_000_000_000), 0);
    assert!(updated.save_to_file(second_path.to_string_lossy().into_owned()));

    let mut reloaded = new_city_map();
    reloaded.set_simulation_speed(ffi::SimulationSpeed::Slow);
    assert_eq!(reloaded.consume_elapsed_time(79_999_999), 0);
    reloaded.toggle_simulation_pause();
    let reload = reloaded.load_city_map(second_path.to_string_lossy().into_owned());
    assert!(reload.success, "{}", reload.error_message);
    assert!(reloaded.commit_loaded_city_map());
    assert!(!reloaded.simulation_snapshot().paused);
    assert!(reloaded.simulation_snapshot().speed == ffi::SimulationSpeed::Normal);
    assert_eq!(reloaded.consume_elapsed_time(1), 0);
    let saved: SaveDataJson = serde_json::from_str(&reloaded.generate_save_json()).unwrap();

    assert_eq!(
        (
            saved.time.year,
            saved.time.month,
            saved.time.date,
            saved.time.hour,
            saved.time.minutes
        ),
        (2032, 2, 29, 12, 35)
    );
    assert_eq!(saved.total_population, 12_345);
    assert_eq!(saved.money, 678_901);
    assert_eq!(saved.temperature, update.snapshot.temperature);
    assert_eq!(
        (
            saved.demand.residential,
            saved.demand.commercial,
            saved.demand.office,
            saved.demand.industrial,
            saved.demand.farm
        ),
        (11.0, 22.0, 33.0, 44.0, 55.0)
    );
    assert_eq!(
        (
            saved.budget.police,
            saved.budget.fire_depertment,
            saved.budget.post_office,
            saved.budget.education
        ),
        (61, 62, 63, 64)
    );
    assert_eq!(
        (
            saved.tax.residential,
            saved.tax.commercial,
            saved.tax.office,
            saved.tax.industrial,
            saved.tax.farm
        ),
        (1.1, 2.2, 3.3, 4.4, 5.5)
    );

    let _ = fs::remove_file(first_path);
    let _ = fs::remove_file(second_path);
}
