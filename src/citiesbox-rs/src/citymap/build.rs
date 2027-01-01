use super::ffi::{BuildDecision, BuildOption, BuildPlacement, BuildRequest, BuildTile};
use std::collections::{HashMap, HashSet};

const NORTH: i32 = 1;
const SOUTH: i32 = 2;
const EAST: i32 = 5;
const WEST: i32 = 9;
const NORTH_EAST: i32 = NORTH + EAST;
const SOUTH_EAST: i32 = SOUTH + EAST;
const NORTH_WEST: i32 = NORTH + WEST;
const SOUTH_WEST: i32 = SOUTH + WEST;

pub(super) fn building_direction(direction: i32, requires_road: bool) -> bool {
    matches!(
        direction,
        NORTH | SOUTH | EAST | WEST | NORTH_EAST | SOUTH_EAST | NORTH_WEST | SOUTH_WEST
    ) || (!requires_road && direction == 0)
}

pub(super) fn direction_name(direction: i32) -> &'static str {
    match direction {
        NORTH => "North",
        SOUTH => "South",
        EAST => "East",
        WEST => "West",
        NORTH_EAST => "NorthEast",
        SOUTH_EAST => "SouthEast",
        NORTH_WEST => "NorthWest",
        SOUTH_WEST => "SouthWest",
        _ => "None",
    }
}

fn facing(direction: i32) -> (i32, i32) {
    let x = match direction {
        EAST | NORTH_EAST | SOUTH_EAST => 1,
        WEST | NORTH_WEST | SOUTH_WEST => -1,
        _ => 0,
    };
    let y = match direction {
        SOUTH | SOUTH_EAST | SOUTH_WEST => 1,
        NORTH | NORTH_EAST | NORTH_WEST => -1,
        _ => 0,
    };
    (x, y)
}

pub(super) fn live_building_count(limit: u32, ids: &[i32]) -> usize {
    if limit == 0 {
        return 0;
    }
    ids.iter().collect::<HashSet<_>>().len()
}

#[derive(Clone, Copy)]
enum Rejection {
    NeedsRoad = 1,
    NoRoom = 2,
    Occupied = 3,
    OutsideMap = 4,
    BuildLimit = 5,
    NeedsCorner = 6,
}

impl Rejection {
    fn message(self) -> &'static str {
        match self {
            Self::NeedsRoad => "道路に隣接していないため、建設できません。",
            Self::NoRoom => "この向きで建設するための土地がありません。",
            Self::Occupied => "既存の道路または建物があるため、建設できません。",
            Self::OutsideMap => "マップの範囲外には建設できません。",
            Self::BuildLimit => "このアドオンの建設数が上限に達しています。",
            Self::NeedsCorner => "指定の二方向に道路がある角地に建設してください。",
        }
    }
}

fn decision(
    result: Result<BuildPlacement, Rejection>,
    candidates: Vec<BuildPlacement>,
) -> BuildDecision {
    match result {
        Ok(placement) => BuildDecision {
            allowed: true,
            placement,
            candidates,
            error_code: 0,
            error_message: String::new(),
        },
        Err(error) => BuildDecision {
            allowed: false,
            placement: BuildPlacement::default(),
            candidates,
            error_message: error.message().into(),
            error_code: error as i32,
        },
    }
}

pub(super) fn plan_build(request: BuildRequest) -> BuildDecision {
    let tiles: HashMap<_, _> = request.tiles.iter().map(|t| ((t.x, t.y), t)).collect();
    plan_placement(
        &request,
        !request.connectable,
        live_building_count(request.build_limit, &request.live_object_ids),
        |x, y| tiles.get(&(x, y)).copied(),
        |_, _| false,
    )
}

