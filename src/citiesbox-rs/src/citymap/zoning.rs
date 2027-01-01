use super::{
    RustCityMap,
    build::{building_direction, direction_name, live_building_count, plan_placement},
    ffi::{BuildRequest, BuildTile, ZoneAddon, ZoneBuilding, ZoneKind, ZoningInputs},
    models::RustTileObjectReference,
};

use std::collections::HashMap;

const MINUTES_PER_ROLL: i32 = 60;
const ROLL_DENOMINATOR: i32 = 4;

// CategoryID values from Enums.hpp.
const CONNECTABLE: i32 = 1;
const OBJECT_TYPE: i32 = 16;
const HIGH_DENSITY: i32 = 17;
const LOW_DENSITY: i32 = 18;
const PUT_TYPE: i32 = 36;
const TILE: i32 = 37;

const ZONES: [(ZoneKind, i32, Option<i32>); 7] = [
    (ZoneKind::LowResidential, 19, Some(LOW_DENSITY)),
    (ZoneKind::HighResidential, 19, Some(HIGH_DENSITY)),
    (ZoneKind::LowCommercial, 20, Some(LOW_DENSITY)),
    (ZoneKind::HighCommercial, 20, Some(HIGH_DENSITY)),
    (ZoneKind::Office, 21, None),
    (ZoneKind::Industrial, 22, None),
    (ZoneKind::Farm, 23, None),
];

fn zone_index(code: i32) -> Option<usize> {
    ZONES.iter().position(|(kind, _, _)| kind.repr == code)
}

fn candidates(addons: &[ZoneAddon]) -> [Vec<&ZoneAddon>; ZONES.len()] {
    ZONES.map(|(kind, category, density)| {
        addons
            .iter()
            .filter(|addon| {
                let has = |value| addon.categories.contains(&value);
                has(OBJECT_TYPE)
                    && !has(CONNECTABLE)
                    && !has(PUT_TYPE)
                    && !has(TILE)
                    && has(category)
                    && density.is_none_or(has)
                    && addon.options.iter().any(|option| {
                        let valid_direction =
                            building_direction(option.direction, kind != ZoneKind::Farm);
                        valid_direction && option.available && option.width > 0 && option.height > 0
                    })
            })
            .collect()
    })
}

impl RustCityMap {
    pub(super) fn zone_at(&self, x: i32, y: i32) -> ZoneKind {
        self.tiles
            .get(y as usize)
            .and_then(|row| row.get(x as usize))
            .and_then(|tile| zone_index(tile.reservation))
            .map_or(ZoneKind::None, |index| ZONES[index].0)
    }

    pub(super) fn set_zone(&mut self, tile: BuildTile, zone: ZoneKind) -> bool {
        if tile.has_structure || (zone != ZoneKind::None && zone_index(zone.repr).is_none()) {
            return false;
        }
        let Some(current) = self
            .tiles
            .get_mut(tile.y as usize)
            .and_then(|row| row.get_mut(tile.x as usize))
        else {
            return false;
        };
        if current.reservation == zone.repr {
            return false;
        }
        current.reservation = zone.repr;
        true
    }

    pub(crate) fn zoning_rounds(&self, minutes_delta: i32) -> i64 {
        if minutes_delta <= 0 {
            return 0;
        }
        (i64::from(self.simulation.time().minutes.rem_euclid(MINUTES_PER_ROLL))
            + i64::from(minutes_delta))
            / i64::from(MINUTES_PER_ROLL)
    }

    pub(super) fn will_run_zoning(&self, minutes_delta: i32) -> bool {
        self.zoning_rounds(minutes_delta) > 0
            && self
                .tiles
                .iter()
                .flatten()
                .any(|tile| zone_index(tile.reservation).is_some())
    }

