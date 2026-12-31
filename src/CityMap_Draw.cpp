//
//  CityMap_Draw.cpp
//  Cities-Box
//
//  Created by YotioSoft on 2021/08/26.
//

#include "CityMap.hpp"

namespace {
	Vec2 mapViewportCenter() {
		return Scene::CenterF() - Vec2{0, UIConfig::MenuBarHeight / 2.0};
	}

	Vec2 unzoomedMapPoint(Vec2 position, double zoom) {
		const Vec2 center = mapViewportCenter();
		return center + (position - center) / zoom;
	}

	RateID::Type spriteTintRate(StatisticsView view) {
		switch (view) {
		case StatisticsView::LandPrice: return RateID::LandPrice;
		case StatisticsView::Crime: return RateID::CrimeRate;
		case StatisticsView::Education: return RateID::EducationRate;
		default: return RateID::None;
		}
	}

	constexpr int StatisticsOpacity = 160;
}

Color CityMap::zoneColor(rust::citymap::ZoneKind zone) {
	using rust::citymap::ZoneKind;
	switch (zone) {
	case ZoneKind::LowResidential: return Color(135, 225, 110);
	case ZoneKind::HighResidential: return Color(28, 143, 56);
	case ZoneKind::LowCommercial: return Color(114, 181, 255);
	case ZoneKind::HighCommercial: return Color(32, 86, 211);
	case ZoneKind::Office: return Color(160, 108, 235);
	case ZoneKind::Industrial: return Color(251, 197, 49);
	case ZoneKind::Farm: return Color(237, 124, 66);
	default: return Color(145, 152, 154);
	}
}

Color CityMap::districtColor(rust::citymap::DistrictKind district) {
	using rust::citymap::DistrictKind;
	switch (district) {
	case DistrictKind::Residential: return zoneColor(rust::citymap::ZoneKind::LowResidential);
	case DistrictKind::Commercial: return zoneColor(rust::citymap::ZoneKind::LowCommercial);
	case DistrictKind::Office: return zoneColor(rust::citymap::ZoneKind::Office);
	case DistrictKind::Industrial: return zoneColor(rust::citymap::ZoneKind::Industrial);
	case DistrictKind::Farm: return zoneColor(rust::citymap::ZoneKind::Farm);
	case DistrictKind::Public: return Color(238, 128, 174);
	default: return Color(0, 0, 0, 0);
	}
}

Color CityMap::happinessColor(int happiness) {
	const Color low(225, 67, 99);
	const Color medium(232, 184, 78);
	const Color high(62, 186, 218);
	if (happiness <= 10) {
		return low.lerp(medium, Clamp((happiness + 30.0) / 40.0, 0.0, 1.0));
	}
	return medium.lerp(high, Clamp((happiness - 10.0) / 30.0, 0.0, 1.0));
}

Color CityMap::noiseColor(rust::citymap::NoiseBand band) {
	using rust::citymap::NoiseBand;
	switch (band) {
	case NoiseBand::AtMostMinus50: return Color(48, 111, 223);
	case NoiseBand::Minus49ToMinus1: return Color(86, 205, 230);
	case NoiseBand::Zero: return Color(148, 156, 160);
	case NoiseBand::OneTo30: return Color(245, 213, 69);
	case NoiseBand::From31To60: return Color(243, 143, 54);
	case NoiseBand::AtLeast61: return Color(236, 66, 76);
	default: return Color(0, 0, 0, 0);
	}
}