pub(super) fn plan_placement<'a>(
    request: &BuildRequest,
    requires_road: bool,
    live_count: usize,
    tile_at: impl Fn(i32, i32) -> Option<&'a BuildTile>,
    blocks_footprint: impl Fn(i32, i32) -> bool,
) -> BuildDecision {
    let (x, y) = (request.x, request.y);
    if x < 0 || y < 0 || x >= request.map_width || y >= request.map_height {
        return decision(Err(Rejection::OutsideMap), Vec::new());
    }
    if request.build_limit != 0 && live_count >= request.build_limit as usize {
        return decision(Err(Rejection::BuildLimit), Vec::new());
    }
    // Terrain tools intentionally replace whatever is on the target tile.
    if request.put_type {
        let placement = BuildPlacement {
            x,
            y,
            width: 1,
            height: 1,
            ..BuildPlacement::default()
        };
        return decision(Ok(placement), vec![placement]);
    }
    let can_cross = |tile: &BuildTile| {
        request.connectable
            && request.crossable
            && tile.has_connectable
            && !tile.has_nonconnectable_structure
    };
    if tile_at(x, y).is_some_and(|tile| tile.has_structure && !can_cross(tile)) {
        return decision(Err(Rejection::Occupied), Vec::new());
    }

    let validate = |option: &BuildOption| {
        let (dx, dy) = facing(option.direction);
        let corner = dx != 0 && dy != 0;
        let road = |tx, ty| tile_at(tx, ty).is_some_and(|tile| tile.has_road);
        if !request.connectable && corner && (!road(x + dx, y) || !road(x, y + dy)) {
            return Err(Rejection::NeedsCorner);
        }
        if requires_road && !corner && ((dx == 0 && dy == 0) || !road(x + dx, y + dy)) {
            return Err(Rejection::NeedsRoad);
        }
        let (width, height) = (option.width, option.height);
        if width <= 0 || height <= 0 {
            return Err(Rejection::NoRoom);
        }
        // Corners expand away from both roads. Cardinal variants retain their existing origins.
        let origin_x = if dx > 0 && (!request.connectable || !corner) {
            x - (width - 1)
        } else {
            x
        };
        let origin_y = if (!request.connectable && dy > 0) || (!corner && (dy > 0 || dx != 0)) {
            y - (height - 1)
        } else {
            y
        };
        if origin_x < 0
            || origin_y < 0
            || width > request.map_width - origin_x
            || height > request.map_height - origin_y
        {
            return Err(Rejection::OutsideMap);
        }
        for ty in origin_y..origin_y + height {
            for tx in origin_x..origin_x + width {
                let tile = tile_at(tx, ty).ok_or(Rejection::NoRoom)?;
                if tile.has_structure && ((tx, ty) != (x, y) || !can_cross(tile)) {
                    return Err(Rejection::Occupied);
                }
                if blocks_footprint(tx, ty) {
                    return Err(Rejection::NoRoom);
                }
            }
        }
        Ok(BuildPlacement {
            x: origin_x,
            y: origin_y,
            width,
            height,
            direction: option.direction,
            facing_x: dx,
            facing_y: dy,
        })
    };

    let mut candidates = Vec::new();
    let mut selected = Err(Rejection::NoRoom);
    let mut fallback = None;
    for option in request.options.iter().filter(|option| option.available) {
        let result = validate(option);
        match result {
            Ok(placement) => candidates.push(placement),
            Err(error) => {
                let priority = |error| match error {
                    Rejection::Occupied => 4,
                    Rejection::OutsideMap => 3,
                    Rejection::NoRoom => 2,
                    Rejection::NeedsRoad => 1,
                    _ => 0,
                };
                if fallback.is_none_or(|current| priority(error) > priority(current)) {
                    fallback = Some(error);
                }
            }
        }
        if option.direction == request.selected_direction {
            selected = result;
        }
    }
    if request.selected_direction == -1 {
        selected = candidates
            .first()
            .copied()
            .ok_or(fallback.unwrap_or(Rejection::NoRoom));
    }
    decision(selected, candidates)
}

#[cfg(test)]
mod tests {
    use super::{
        EAST, NORTH, NORTH_EAST, NORTH_WEST, Rejection, SOUTH_EAST, SOUTH_WEST, direction_name,
        plan_build,
    };
    use crate::citymap::ffi::{BuildOption, BuildRequest, BuildTile};

    fn tile(x: i32, y: i32, road: bool, structure: bool) -> BuildTile {
        BuildTile {
            x,
            y,
            has_road: road,
            has_structure: structure,
            has_connectable: road,
            has_nonconnectable_structure: structure && !road,
        }
    }

    fn request() -> BuildRequest {
        BuildRequest {
            x: 1,
            y: 1,
            map_width: 4,
            map_height: 4,
            connectable: false,
            put_type: false,
            crossable: false,
            selected_direction: -1,
            build_limit: 0,
            live_object_ids: Vec::new(),
            tiles: vec![tile(1, 1, false, false), tile(1, 0, false, false)],
            options: vec![BuildOption {
                direction: NORTH,
                width: 1,
                height: 1,
                available: true,
            }],
        }
    }

    #[test]
    fn reports_each_build_rejection() {
        let mut input = request();
        assert_eq!(plan_build(input.clone()).error_code, 1);
        input.tiles[1].has_road = true;
        input.options[0].width = 5;
        assert_eq!(plan_build(input.clone()).error_code, 4);
        input.options[0].width = 1;
        input.tiles[0].has_structure = true;
        assert_eq!(plan_build(input).error_code, 3);
    }

    #[test]
    fn chooses_an_available_adjacent_road() {
        let mut input = request();
        input.tiles[1].has_road = true;
        let result = plan_build(input);
        assert!(result.allowed);
        assert_eq!(result.placement.direction, NORTH);
    }

    fn clear_map(input: &mut BuildRequest, roads: &[(i32, i32)]) {
        input.tiles = (0..input.map_height)
            .flat_map(|y| {
                (0..input.map_width).map(move |x| {
                    let road = roads.contains(&(x, y));
                    tile(x, y, road, road)
                })
            })
            .collect();
    }

    fn option(direction: i32, width: i32, height: i32) -> BuildOption {
        BuildOption {
            direction,
            width,
            height,
            available: true,
        }
    }