    pub(crate) fn grow_zones(
        &mut self,
        rounds: i64,
        mut input: ZoningInputs,
        mut random_below: impl FnMut(i32) -> i32,
    ) -> Vec<ZoneBuilding> {
        let [width, height] = self.map_size;
        if rounds == 0
            || width <= 0
            || height <= 0
            || input.tiles.len() != width as usize * height as usize
            || self.tiles.len() != height as usize
            || self.tiles.iter().any(|row| row.len() != width as usize)
        {
            return Vec::new();
        }

        let tile_index = |x, y| (y as usize) * width as usize + x as usize;
        let candidates = candidates(&input.addons);
        let mut live_counts: HashMap<_, _> = input
            .addons
            .iter()
            .map(|addon| {
                (
                    addon.addon_id.as_str(),
                    live_building_count(addon.build_limit, &addon.live_object_ids),
                )
            })
            .collect();
        let mut reserved: Vec<_> = self
            .tiles
            .iter()
            .enumerate()
            .flat_map(|(y, row)| {
                row.iter().enumerate().filter_map(move |(x, tile)| {
                    let zone = zone_index(tile.reservation)?;
                    Some((x as i32, y as i32, zone))
                })
            })
            .filter(|&(_, _, zone)| !candidates[zone].is_empty())
            .collect();
        let mut built = Vec::new();
        let mut last_id = input
            .last_object_id
            .max(self.objects.keys().copied().max().unwrap_or(0));
        for _ in 0..rounds {
            reserved.retain(|&(x, y, _)| !input.tiles[tile_index(x, y)].has_structure);
            if reserved.is_empty() {
                break;
            }
            for &(x, y, zone) in &reserved {
                if input.tiles[tile_index(x, y)].has_structure
                    || random_below(ROLL_DENOMINATOR) != 0
                {
                    continue;
                }
                let pool = &candidates[zone];
                let addon = pool[random_below(pool.len() as i32) as usize];
                let requires_road = ZONES[zone].0 != ZoneKind::Farm;
                let request = BuildRequest {
                    x,
                    y,
                    map_width: width,
                    map_height: height,
                    connectable: false,
                    put_type: false,
                    crossable: false,
                    selected_direction: -1,
                    build_limit: addon.build_limit,
                    live_object_ids: Vec::new(),
                    tiles: Vec::new(),
                    options: addon
                        .options
                        .iter()
                        .filter(|option| building_direction(option.direction, requires_road))
                        .cloned()
                        .collect(),
                };
                let live_count = live_counts.get_mut(addon.addon_id.as_str()).unwrap();
                let plan = plan_placement(
                    &request,
                    requires_road,
                    *live_count,
                    |tx, ty| {
                        (tx >= 0 && ty >= 0 && tx < width && ty < height)
                            .then(|| &input.tiles[tile_index(tx, ty)])
                    },
                    |tx, ty| self.tiles[ty as usize][tx as usize].reservation != ZONES[zone].0.repr,
                );
                if !plan.allowed {
                    continue;
                }
                let placement = plan.placement;
                let Some(object_id) = last_id.checked_add(1) else {
                    return built;
                };
                self.add_object(
                    object_id,
                    addon.addon_id.clone(),
                    String::new(),
                    "Normal".into(),
                    direction_name(placement.direction).into(),
                    placement.x,
                    placement.y,
                    true,
                );
                for ty in placement.y..placement.y + placement.height {
                    for tx in placement.x..placement.x + placement.width {
                        input.tiles[tile_index(tx, ty)].has_structure = true;
                        let tile = &mut self.tiles[ty as usize][tx as usize];
                        tile.reservation = ZoneKind::None.repr;
                        tile.object_structs.push(RustTileObjectReference {
                            object_id,
                            relative_x: tx - placement.x,
                            relative_y: ty - placement.y,
                            visible: true,
                        });
                    }
                }
                built.push(ZoneBuilding {
                    object_id,
                    addon_id: addon.addon_id.clone(),
                    direction: placement.direction,
                    x: placement.x,
                    y: placement.y,
                    width: placement.width,
                    height: placement.height,
                });
                last_id = object_id;
                *live_count += 1;
            }
        }
        built
    }
}

#[cfg(test)]
mod tests {
    use super::{HIGH_DENSITY, LOW_DENSITY, OBJECT_TYPE, ZONES};
    use crate::citymap::{
        RustCityMap, ffi,
        ffi::{BuildTile, ZoneAddon, ZoneKind, ZoningInputs},
        models::RustTile,
        new_city_map,
        tests::sample_map_path,
    };
    use std::time::{SystemTime, UNIX_EPOCH};

    fn tile(x: i32, y: i32, road: bool) -> BuildTile {
        BuildTile {
            x,
            y,
            has_road: road,
            has_structure: road,
            has_connectable: road,
            has_nonconnectable_structure: false,
        }
    }

