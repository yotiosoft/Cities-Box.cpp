use super::ffi::{BuildDecision, BuildRequest, BuildTile};

const NORTH: i32 = 1;
const SOUTH: i32 = 2;
const EAST: i32 = 5;
const WEST: i32 = 9;

pub(super) struct Placement {
    pub x: i32,
    pub y: i32,
    pub width: i32,
    pub height: i32,
    pub direction: i32,
}

fn denied(code: i32, message: &str) -> BuildDecision {
    BuildDecision {
        allowed: false,
        direction: 0,
        error_code: code,
        error_message: message.to_string(),
    }
}

pub(super) fn plan_build(request: BuildRequest) -> BuildDecision {
    let lookup = |x, y| request.tiles.iter().find(|tile| tile.x == x && tile.y == y);
    match plan_placement(&request, !request.connectable, lookup, |_, _| false) {
        Ok(placement) => BuildDecision {
            allowed: true,
            direction: placement.direction,
            error_code: 0,
            error_message: String::new(),
        },
        Err(error) => error,
    }
}

pub(super) fn plan_placement<'a>(
    request: &BuildRequest,
    requires_road: bool,
    tile_at: impl Fn(i32, i32) -> Option<&'a BuildTile>,
    blocks_footprint: impl Fn(i32, i32) -> bool,
) -> Result<Placement, BuildDecision> {
    if request.x < 0
        || request.y < 0
        || request.x >= request.map_width
        || request.y >= request.map_height
    {
        return Err(denied(4, "マップの範囲外には建設できません。"));
    }
    if request.put_type {
        return Ok(Placement {
            x: request.x,
            y: request.y,
            width: 1,
            height: 1,
            direction: 0,
        });
    }

    if tile_at(request.x, request.y).is_some_and(|tile| {
        tile.has_structure && (!request.crossable || tile.has_nonconnectable_structure)
    }) {
        return Err(denied(
            3,
            "既存の道路または建物があるため、建設できません。",
        ));
    }

    let mut has_road = false;
    let mut has_obstacle = false;
    for option in &request.options {
        let (dx, dy) = match option.direction {
            NORTH => (0, -1),
            SOUTH => (0, 1),
            EAST => (1, 0),
            WEST => (-1, 0),
            _ => (0, 0),
        };
        if requires_road {
            if !tile_at(request.x + dx, request.y + dy).is_some_and(|tile| tile.has_road) {
                continue;
            }
            has_road = true;
        }
        if !option.available || option.width <= 0 || option.height <= 0 {
            continue;
        }
        let x = request.x
            - if option.direction == EAST {
                option.width - 1
            } else {
                0
            };
        let y = request.y
            - if matches!(option.direction, EAST | SOUTH | WEST) {
                option.height - 1
            } else {
                0
            };
        if x < 0
            || y < 0
            || option.width > request.map_width - x
            || option.height > request.map_height - y
        {
            continue;
        }
        let clear = (y..y + option.height).all(|ty| {
            (x..x + option.width).all(|tx| {
                let Some(tile) = tile_at(tx, ty) else {
                    return false;
                };
                let can_cross = request.crossable
                    && request.connectable
                    && tx == request.x
                    && ty == request.y
                    && tile.has_connectable
                    && !tile.has_nonconnectable_structure;
                let occupied = tile.has_structure && !can_cross;
                has_obstacle |= occupied;
                !occupied && !blocks_footprint(tx, ty)
            })
        });
        if clear {
            return Ok(Placement {
                x,
                y,
                width: option.width,
                height: option.height,
                direction: option.direction,
            });
        }
    }
    Err(if requires_road && !has_road {
        denied(1, "道路に隣接していないため、建設できません。")
    } else if has_obstacle {
        denied(3, "既存の道路または建物があるため、建設できません。")
    } else {
        denied(2, "周囲に建設するための土地がないため、建設できません。")
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::citymap::ffi::{BuildOption, BuildTile};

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
        assert_eq!(plan_build(input.clone()).error_code, 2);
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
        assert_eq!(result.direction, NORTH);
    }
}