void CityMap::draw(CameraStruct camera, CursorStruct& cursor, Optional<bool> nightPreview) {
	const TimeStruct cityTime = getSimulationSnapshot().time;
	const bool darkOnNight = nightPreview ? *nightPreview : citySettings().dark_on_night;
	const Color shade = darkOnNight
		? UnitaryTools::nightShading(UnitaryTools::timeToLayerType(cityTime)) : Color{0, 0};
	// Shade the backdrop and map colors before compositing foreground lighting.
	if (shade.a != 0) Rect{Scene::Size()}.draw(shade);
	const auto [first, end] = m_get_draw_area(camera);
	const Vec2 topLeft = unzoomedMapPoint(Vec2{0, 0}, camera.zoom);
	const Vec2 bottomRight = unzoomedMapPoint(Vec2{Scene::Size()}, camera.zoom);
	const Transformer2D zoom(Mat3x2::Scale(camera.zoom, Float2{mapViewportCenter()}));
	// 透明な隣接ピクセルとの補間によるタイル境界のにじみを防ぐ。
	const ScopedRenderStates2D sampler(SamplerState::ClampNearest);

	const auto tintRate = spriteTintRate(m_statistics_view);
	Array<uint64_t> objectCategories;

	// マップを描画
	for (int y = first.y; y < end.y; y++) {
		for (int x = first.x; x < end.x; x++) {
			PositionStruct drawPos = coordinateToPosition(CoordinateStruct{ x, y }, camera);

			// 削除されたオブジェクトをタイルから除去(Tileにて)
			// -> タイルのオブジェクトが0個になっていたら芝生に置き換え
			if (m_tiles[y][x].countObjects() == 0) {
				m_put_grass(CoordinateStruct{ x, y });
			}

			// 一マス分描画
			if (drawPos.x >= topLeft.x - CHIP_SIZE && drawPos.y >= topLeft.y - CHIP_SIZE / 2
				&& drawPos.x <= bottomRight.x && drawPos.y <= bottomRight.y + CHIP_SIZE * 2) {
				auto& tile = m_tiles[y][x];
				tile.draw(tintRate, drawPos, cityTime, darkOnNight);
				Color overlay(0, 0, 0, 0);
				switch (m_statistics_view) {
				case StatisticsView::None: {
					const auto zone = m_rust_core->zone_at(x, y);
					if (zone != rust::citymap::ZoneKind::None && !m_build_tile(x, y).has_structure) {
						overlay = zoneColor(zone);
					}
					break;
				}
				case StatisticsView::District:
					// Each object is referenced by every tile in its footprint.
					objectCategories.clear();
					for (const auto& entry : tile.objects()) {
						const auto* addon = entry.object_p->getAddonP();
						if (!addon) continue;
						uint64_t categories = 0;
						for (const auto category : addon->getCategories()) {
							categories |= uint64_t{1} << category;
						}
						objectCategories.push_back(categories);
					}
					overlay = districtColor(m_rust_core->district_at(x, y,
						{objectCategories.data(), objectCategories.size()}));
					break;
				case StatisticsView::Happiness:
					overlay = happinessColor(rust::citymap::tile_happiness(m_demand_tile(tile)));
					break;
				case StatisticsView::Noise:
					overlay = noiseColor(rust::citymap::noise_band(tile.getRate(RateID::NoiseRate)));
					break;
				default:
					break;
				}
				if (overlay.a != 0) {
					const double left = drawPos.x;
					const double top = drawPos.y;
					const double half = CHIP_SIZE / 2.0;
					const double quarter = CHIP_SIZE / 4.0;
					const Quad diamond{Vec2{left + half, top}, Vec2{left + CHIP_SIZE, top + quarter},
						Vec2{left + half, top + half}, Vec2{left, top + quarter}};
					const Color shadedOverlay = UnitaryTools::applyNightShading(overlay, shade);
					diamond.draw(Color{shadedOverlay, StatisticsOpacity});
					if (m_statistics_view == StatisticsView::None) diamond.drawFrame(1, shadedOverlay);
				}
			}

			// カーソルの描画
			if (x == cursor.coordinate.x && y == cursor.coordinate.y) {
				cursor.texture->draw(cursor.position_per_tiles.x, cursor.position_per_tiles.y, Alpha(128));
			}
		}
	}

	// 削除されたオブジェクトをオブジェクトリストから除去
	for (auto removing_object_id : remove_objects_list) {
		if (m_objects.count(removing_object_id) > 0) {
			delete(m_objects[removing_object_id]);
			m_objects.erase(removing_object_id);
		}
	}
	remove_objects_list.clear();
}