    #[test]
    fn bundled_department_store_requires_two_orthogonal_roads() {
        let data: serde_json::Value = serde_json::from_str(include_str!(
            "../../../../Linux/addons/Normal/buildings/commercial/high_density/L-Department_Store/L-Department_Store.adj"
        ).trim_start_matches('\u{feff}')).unwrap();
        let mut input = request();
        input.options = data["Types"][0]["Directions"]
            .as_array()
            .unwrap()
            .iter()
            .map(|definition| {
                let direction = [NORTH_EAST, SOUTH_EAST, NORTH_WEST, SOUTH_WEST]
                    .into_iter()
                    .find(|&direction| definition["direction_name"] == direction_name(direction))
                    .unwrap();
                option(
                    direction,
                    definition["squares"]["width"].as_i64().unwrap() as i32,
                    definition["squares"]["height"].as_i64().unwrap() as i32,
                )
            })
            .collect();

        for roads in [&[(1, 0)][..], &[(1, 0), (2, 0)], &[(1, 0), (1, 2)]] {
            clear_map(&mut input, roads);
            assert_eq!(
                plan_build(input.clone()).error_code,
                Rejection::NeedsCorner as i32
            );
        }
        for (direction, second_road) in [(NORTH_EAST, (2, 1)), (NORTH_WEST, (0, 1))] {
            clear_map(&mut input, &[(1, 0), second_road]);
            let preview = plan_build(input.clone());
            assert!(preview.allowed);
            assert_eq!(preview.placement.direction, direction);
            assert_eq!(preview.candidates.len(), 1);
        }
    }

    #[test]
    fn multi_tile_corners_extend_away_from_both_roads() {
        let mut input = request();
        input.map_width = 8;
        input.map_height = 8;
        (input.x, input.y) = (3, 3);
        for (direction, road_x, road_y, origin_x, origin_y) in [
            (NORTH_EAST, 4, 2, 2, 3),
            (SOUTH_EAST, 4, 4, 2, 1),
            (NORTH_WEST, 2, 2, 3, 3),
            (SOUTH_WEST, 2, 4, 3, 1),
        ] {
            clear_map(&mut input, &[(road_x, 3), (3, road_y)]);
            input.options = vec![option(direction, 2, 3)];
            let preview = plan_build(input.clone());
            assert!(preview.allowed);
            let p = preview.placement;
            assert_eq!((p.x, p.y, p.width, p.height), (origin_x, origin_y, 2, 3));
            input.selected_direction = direction;
            let confirmed = plan_build(input.clone()).placement;
            assert_eq!(
                (
                    confirmed.x,
                    confirmed.y,
                    confirmed.width,
                    confirmed.height,
                    confirmed.direction
                ),
                (p.x, p.y, p.width, p.height, p.direction)
            );
            input
                .tiles
                .iter_mut()
                .find(|tile| (tile.x, tile.y) == (p.x, p.y))
                .unwrap()
                .has_structure = true;
            assert_eq!(
                plan_build(input.clone()).error_code,
                Rejection::Occupied as i32
            );
            input.selected_direction = -1;
        }
        input.options = vec![option(NORTH_EAST, 2, 3)];
        (input.x, input.y) = (0, 1);
        clear_map(&mut input, &[(0, 0), (1, 1)]);
        assert_eq!(plan_build(input).error_code, Rejection::OutsideMap as i32);
    }

    #[test]
    fn rejects_a_stale_selection_even_when_another_direction_is_available() {
        let mut input = request();
        input.options = vec![option(NORTH, 1, 1), option(EAST, 1, 1)];
        clear_map(&mut input, &[(1, 0), (2, 1)]);
        let automatic = plan_build(input.clone());
        assert_eq!(automatic.candidates.len(), 2);
        assert_eq!(automatic.placement.direction, NORTH);
        input.selected_direction = EAST;
        assert_eq!(plan_build(input.clone()).placement.direction, EAST);
        clear_map(&mut input, &[(1, 0)]);
        let failed = plan_build(input);
        assert!(!failed.allowed);
        assert_eq!(failed.error_code, Rejection::NeedsRoad as i32);
        assert_eq!(failed.candidates.len(), 1);
        assert_eq!(failed.candidates[0].direction, NORTH);
    }

    #[test]
    fn limit_counts_unique_live_ids_and_only_blocks_new_buildings() {
        let mut input = request();
        clear_map(&mut input, &[(1, 0)]);
        input.build_limit = 2;
        input.live_object_ids = vec![41, 41, 41, 41];
        assert!(plan_build(input.clone()).allowed);

        input.live_object_ids.extend([42, 43]);
        assert_eq!(
            plan_build(input.clone()).error_code,
            Rejection::BuildLimit as i32
        );
        let mut unlimited = input.clone();
        unlimited.build_limit = 0;
        assert!(plan_build(unlimited).allowed);

        input.live_object_ids.retain(|&id| id == 41);
        assert!(plan_build(input).allowed);
    }
}