    fn city(width: i32, height: i32) -> Box<RustCityMap> {
        let mut city = new_city_map();
        city.addon_set_name = "Normal".into();
        city.map_size = [width, height];
        city.tiles = vec![vec![RustTile::default(); width as usize]; height as usize];
        city
    }

    fn inputs(city: &RustCityMap, roads: &[(i32, i32)], addons: Vec<ZoneAddon>) -> ZoningInputs {
        let [width, height] = city.map_size;
        ZoningInputs {
            last_object_id: 42,
            tiles: (0..height)
                .flat_map(|y| (0..width).map(move |x| tile(x, y, roads.contains(&(x, y)))))
                .collect(),
            addons,
        }
    }

    fn addon(
        id: &str,
        use_category: i32,
        density: Option<i32>,
        width: i32,
        directions: &[i32],
    ) -> ZoneAddon {
        let mut categories = vec![OBJECT_TYPE, use_category];
        categories.extend(density);
        ZoneAddon {
            addon_id: id.into(),
            categories,
            build_limit: 0,
            live_object_ids: Vec::new(),
            options: directions
                .iter()
                .map(|&direction| ffi::BuildOption {
                    direction,
                    width,
                    height: 1,
                    available: true,
                })
                .collect(),
        }
    }

    #[test]
    fn paused_month_end_skips_finance_and_zoning_until_resumed() {
        let mut city = city(2, 2);
        let mut simulation = city.simulation.save_state();
        simulation.time.month = 12;
        simulation.time.date = 31;
        simulation.time.hour = 23;
        simulation.time.minutes = 59;
        city.simulation.restore_save_state(simulation, Vec::new());
        assert!(city.set_zone(tile(0, 1, false), ZoneKind::HighResidential));
        let before = city.simulation_snapshot();
        let tick = |city: &mut RustCityMap, elapsed_ns| {
            let minutes = city.consume_elapsed_time(elapsed_ns);
            let objects = if city.will_run_daily_update(minutes) {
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
                }]
            } else {
                Vec::new()
            };
            let zoning = if city.will_run_zoning(minutes) {
                inputs(
                    city,
                    &[(0, 0)],
                    vec![addon("apartment", 19, Some(HIGH_DENSITY), 1, &[1])],
                )
            } else {
                ZoningInputs::default()
            };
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
                objects,
                zoning,
            )
        };

        city.toggle_simulation_pause();
        city.set_simulation_speed(ffi::SimulationSpeed::Maximum);
        let paused = tick(&mut city, 10_000_000_000);
        assert!(paused.snapshot.paused);
        assert_eq!(paused.snapshot.time.minutes, 59);
        assert_eq!(paused.snapshot.time.date, 31);
        assert_eq!(paused.snapshot.temperature, before.temperature);
        assert_eq!(paused.snapshot.money, before.money);
        assert!(paused.zone_buildings.is_empty());
        assert_eq!(city.zone_at(0, 1).repr, ZoneKind::HighResidential.repr);
        assert!(city.monthly_history().is_empty());

        city.charge_construction_cost();
        city.toggle_simulation_pause();
        let resumed = tick(&mut city, 20_000_000).snapshot;
        assert_eq!(
            (resumed.time.year, resumed.time.month, resumed.time.date),
            (2025, 1, 1)
        );
        assert_eq!(resumed.time.minutes, 9);
        assert_eq!(resumed.money, before.money - 5 - 100);
        assert_eq!(tick(&mut city, 20_000_000).snapshot.money, resumed.money);
        let history = city.monthly_history();
        assert_eq!(history.len(), 1);
        assert_eq!((history[0].year, history[0].month), (2025, 1));
    }

    #[test]
    fn only_vacant_tiles_can_be_zoned_rezoned_or_cleared() {
        let mut city = city(2, 1);
        let vacant = tile(0, 0, false);
        let occupied = tile(1, 0, true);
        assert_eq!(city.zone_at(0, 0).repr, ZoneKind::None.repr);
        assert!(!city.set_zone(tile(-1, 0, false), ZoneKind::Farm));
        assert!(!city.set_zone(occupied, ZoneKind::Farm));
        assert!(city.set_zone(vacant.clone(), ZoneKind::LowCommercial));
        assert!(city.set_zone(vacant.clone(), ZoneKind::HighCommercial));
        assert_eq!(city.zone_at(0, 0).repr, ZoneKind::HighCommercial.repr);
        assert!(city.set_zone(vacant, ZoneKind::None));
        assert_eq!(city.zone_at(0, 0).repr, ZoneKind::None.repr);
        assert_eq!(city.zone_at(1, 0).repr, ZoneKind::None.repr);
    }

    #[test]
    fn hourly_rolls_pick_only_the_matching_density_and_construction_is_free() {
        let mut city = city(2, 2);
        let mut simulation = city.simulation.save_state();
        simulation.time.minutes = 58;
        city.simulation.restore_save_state(simulation, Vec::new());
        assert!(city.set_zone(tile(0, 1, false), ZoneKind::HighResidential));
        assert!(!city.will_run_zoning(1));
        assert!(city.will_run_zoning(2));
        assert_eq!(city.zoning_rounds(62), 2);
        assert_eq!(city.zoning_rounds(0), 0);
        let inputs = || {
            vec![
                addon("house", 19, Some(LOW_DENSITY), 1, &[1]),
                addon("apartment", 19, Some(HIGH_DENSITY), 1, &[1]),
                addon("store", 20, Some(HIGH_DENSITY), 1, &[1]),
            ]
        };
        let money = city.simulation_snapshot().money;
        let roads = [(0, 0)];
        let input = self::inputs(&city, &roads, inputs());
        assert!(city.grow_zones(1, input, |_| 1).is_empty());
        assert_eq!(city.zone_at(0, 1).repr, ZoneKind::HighResidential.repr);
        let input = self::inputs(&city, &roads, inputs());
        let built = city.grow_zones(1, input, |_| 0);
        assert_eq!(built.len(), 1);
        assert_eq!(built[0].addon_id, "apartment");
        assert_eq!(built[0].direction, 1);
        assert_eq!(built[0].object_id, 43);
        assert_eq!(city.tiles[1][0].object_structs[0].object_id, 43);
        assert_eq!(city.zone_at(0, 1).repr, ZoneKind::None.repr);
        assert_eq!(city.simulation_snapshot().money, money);
        city.charge_construction_cost();
        assert!(city.simulation_snapshot().money < money);
    }

    #[test]
    fn failed_and_missing_candidates_keep_the_reservation_for_later_updates() {
        let mut city = city(2, 2);
        assert!(city.set_zone(tile(0, 1, false), ZoneKind::LowCommercial));
        let money = city.simulation_snapshot().money;
        let input = inputs(
            &city,
            &[(0, 0)],
            vec![addon("high density", 20, Some(HIGH_DENSITY), 1, &[1])],
        );
        assert!(
            city.grow_zones(1, input, |_| panic!("no matching candidate"))
                .is_empty()
        );
        let input = inputs(
            &city,
            &[(0, 0)],
            vec![addon("too wide", 20, Some(LOW_DENSITY), 3, &[1])],
        );
        assert!(city.grow_zones(1, input, |_| 0).is_empty());
        let input = inputs(
            &city,
            &[],
            vec![addon("store", 20, Some(LOW_DENSITY), 1, &[1])],
        );
        assert!(city.grow_zones(1, input, |_| 0).is_empty());
        assert!(city.objects.is_empty());
        assert!(city.tiles[1][0].object_structs.is_empty());
        assert_eq!(city.zone_at(0, 1).repr, ZoneKind::LowCommercial.repr);
        assert_eq!(city.simulation_snapshot().money, money);
        let input = inputs(
            &city,
            &[(0, 0)],
            vec![addon("store", 20, Some(LOW_DENSITY), 1, &[1])],
        );
        assert_eq!(city.grow_zones(1, input, |_| 0).len(), 1);
    }

    #[test]
    fn farms_need_no_road_and_cannot_cover_other_reservations_or_structures() {
        let mut city = city(3, 1);
        assert!(city.set_zone(tile(0, 0, false), ZoneKind::Farm));
        assert!(city.set_zone(tile(1, 0, false), ZoneKind::Industrial));
        let farms = || vec![addon("field", 23, None, 2, &[0])];
        let input = inputs(&city, &[], farms());
        assert!(city.grow_zones(1, input, |_| 0).is_empty());
        assert_eq!(city.zone_at(0, 0).repr, ZoneKind::Farm.repr);
        assert_eq!(city.zone_at(1, 0).repr, ZoneKind::Industrial.repr);
        assert!(city.set_zone(tile(1, 0, false), ZoneKind::Farm));
        let input = inputs(&city, &[(1, 0)], farms());
        assert!(city.grow_zones(1, input, |_| 0).is_empty());
        let input = inputs(&city, &[], farms());
        let built = city.grow_zones(1, input, |_| 0);
        assert_eq!(built.len(), 1);
        assert_eq!(
            (built[0].x, built[0].y, built[0].width, built[0].height),
            (0, 0, 2, 1)
        );
        assert_eq!(city.zone_at(0, 0).repr, ZoneKind::None.repr);
        assert_eq!(city.zone_at(1, 0).repr, ZoneKind::None.repr);
        assert_eq!(city.tiles[0][1].object_structs[0].relative_x, 1);
    }

    #[test]
    fn road_front_building_requires_the_same_zone_on_its_entire_footprint() {
        let mut city = city(1, 3);
        let zone = ZoneKind::HighResidential;
        assert!(city.set_zone(tile(0, 1, false), zone));
        let apartments = || {
            let mut apartment = addon("apartment", 19, Some(HIGH_DENSITY), 1, &[2]);
            apartment.options[0].height = 2;
            vec![apartment]
        };
        let roads = [(0, 2)];
        let input = inputs(&city, &roads, apartments());
        assert!(city.grow_zones(1, input, |_| 0).is_empty());
        assert!(city.objects.is_empty());
        assert_eq!(city.zone_at(0, 0).repr, ZoneKind::None.repr);
        assert_eq!(city.zone_at(0, 1).repr, zone.repr);

        assert!(city.set_zone(tile(0, 0, false), zone));
        let input = inputs(&city, &roads, apartments());
        let built = city.grow_zones(1, input, |_| 0);
        assert_eq!(built.len(), 1);
        let building = &built[0];
        assert_eq!(
            (building.x, building.y, building.width, building.height),
            (0, 0, 1, 2)
        );
        assert_eq!(city.zone_at(0, 0).repr, ZoneKind::None.repr);
        assert_eq!(city.zone_at(0, 1).repr, ZoneKind::None.repr);
    }

    #[test]
    fn two_buildings_cannot_claim_overlapping_footprints_in_one_update() {
        let mut city = city(5, 2);
        for x in 0..4 {
            assert!(city.set_zone(tile(x, 1, false), ZoneKind::Office));
        }
        let input = inputs(
            &city,
            &[(0, 0), (4, 1)],
            vec![addon("office", 21, None, 3, &[1, 5])],
        );
        let built = city.grow_zones(2, input, |_| 0);
        assert_eq!(built.len(), 1);
        assert_eq!((built[0].x, built[0].y, built[0].width), (0, 1, 3));
        assert_eq!(city.zone_at(3, 1).repr, ZoneKind::Office.repr);
        assert!(city.tiles[1][3].object_structs.is_empty());
    }

    #[test]
    fn corner_growth_obeys_the_live_limit_and_retries_after_demolition() {
        let mut city = city(6, 2);
        let zone = ZoneKind::HighCommercial;
        for x in [0, 1, 3, 4] {
            assert!(city.set_zone(tile(x, 1, false), zone));
        }
        let corner_store = |live_object_ids| {
            let mut store = addon("corner store", 20, Some(HIGH_DENSITY), 2, &[6]);
            store.build_limit = 1;
            store.live_object_ids = live_object_ids;
            vec![store]
        };

        let roads = [(1, 0), (2, 1), (4, 0), (5, 1)];
        let input = inputs(&city, &roads, corner_store(vec![]));
        let money = city.simulation_snapshot().money;
        let built = city.grow_zones(2, input, |_| 0);
        assert_eq!(built.len(), 1);
        let id = built[0].object_id;
        assert_eq!(
            (built[0].x, built[0].y, built[0].width, built[0].direction),
            (0, 1, 2, 6)
        );
        assert_eq!(city.tiles[1][0].object_structs[0].object_id, id);
        assert_eq!(city.tiles[1][1].object_structs[0].object_id, id);
        assert_eq!(city.zone_at(3, 1).repr, zone.repr);
        assert_eq!(city.zone_at(4, 1).repr, zone.repr);

        // The next update receives the authoritative C++ snapshot of live objects.
        let input = inputs(&city, &roads, corner_store(vec![id]));
        assert!(city.grow_zones(1, input, |_| 0).is_empty());
        city.objects.remove(&id);
        for x in [0, 1] {
            city.tiles[1][x].object_structs.clear();
        }
        let input = inputs(&city, &roads, corner_store(vec![]));
        let rebuilt = city.grow_zones(1, input, |_| 0);
        assert_eq!(rebuilt.len(), 1);
        assert_eq!((rebuilt[0].x, rebuilt[0].width), (3, 2));
        assert_eq!(city.zone_at(4, 1).repr, ZoneKind::None.repr);
        assert_eq!(city.simulation_snapshot().money, money);
    }

    #[test]
    fn cbj_round_trip_preserves_a_map_fully_zoned_for_low_density_residential() {
        let mut city = city(2, 2);
        for y in 0..2 {
            for x in 0..2 {
                assert!(city.set_zone(tile(x, y, false), ZoneKind::LowResidential));
            }
        }
        let unique = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let path = sample_map_path(&format!(
            "all-residential-{}-{unique}.cbj",
            std::process::id()
        ));
        let path_string = path.to_string_lossy().into_owned();
        assert!(city.save_to_file(path_string.clone()));

        let mut loaded = new_city_map();
        let result = loaded.load_city_map(path_string);
        std::fs::remove_file(path).unwrap();
        assert!(result.success, "{}", result.error_message);
        assert!(loaded.commit_loaded_city_map());
        for y in 0..2 {
            for x in 0..2 {
                assert!(loaded.zone_at(x, y) == ZoneKind::LowResidential);
            }
        }
        assert!(loaded.will_run_zoning(60));
    }

    #[test]
    fn reservation_codes_survive_cpp_save_sync_and_cbj_reload() {
        let mut city = city(9, 1);
        for (x, &(zone, _, _)) in ZONES.iter().enumerate() {
            assert!(city.set_zone(tile(x as i32, 0, false), zone));
        }
        city.tiles[0][7].reservation = 5; // Legacy public facility code.
        let expected = [0, 6, 1, 7, 2, 3, 4, 5, -1];
        let basic_tile = || ffi::RawTileData {
            residents: 0,
            workers_commercial: 0,
            workers_office: 0,
            workers_industrial: 0,
            workers_farm: 0,
            workers_public: 0,
            students: 0,
        };
        city.bulk_set_tiles(&(0..9).map(|_| basic_tile()).collect::<Vec<_>>(), 9, 1);
        let unique = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let path = sample_map_path(&format!("zoning-{}-{unique}.cbj", std::process::id()));
        let path_string = path.to_string_lossy().into_owned();
        assert!(city.save_to_file(path_string.clone()));
        let mut loaded = new_city_map();
        let load = loaded.load_city_map(path_string);
        std::fs::remove_file(path).unwrap();
        assert!(load.success, "{}", load.error_message);
        assert!(loaded.commit_loaded_city_map());
        for (tile, code) in loaded.tiles[0].iter().zip(expected) {
            assert_eq!(tile.reservation, code);
        }
        assert_eq!(loaded.zone_at(0, 0).repr, ZoneKind::LowResidential.repr);
        assert_eq!(loaded.zone_at(2, 0).repr, ZoneKind::LowCommercial.repr);
        assert_eq!(loaded.zone_at(7, 0).repr, ZoneKind::None.repr);

        loaded.set_simulation_speed(ffi::SimulationSpeed::Maximum);
        loaded.toggle_simulation_pause();
        loaded.set_new_city_metadata("new city".into(), "Normal".into());
        assert!(!loaded.simulation_snapshot().paused);
        assert!(loaded.simulation_snapshot().speed == ffi::SimulationSpeed::Normal);
        loaded.bulk_set_tiles(&[basic_tile()], 1, 1);
        assert_eq!(loaded.zone_at(0, 0).repr, ZoneKind::None.repr);
    }
}