void CityMap::drawBuildingPreview(CameraStruct camera, CoordinateStruct anchor,
    const rust::citymap::BuildPlacement& placement) {
    const Transformer2D zoom(Mat3x2::Scale(camera.zoom, Float2{mapViewportCenter()}));
    const double half = CHIP_SIZE / 2.0;
    const double quarter = CHIP_SIZE / 4.0;
    const Color outline(122, 239, 255);
    const auto top = [&](int x, int y) {
        const auto pos = coordinateToPosition({x, y}, camera);
        return Vec2{pos.x + half, static_cast<double>(pos.y)};
    };
    for (int y = placement.y; y < placement.y + placement.height; ++y) {
        for (int x = placement.x; x < placement.x + placement.width; ++x) {
            const auto pos = top(x, y);
            Quad{pos, pos + Vec2{half, quarter}, pos + Vec2{0, half}, pos + Vec2{-half, quarter}}
                .draw(Color(54, 170, 221, 92)).drawFrame(1.5, outline);
        }
    }
    const Vec2 start = top(anchor.x, anchor.y) + Vec2{0, quarter};
    const auto arrow = [&](int dx, int dy) {
        if (dx == 0 && dy == 0) return;
        const Vec2 offset{(dx - dy) * half, (dx + dy) * quarter};
        const Line shaft(start, start + offset * 0.67);
        shaft.drawArrow(8, Vec2{16, 13}, Color(20, 30, 40));
        shaft.drawArrow(4, Vec2{11, 10}, Palette::White);
    };
    arrow(placement.facing_x, 0);
    arrow(0, placement.facing_y);
}

PositionStruct CityMap::coordinateToPosition(CoordinateStruct coordinate, CameraStruct camera) {
	// ズーム変換前の描画位置
	return PositionStruct{
		(coordinate.x - coordinate.y) * (CHIP_SIZE / 2) - camera.position.x,
		(coordinate.y + coordinate.x) * (CHIP_SIZE / 4) - camera.position.y
	};
}

Vec2 CityMap::tileScreenCenter(CoordinateStruct coordinate, CameraStruct camera) {
    const auto position = coordinateToPosition(coordinate, camera);
    const Vec2 tileCenter{position.x + CHIP_SIZE / 2.0, position.y + CHIP_SIZE / 4.0};
    const Vec2 viewportCenter = mapViewportCenter();
    return viewportCenter + (tileCenter - viewportCenter) * camera.zoom;
}

CoordinateStruct CityMap::positionToCoordinate(PositionStruct position, CameraStruct camera, bool clampToMap) {
	const Vec2 unzoomed = unzoomedMapPoint(Vec2{position.x, position.y}, camera.zoom);
	const double tempMX = unzoomed.x + camera.position.x - CHIP_SIZE / 2;
	const double tempMY = unzoomed.y + camera.position.y;

	CoordinateStruct ret;
	ret.x = static_cast<int>(std::floor((tempMY * 2 + tempMX) / CHIP_SIZE));
	ret.y = static_cast<int>(std::floor((tempMY * 2 - tempMX) / CHIP_SIZE));

	if (!clampToMap) return ret;

	if (ret.x < 0) {
		ret.x = 0;
	}
	if (ret.y < 0) {
		ret.y = 0;
	}

	if (ret.x >= m_map_size.x) {
		ret.x = m_map_size.x - 1;
	}
	if (ret.y >= m_map_size.y) {
		ret.y = m_map_size.y - 1;
	}

	return ret;
}

pair<CoordinateStruct, CoordinateStruct> CityMap::m_get_draw_area(CameraStruct camera) {
	// 描画できる範囲
	const double tileDiagonal = std::hypot(CHIP_SIZE / 2, CHIP_SIZE / 4);
	const int range = static_cast<int>(std::ceil(Vec2{Scene::Size()}.length() / (tileDiagonal * camera.zoom)));

	// 画面中央の座標
	const Point center = Scene::Center();
	const CoordinateStruct tile = positionToCoordinate(PositionStruct{center.x, center.y}, camera);
	return {
		{Max(0, tile.x - range), Max(0, tile.y - range)},
		{Min(m_map_size.x, tile.x + range + 1), Min(m_map_size.y, tile.y + range + 1)}
	};
}

void CityMap::setStatisticsView(StatisticsView view) {
	m_statistics_view = view;
}
