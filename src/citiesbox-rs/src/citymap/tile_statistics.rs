use super::{
    RustCityMap,
    ffi::{DistrictKind, NoiseBand, ZoneKind},
};

// Bits in the per-object masks passed by C++ correspond to CategoryID in Enums.hpp.
const CONNECTABLE: u64 = 1 << 1;
const TRANSPORT: u64 = CONNECTABLE | (1 << 2) | (1 << 6) | (1 << 9);
const TERRAIN: u64 = 1 << 37;
const LEGACY_PUBLIC_RESERVATION: i32 = 5;
const DISTRICTS: [(u64, DistrictKind); 6] = [
    (1 << 19, DistrictKind::Residential),
    (1 << 20, DistrictKind::Commercial),
    (1 << 21, DistrictKind::Office),
    (1 << 22, DistrictKind::Industrial),
    (1 << 23, DistrictKind::Farm),
    (1 << 24, DistrictKind::Public),
];

impl RustCityMap {
    pub(super) fn district_at(&self, x: i32, y: i32, object_categories: &[u64]) -> DistrictKind {
        let mut occupied = false;
        for &categories in object_categories {
            if categories & TRANSPORT != 0 {
                occupied = true;
                continue;
            }
            if categories & TERRAIN != 0 {
                continue;
            }
            occupied = true;
            if let Some((_, district)) = DISTRICTS
                .into_iter()
                .find(|(category, _)| categories & category != 0)
            {
                return district;
            }
        }
        if occupied {
            return DistrictKind::None;
        }
        match self.zone_at(x, y) {
            ZoneKind::LowResidential | ZoneKind::HighResidential => DistrictKind::Residential,
            ZoneKind::LowCommercial | ZoneKind::HighCommercial => DistrictKind::Commercial,
            ZoneKind::Office => DistrictKind::Office,
            ZoneKind::Industrial => DistrictKind::Industrial,
            ZoneKind::Farm => DistrictKind::Farm,
            _ => self
                .tiles
                .get(y as usize)
                .and_then(|row| row.get(x as usize))
                .filter(|tile| tile.reservation == LEGACY_PUBLIC_RESERVATION)
                .map_or(DistrictKind::None, |_| DistrictKind::Public),
        }
    }
}

pub(super) fn noise_band(noise_rate: i32) -> NoiseBand {
    match noise_rate {
        ..=-50 => NoiseBand::AtMostMinus50,
        -49..=-1 => NoiseBand::Minus49ToMinus1,
        0 => NoiseBand::Zero,
        1..=30 => NoiseBand::OneTo30,
        31..=60 => NoiseBand::From31To60,
        61.. => NoiseBand::AtLeast61,
    }
}

#[cfg(test)]
mod tests {
    use super::{CONNECTABLE, DISTRICTS, LEGACY_PUBLIC_RESERVATION, TERRAIN, noise_band};
    use crate::citymap::{
        ffi::{BuildTile, DistrictKind, NoiseBand, ZoneKind},
        models::RustTile,
        new_city_map,
    };

    fn empty_tile() -> BuildTile {
        BuildTile {
            x: 0,
            y: 0,
            has_road: false,
            has_structure: false,
            has_connectable: false,
            has_nonconnectable_structure: false,
        }
    }

    #[test]
    fn district_uses_building_categories_across_its_footprint() {
        let mut city = new_city_map();
        city.tiles = vec![vec![RustTile::default(); 2]];
        assert!(city.set_zone(empty_tile(), ZoneKind::Farm));

        for (category, district) in DISTRICTS {
            for density in [1 << 17, 1 << 18] {
                let objects = [TERRAIN, category | density];
                assert_eq!(city.district_at(0, 0, &objects), district);
                assert_eq!(city.district_at(1, 0, &objects), district);
            }
        }
    }

    #[test]
    fn district_reservations_apply_only_to_vacant_tiles() {
        let mut city = new_city_map();
        city.tiles = vec![vec![RustTile::default()]];
        for (zone, district) in [
            (ZoneKind::LowResidential, DistrictKind::Residential),
            (ZoneKind::HighResidential, DistrictKind::Residential),
            (ZoneKind::LowCommercial, DistrictKind::Commercial),
            (ZoneKind::HighCommercial, DistrictKind::Commercial),
            (ZoneKind::Office, DistrictKind::Office),
            (ZoneKind::Industrial, DistrictKind::Industrial),
            (ZoneKind::Farm, DistrictKind::Farm),
        ] {
            assert!(city.set_zone(empty_tile(), zone));
            assert_eq!(city.district_at(0, 0, &[TERRAIN]), district);
            for category in [CONNECTABLE | (1 << 2), 1 << 6, TERRAIN | (1 << 9), 1 << 12] {
                assert_eq!(
                    city.district_at(0, 0, &[TERRAIN, category]),
                    DistrictKind::None
                );
            }
        }
        assert!(city.set_zone(empty_tile(), ZoneKind::None));
        assert_eq!(city.district_at(0, 0, &[TERRAIN]), DistrictKind::None);
        city.tiles[0][0].reservation = LEGACY_PUBLIC_RESERVATION;
        assert_eq!(city.district_at(0, 0, &[TERRAIN]), DistrictKind::Public);
    }

    #[test]
    fn noise_band_includes_each_endpoint() {
        for (rate, expected) in [
            (i32::MIN, NoiseBand::AtMostMinus50),
            (-50, NoiseBand::AtMostMinus50),
            (-49, NoiseBand::Minus49ToMinus1),
            (-1, NoiseBand::Minus49ToMinus1),
            (0, NoiseBand::Zero),
            (1, NoiseBand::OneTo30),
            (30, NoiseBand::OneTo30),
            (31, NoiseBand::From31To60),
            (60, NoiseBand::From31To60),
            (61, NoiseBand::AtLeast61),
            (i32::MAX, NoiseBand::AtLeast61),
        ] {
            assert_eq!(noise_band(rate), expected);
        }
    }
}
