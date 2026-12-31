//
//  Menu.cpp
//  Cities-Box
//
//  Created by YotioSoft on 2019/12/07.
//

#include "Menu.hpp"
#include "Sound.hpp"

namespace {
	constexpr int ZoomIconSize = 18;
	constexpr double ZoomStep = 0.5;
	constexpr double MinZoom = 0.5;
	constexpr double MaxZoom = 3.0;

	void drawZoningIcon(const Vec2& center, double scale) {
		const auto plot = [&](const Vec2& offset) {
			const Vec2 position = center + offset * scale;
			const Vec2 horizontal{6.5 * scale, 0};
			const Vec2 vertical{0, 4.5 * scale};
			return Quad{position - vertical, position + horizontal,
				position + vertical, position - horizontal};
		};
		plot({0, -7}).drawFrame(1.35 * scale, Palette::White);
		plot({-8.5, 0}).draw(Palette::White);
		plot({8.5, 0}).draw(Palette::White);
		plot({0, 7}).draw(Palette::White);
	}
}

void Menu::set(PositionStruct newPosition, Size newSize, CityMap* newMap, Sound* newSound, Font* newFont8, Font* newFont12, Font* newFont16) {
	m_position = newPosition;
	m_size = newSize;
	
	m_font8 = newFont8;
	m_font12 = newFont12;
	m_font16 = newFont16;
	
	m_map = newMap;
	m_sound = newSound;
	
	m_selected_addon = nullptr;
	m_selected_zone.reset();
	
	m_button[U"cursor"].set(IconFont::Cursor, 30, 26, PositionStruct{8, 2});
	
	m_button[U"road"].set(IconFont::Road, 30, 26, PositionStruct{ 0, 6 });
	m_button[U"train"].set(IconFont::Railroad, 30, 28, PositionStruct{ 2, 2 });
	m_button[U"residential"].set(IconFont::Residential, 30, 30, PositionStruct{-3, 2});
	m_button[U"commercial"].set(IconFont::Commercial, 30, 26, PositionStruct{-3, 2});
	m_button[U"office"].set(IconFont::Office, 30, 30, PositionStruct{0, 1});
	m_button[U"industrial"].set(IconFont::Industrial, 30, 30, PositionStruct{0, 2});
	m_button[U"farm"].set(IconFont::Farm, 30, 26, PositionStruct{-3, 2});
	m_button[U"public"].set(IconFont::Public, 30, 30, PositionStruct{0, 2});
	
	m_button[U"park"].set(IconFont::Park, 30, 30, PositionStruct{2, 2});
	m_button[U"ship"].set(IconFont::WaterWay, 30, 26, PositionStruct{0, 2});
	m_button[U"air_port"].set(IconFont::AirPort, 30, 24, PositionStruct{-1, 4});
	m_button[U"tile"].set(IconFont::Field, 30, 30, PositionStruct{2, 2});
	
	m_button[U"information"].set(IconFont::Information, 30, 26, PositionStruct{2, 2});
	m_button[U"rate"].set(IconFont::Rate, 30, 30, PositionStruct{0, 2});
	m_button[U"delete"].set(IconFont::Delete, 30, 30, PositionStruct{0, 2});
	m_button[U"budget"].set(IconFont::Budget, 30, 26, PositionStruct{-1, 4});
	m_button[U"setting"].set(IconFont::Setting, 30, 28, PositionStruct{1, 1});
	m_button[U"bgm"].set(IconFont::Music, 30, 28, PositionStruct{1, 1});
	m_button[U"save"].set(IconFont::Save, 30, 30, PositionStruct{2, 2});
	m_button[U"zoom_in"].set(IconFont::Plus, ZoomIconSize, ZoomIconSize, PositionStruct{0, 0});
	m_button[U"zoom_out"].set(IconFont::Minus, ZoomIconSize, ZoomIconSize, PositionStruct{0, 0});
	
	m_menu_mode = MenuMode::None;
	
	m_selected_addon_name = U"";

	m_render = RenderTexture(Scene::Width(), m_size.y, Color(45, 52, 54));
    m_menu_buttons_pos = PositionStruct{ Scene::Width()/2 - m_size.x/2, 0 };
	
	m_show_rate_menu = false;
	m_show_budget_menu = false;
	m_show_bgm_menu = false;
	m_show_information_menu = false;
	m_button[U"information"].release();
	m_bgm_scroll = 0;
	
	// 効果テクスチャを用意
	const int effectIconSize = UIConfig::scaleIcon(16);
	m_effect_icons[RateID::CrimeRate] = Texture{Icon(IconFont::Crime), effectIconSize};
	m_effect_icons[RateID::EducationRate] = Texture{Icon(IconFont::Education), effectIconSize};
	m_effect_icons[RateID::LandPrice] = Texture{Icon(IconFont::LandPrice), effectIconSize};
	/*
	 m_effect_icons[U"durability"] = Texture(Icon(IconFont::Durability, 16));
	m_effect_icons[U"firing_rate"] = Texture(Icon(IconFont::Firing, 16));
	m_effect_icons[U"garbage_disposal"] = Texture(Icon(IconFont::Garbage, 16));
	m_effect_icons[U"land_price"] = Texture(Icon(IconFont::LandPrice, 16));
	m_effect_icons[U"mobile_communication"] = Texture(Icon(IconFont::MobileCommunication, 16));
	m_effect_icons[U"noise"] = Texture(Icon(IconFont::Noise, 16));
	m_effect_icons[U"post"] = Texture(Icon(IconFont::Post, 16));
	m_effect_icons[U"television"] = Texture(Icon(IconFont::Television, 16));
	m_effect_icons[U"tourist_attraction"] = Texture(Icon(IconFont::Tourist, 16));
	m_effect_icons[U"radio"] = Texture(Icon(IconFont::Radio, 16));
	*/

}

void Menu::releaseBeforeButton(MenuMode::Type beforeSelectedButton) {
	switch (beforeSelectedButton) {
		case MenuMode::Cursor:
			m_button[U"cursor"].release();
			return;
		case MenuMode::Road:
			m_button[U"road"].release();
			return;
		case MenuMode::Train:
			m_button[U"train"].release();
			return;
		case MenuMode::Residential:
			m_button[U"residential"].release();
			return;
		case MenuMode::Commercial:
			m_button[U"commercial"].release();
			return;
		case MenuMode::Office:
			m_button[U"office"].release();
			return;
		case MenuMode::Industrial:
			m_button[U"industrial"].release();
			return;
		case MenuMode::Farm:
			m_button[U"farm"].release();
			return;
		case MenuMode::Public:
			m_button[U"public"].release();
			return;
		case MenuMode::Park:
			m_button[U"park"].release();
			return;
		case MenuMode::Ship:
			m_button[U"ship"].release();
			return;
		case MenuMode::AirPort:
			m_button[U"air_port"].release();
			return;
		case MenuMode::Tile:
			m_button[U"tile"].release();
			return;
		case MenuMode::Delete:
			m_button[U"delete"].release();
			return;
		case MenuMode::Save:
			m_button[U"save"].release();
			return;
		case MenuMode::None:
		default:
			return;
	}
}

bool Menu::settingsRequested() {
	auto& button = m_button.at(U"setting");
	if (!button.pushRelative(m_position)) return false;
	button.release();
	return true;
}

void Menu::getSelectedAddon() {
	
}

void Menu::update(const SimulationSnapshot& simulation, double mapZoom) {
	m_render.clear(Color(45, 52, 54));
	ScopedRenderTarget2D rt(m_render);
	
	const int step = UIConfig::ToolbarIconStep;
	const int cursorX = 10;
	const int roadX = cursorX + step + 10;
	const int parkX = roadX + step * 9 + 10;
	const int actionX = parkX + step * 4 + 10;
	constexpr int zoomWidth = 88;
	constexpr int meterColumnWidth = 8;
	constexpr int meterWidth = meterColumnWidth * 5;
	constexpr int meterGap = 8;
	const int zoomLeft = m_menu_buttons_pos.x + m_size.x - zoomWidth;
	const int demandX = zoomLeft - meterGap - meterWidth;
	const double toolbarScale = Min(1.0, Max(1, demandX - m_menu_buttons_pos.x - meterGap) / static_cast<double>(actionX + step * 7));
	const int toolbarY = (m_size.y - static_cast<int>(UIConfig::scaleIcon(30) * toolbarScale)) / 2;
	const auto putButton = [&](const String& name, int x) {
		const int scaledX = static_cast<int>(std::round(x * toolbarScale));
		m_button[name].putRelative(PositionStruct{m_menu_buttons_pos.x + scaledX, toolbarY}, m_position, toolbarScale);
	};

	putButton(U"cursor", cursorX);

	putButton(U"road", roadX);
	putButton(U"train", roadX + step);
	putButton(U"residential", roadX + step * 2);
	putButton(U"commercial", roadX + step * 3);
	putButton(U"office", roadX + step * 4);
	putButton(U"industrial", roadX + step * 5);
	putButton(U"farm", roadX + step * 6);
	putButton(U"public", roadX + step * 7);
	const Rect zoneButton{m_menu_buttons_pos.x + static_cast<int>(std::round((roadX + step * 8) * toolbarScale)),
		toolbarY, Max(1, static_cast<int>(step * toolbarScale)), m_size.y - toolbarY * 2};
	m_zone_button_rect = zoneButton.movedBy(m_position.x, m_position.y);
	if (m_menu_mode == MenuMode::Zoning) {
		zoneButton.rounded(4).draw(Color(9, 132, 227));
	}
	else if (m_zone_button_rect.mouseOver()) {
		zoneButton.rounded(4).draw(Color(9, 132, 227, 128));
	}
	drawZoningIcon(Vec2{zoneButton.center()}, UIConfig::scaleIcon(30) * toolbarScale / 32.0);

	putButton(U"park", parkX);
	putButton(U"ship", parkX + step);
	putButton(U"air_port", parkX + step * 2);
	putButton(U"tile", parkX + step * 3);

	putButton(U"information", actionX);
	putButton(U"rate", actionX + step);
	putButton(U"delete", actionX + step * 2);
	putButton(U"budget", actionX + step * 3);
	putButton(U"setting", actionX + step * 4);
	putButton(U"bgm", actionX + step * 5);
	putButton(U"save", actionX + step * 6);

	const int zoomCenterX = zoomLeft + zoomWidth / 2;
	const Rect zoomOutArea{zoomCenterX - 38, m_size.y - 37, 36, 32};
	const Rect zoomInArea{zoomCenterX + 2, m_size.y - 37, 36, 32};
	zoomOutArea.draw(Color(59, 68, 71));
	zoomInArea.draw(Color(59, 68, 71));
	m_button[U"zoom_out"].putRelativeCentered(zoomOutArea, m_position);
	m_button[U"zoom_in"].putRelativeCentered(zoomInArea, m_position);
	(*m_font12)(U"{:.1f}×"_fmt(mapZoom)).drawAt(zoomCenterX, 12);

	// RCOIFメータを表示
	const auto drawDemand = [&](const String& label, int column, double demand, const Color& color) {
		const int x = demandX + column * meterColumnWidth;
		Rect(x, m_size.y - 12, meterColumnWidth, -Max(demand * 0.3, 1.0)).draw(color);
		(*m_font8)(label).drawAt(x + meterColumnWidth / 2, m_size.y - 6);
	};
	drawDemand(U"R", 0, simulation.demand.residential, Color(39, 174, 96));
	drawDemand(U"C", 1, simulation.demand.commercial, Color(9, 132, 227));
	drawDemand(U"O", 2, simulation.demand.office, Color(0, 206, 201));
	drawDemand(U"I", 3, simulation.demand.industrial, Color(253, 203, 110));
	drawDemand(U"F", 4, simulation.demand.farm, Color(211, 84, 0));
}

CBAddon* Menu::draw(bool& needUpdate, SimulationSnapshot& simulation, double& mapZoom) {
	m_render.draw(m_position.x, m_position.y);

	const bool zoomIn = m_button[U"zoom_in"].pushRelative(m_position);
	const bool zoomOut = m_button[U"zoom_out"].pushRelative(m_position);
	if (zoomIn || zoomOut) {
		m_button[U"zoom_in"].release();
		m_button[U"zoom_out"].release();
		const double newZoom = Clamp(mapZoom + (zoomIn ? ZoomStep : -ZoomStep), MinZoom, MaxZoom);
		if (newZoom != mapZoom) {
			mapZoom = newZoom;
			needUpdate = true;
		}
	}
	
	// ボタンが押されたときの動作
	if (m_button[U"cursor"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::Cursor) {
			releaseBeforeButton(m_menu_mode);
            if (m_menu_mode == MenuMode::Road || m_menu_mode == MenuMode::Train) {
                m_map->breakUnconnectedRoads();         // メニューを閉じた時点で建設が完了していない道路（＝孤立した道路）は除去
            }
		}
		
		m_menu_mode = MenuMode::Cursor;
		m_selected_addon = nullptr;
		m_show_addons.clear();
		m_button[U"cursor"].release();
		needUpdate = true;
	}
	if (m_button[U"road"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::Road) {
			releaseBeforeButton(m_menu_mode);
			m_menu_mode = MenuMode::Road;
			m_selected_addon = nullptr;
			m_current_category = CategoryID::Road;
			m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category});
			
			m_category_buttons.clear();
			m_category_buttons << pair<CategoryID::Type, Button>(CategoryID::Promenade, Button(IconFont::WALK, 16, 16, PositionStruct{2, 0}));
			m_category_buttons << pair<CategoryID::Type, Button>(CategoryID::Car, Button(IconFont::CAR, 16, 16, PositionStruct{0, 0}));
		}
		else {
			m_show_addons.clear();
			m_menu_mode = MenuMode::Cursor;
            m_map->breakUnconnectedRoads();         // メニューを閉じた時点で建設が完了していない道路（＝孤立した道路）は除去
		}
		needUpdate = true;
	}
	if (m_button[U"train"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::Train) {
			releaseBeforeButton(m_menu_mode);
			m_menu_mode = MenuMode::Train;
			m_selected_addon = nullptr;
			m_current_category = CategoryID::Train;
			m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category});
			
			m_category_buttons.clear();
		}
		else {
			m_show_addons.clear();
			m_menu_mode = MenuMode::Cursor;
            m_map->breakUnconnectedRoads();         // メニューを閉じた時点で建設が完了していない線路（＝孤立した線路）は除去
		}
		needUpdate = true;
	}
	if (m_zone_button_rect.leftClicked()) {
		releaseBeforeButton(m_menu_mode);
		m_menu_mode = m_menu_mode == MenuMode::Zoning ? MenuMode::Cursor : MenuMode::Zoning;
		m_selected_addon = nullptr;
		m_selected_addon_name.clear();
		m_selected_zone.reset();
		m_show_addons.clear();
		m_show_bgm_menu = m_show_budget_menu = m_show_rate_menu = m_show_information_menu = false;
		m_button[U"information"].release();
		m_button[U"bgm"].release();
		m_button[U"budget"].release();
		m_button[U"rate"].release();
		needUpdate = true;
	}
	if (m_button[U"residential"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::Residential){
			releaseBeforeButton(m_menu_mode);
			m_menu_mode = MenuMode::Residential;
			m_selected_addon = nullptr;
			m_current_category = CategoryID::Residential;
			m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category});
			
			m_category_buttons.clear();
			m_category_buttons << pair<CategoryID::Type, Button>(CategoryID::LowDensity, Button(IconFont::Residential, 16, 16, PositionStruct{0, 0}));
			m_category_buttons << pair<CategoryID::Type, Button>(CategoryID::HighDensity, Button(IconFont::Office, 16, 16, PositionStruct{2, 0}));
		}
		else {
			m_show_addons.clear();
			m_menu_mode = MenuMode::Cursor;
		}
		needUpdate = true;
	}
	if (m_button[U"commercial"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::Commercial) {
			releaseBeforeButton(m_menu_mode);
			m_menu_mode = MenuMode::Commercial;
			m_selected_addon = nullptr;
			m_current_category = CategoryID::Commecial;
			m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category});
			
			m_category_buttons.clear();
			m_category_buttons << pair<CategoryID::Type, Button>(CategoryID::LowDensity, Button(IconFont::Commercial, 16, 14, PositionStruct{0, 0}));
			m_category_buttons << pair<CategoryID::Type, Button>(CategoryID::HighDensity, Button(IconFont::Office, 16, 16, PositionStruct{2, 0}));
		}
		else {
			m_show_addons.clear();
			m_menu_mode = MenuMode::Cursor;
		}
		needUpdate = true;
	}
	if (m_button[U"office"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::Office) {
			releaseBeforeButton(m_menu_mode);
			m_menu_mode = MenuMode::Office;
			m_selected_addon = nullptr;
			m_current_category = CategoryID::Office;
			m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category});
			
			m_category_buttons.clear();
		}
		else {
			m_show_addons.clear();
			m_menu_mode = MenuMode::Cursor;
		}
		needUpdate = true;
	}
	if (m_button[U"industrial"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::Industrial) {
			releaseBeforeButton(m_menu_mode);
			m_menu_mode = MenuMode::Industrial;
			m_selected_addon = nullptr;
			m_current_category = CategoryID::Industrial;
			m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category});
			
			m_category_buttons.clear();
		}
		else {
			m_show_addons.clear();
			m_menu_mode = MenuMode::Cursor;
		}
		needUpdate = true;
	}
	if (m_button[U"farm"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::Farm) {
			releaseBeforeButton(m_menu_mode);
			m_menu_mode = MenuMode::Farm;
			m_selected_addon = nullptr;
			m_current_category = CategoryID::Farm;
			m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category});
			
			m_category_buttons.clear();
		}
		else {
			m_show_addons.clear();
			m_menu_mode = MenuMode::Cursor;
		}
		needUpdate = true;
	}
	if (m_button[U"public"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::Public) {
			releaseBeforeButton(m_menu_mode);
			m_menu_mode = MenuMode::Public;
			m_selected_addon = nullptr;
			m_current_category = CategoryID::Public;
			m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category});
			
			m_category_buttons.clear();
		}
		else {
			m_show_addons.clear();
			m_menu_mode = MenuMode::Cursor;
		}
		needUpdate = true;
	}
	if (m_button[U"park"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::Park) {
			releaseBeforeButton(m_menu_mode);
			m_menu_mode = MenuMode::Park;
			m_selected_addon = nullptr;
			m_current_category =CategoryID::Park;
			m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category});
			
			m_category_buttons.clear();
		}
		else {
			m_show_addons.clear();
			m_menu_mode = MenuMode::Cursor;
		}
		needUpdate = true;
	}
	if (m_button[U"ship"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::Ship) {
			releaseBeforeButton(m_menu_mode);
			m_menu_mode = MenuMode::Ship;
			m_selected_addon = nullptr;
			m_current_category = CategoryID::Ship;
			m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category});
			
			m_category_buttons.clear();
		}
		else {
			m_show_addons.clear();
			m_menu_mode = MenuMode::Cursor;
		}
		needUpdate = true;
	}
	if (m_button[U"air_port"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::AirPort) {
			releaseBeforeButton(m_menu_mode);
			m_menu_mode = MenuMode::AirPort;
			m_selected_addon = nullptr;
			m_current_category = CategoryID::Airport;
			m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category});
			
			m_category_buttons.clear();
		}
		else {
			m_show_addons.clear();
			m_menu_mode = MenuMode::Cursor;
		}
		needUpdate = true;
	}
	if (m_button[U"tile"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::Tile) {
			releaseBeforeButton(m_menu_mode);
			m_menu_mode = MenuMode::Tile;
			m_selected_addon = nullptr;
			m_current_category = CategoryID::Tile;
			m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category});
			
			m_category_buttons.clear();
		}
		else {
			m_show_addons.clear();
			m_menu_mode = MenuMode::Cursor;
		}
		needUpdate = true;
	}
	
	if (m_button[U"delete"].pushRelative(m_position)) {
		if (m_menu_mode != MenuMode::Delete) {
			releaseBeforeButton(m_menu_mode);
			m_menu_mode = MenuMode::Delete;
			m_selected_addon = m_map->getAllAddons()[U"tile_greenfield"];
			m_selected_addon_name = m_selected_addon->getName(NameMode::English);
			m_current_category = CategoryID::Disabled;
			m_show_addons.clear();
		}
		else {
			m_show_addons.clear();
			m_menu_mode = MenuMode::Cursor;
		}
		needUpdate = true;
	}
	
	if (m_button[U"information"].pushRelative(m_position)) {
		m_show_information_menu = !m_show_information_menu;
		if (m_show_information_menu) {
			m_history_revision.reset();
			m_show_rate_menu = m_show_budget_menu = m_show_bgm_menu = false;
			m_button[U"rate"].release();
			m_button[U"budget"].release();
			m_button[U"bgm"].release();
		}
		needUpdate = true;
	}

	if (m_button[U"rate"].pushRelative(m_position)) {
		m_show_rate_menu = !m_show_rate_menu;
		if (m_show_rate_menu) {
			m_show_information_menu = false;
			m_button[U"information"].release();
			m_show_budget_menu = false;
			m_show_bgm_menu = false;
			m_button[U"budget"].release();
			m_button[U"bgm"].release();
		}
		needUpdate = true;
	}

	if (m_button[U"budget"].pushRelative(m_position)) {
		m_show_budget_menu = !m_show_budget_menu;
		if (m_show_budget_menu) {
			m_show_information_menu = false;
			m_button[U"information"].release();
			m_show_rate_menu = false;
			m_show_bgm_menu = false;
			m_button[U"rate"].release();
			m_button[U"bgm"].release();
		}
		needUpdate = true;
	}

	if (m_button[U"bgm"].pushRelative(m_position)) {
		m_show_bgm_menu = !m_show_bgm_menu;
		m_bgm_scroll = 0;
		if (m_show_bgm_menu) {
			m_show_information_menu = false;
			m_button[U"information"].release();
			m_show_rate_menu = false;
			m_show_budget_menu = false;
			m_button[U"rate"].release();
			m_button[U"budget"].release();
		}
		needUpdate = true;
	}
	
	if (m_button[U"save"].pushRelative(m_position)) {
		bool saveSucceeded = true;
#if SIV3D_PLATFORM(WEB)
		String savePath;
		if (specific::selectSaveDataDestination(savePath, m_map->getMapFilePath())) {
			saveSucceeded = m_map->saveAs(savePath);
		}
#else
		if (m_map->getMapFilePath().isEmpty()) {
			const Array<FileFilter> filters = { { U"セーブデータ", { U"cbj" } } };
			if (const auto selected = Dialog::SaveFile(filters, specific::SaveDataFilePath)) {
				saveSucceeded = m_map->saveAs(*selected);
			}
		} else {
			saveSucceeded = m_map->save();
		}
#endif
		if (!saveSucceeded) {
			UnitaryTools::showErrorMessage(U"マップの保存に失敗しました。", m_map->getLastSaveError());
		}
		m_button[U"save"].release();
	}
	
	if (m_show_rate_menu) {
		if (rateMenu()) {
			needUpdate = true;
		}
	}

	if (m_show_budget_menu) {
		if (budgetMenu(simulation)) {
			needUpdate = true;
		}
	}

	if (m_menu_mode != MenuMode::Zoning && m_zone_button_rect.mouseOver()) {
		const auto label = (*m_font12)(U"地区指定");
		const Vec2 center{m_zone_button_rect.center().x, m_position.y - 14.0};
		label.regionAt(center).stretched(6, 3).rounded(4).draw(Color(26, 35, 44));
		label.drawAt(center, Palette::White);
	}

	return m_selected_addon;
}

Optional<rust::citymap::ZoneKind> Menu::selectedZone() const {
	return m_menu_mode == MenuMode::Zoning ? m_selected_zone : Optional<rust::citymap::ZoneKind>{};
}

Rect Menu::zoningPanel() const {
	return Rect(m_position.x, m_position.y - 74, m_size.x, 74);
}

bool Menu::isPointerOverPopup() const {
	return (m_show_information_menu && informationPanel().mouseOver())
		|| (m_show_rate_menu && ratePanel().mouseOver())
		|| ((m_show_budget_menu || m_show_bgm_menu) && m_popup_rect.mouseOver())
		|| (m_menu_mode == MenuMode::Zoning && zoningPanel().mouseOver());
}

int Menu::mapAreaBottom() const {
	if (m_menu_mode == MenuMode::Zoning) return zoningPanel().y;
	return m_position.y - (m_show_addons.isEmpty() ? 0
		: UIConfig::AddonMenuIconRowHeight + UIConfig::AddonMenuDetailsHeight);
}

#if SIV3D_PLATFORM(WEB)
Rect Menu::activePopupRect() const {
	if (m_show_information_menu) return informationPanel();
	if (m_show_rate_menu) return ratePanel();
	return (m_show_budget_menu || m_show_bgm_menu) ? m_popup_rect : Rect{};
}
#endif


Rect Menu::informationPanel() const {
	const int width = Min(500, Scene::Width());
	const int height = Min(384, m_position.y);
	const int buttonX = m_position.x + static_cast<int>(m_button.at(U"information").getHitbox().center().x);
	return Rect(Clamp(buttonX - width / 2, 0, Scene::Width() - width),
		m_position.y - height, width, height);
}

void Menu::drawCityInformation(bool interactive) {
	if (!m_show_information_menu) return;

	const uint64_t revision = m_map->monthlyHistoryRevision();
	const bool historyChanged = !m_history_revision || *m_history_revision != revision;
	const double now = Scene::Time();
	if (historyChanged) {
		m_monthly_history = m_map->monthlyHistory();
		m_history_revision = revision;
	}
	if (historyChanged || now >= m_information_refresh_time) {
		m_city_information = m_map->cityInformation();
		m_information_refresh_time = now + 0.25;
	}

	struct Series {
		StringView label;
		StringView unit;
		int64_t (*value)(const rust::citymap::CityStatistics&);
	};
	const Series series[] = {
		{U"総人口", U"人", [](const auto& s) -> int64_t { return s.population; }},
		{U"男性人口", U"人", [](const auto& s) -> int64_t { return s.male_population; }},
		{U"女性人口", U"人", [](const auto& s) -> int64_t { return s.female_population; }},
		{U"資金", U"§", [](const auto& s) -> int64_t { return s.money; }},
		{U"市長支持率", U"%", [](const auto& s) -> int64_t { return s.approval; }},
		{U"商業労働者", U"人", [](const auto& s) -> int64_t { return s.commercial_workers; }},
		{U"オフィス労働者", U"人", [](const auto& s) -> int64_t { return s.office_workers; }},
		{U"工業労働者", U"人", [](const auto& s) -> int64_t { return s.industrial_workers; }},
		{U"農業労働者", U"人", [](const auto& s) -> int64_t { return s.farm_workers; }},
	};
	const Font& font = *m_font12;
	const int nameRowHeight = Max(18, font.height() + 1);
	const Rect fullPanel = informationPanel();
	const Rect panel = interactive ? fullPanel : Rect{fullPanel.x, 44, fullPanel.w, 34 + nameRowHeight};
	const Color muted(175, 196, 207);
	const Color accent(109, 229, 222);
	const int left = panel.x + 12;
	const int top = panel.y;
	const int columnWidth = (panel.w - 24) / 2;
	panel.draw(Color(26, 35, 44));
	panel.drawFrame(1, Color(75, 95, 105));
	(*m_font16)(U"都市の情報").draw(left, top + 7);
	const auto drawName = [&](StringView label, const rust::String& name, int x) {
		const String text = Unicode::FromUTF8(std::string(name.data(), name.size()));
		font(String(label) + U"  " + text).draw(RectF(x, top + 30, columnWidth - 6, nameRowHeight));
	};
	drawName(U"都市名", m_city_information.city_name, left);
	drawName(U"市長名", m_city_information.mayor_name, left + columnWidth);
	if (!interactive) return;

	const auto drawStat = [&](StringView label, int64_t value, StringView unit, int column, int row) {
		const int x = left + column * columnWidth;
		const int y = top + 34 + nameRowHeight + row * 17;
		font(label).draw(x, y, muted);
		const auto number = font(Format(value) + String(unit));
		number.draw(x + columnWidth - 8 - number.region().w, y);
	};
	for (int i = 0; i < 9; ++i) {
		const auto& item = series[i];
		drawStat(item.label, item.value(m_city_information.statistics), item.unit, i / 5, i % 5);
	}
	drawStat(U"公共施設労働者", m_city_information.public_workers, U"人", 1, 4);

	(*m_font16)(U"月次グラフ").draw(left, top + 143);
	const int choiceWidth = (panel.w - 24) / 3;
	for (int i = 0; i < 9; ++i) {
		const Rect choice(left + (i % 3) * choiceWidth, top + 166 + (i / 3) * 22, choiceWidth - 3, 20);
		if (!Button::isInputSuppressed() && choice.leftClicked()) m_information_series = i;
		choice.draw(m_information_series == i ? Color(9, 105, 160)
			: choice.mouseOver() ? Color(63, 81, 92) : Color(45, 59, 68));
		font(series[i].label).drawAt(choice.center());
	}
	const auto& selected = series[m_information_series];
	const Rect chart(panel.x + 98, top + 252, panel.w - 122, Max(1, panel.h - 280));
	font(selected.unit).draw(left, top + 231, muted);
	if (m_monthly_history.empty()) {
		font(U"月次記録はまだありません").drawAt(panel.center().x, chart.center().y, muted);
		return;
	}

	const auto value = [&](const auto& record) { return selected.value(record.statistics); };
	const auto monthIndex = [](const auto& record) { return int64_t{record.year} * 12 + record.month; };
	auto low = value(m_monthly_history[0]);
	auto high = low;
	for (const auto& record : m_monthly_history) {
		low = Min(low, value(record));
		high = Max(high, value(record));
	}
	const auto& first = m_monthly_history[0];
	const auto& last = m_monthly_history[m_monthly_history.size() - 1];
	const auto monthSpan = monthIndex(last) - monthIndex(first);
	const auto point = [&](const auto& record) {
		const double x = monthSpan == 0 ? 0.5
			: static_cast<double>(monthIndex(record) - monthIndex(first)) / monthSpan;
		const double y = high == low ? 0.5
			: (static_cast<double>(high) - value(record)) / (static_cast<double>(high) - low);
		return Vec2(chart.x + chart.w * x, chart.y + chart.h * y);
	};

	chart.draw(Color(20, 27, 34)).drawFrame(1, Color(75, 95, 105));
	const auto drawTick = [&](int64_t value, double y) {
		const auto label = font(Format(value));
		label.draw(chart.x - 6 - label.region().w, y - 7, muted);
	};
	if (low == high) {
		drawTick(low, chart.center().y);
	} else {
		drawTick(high, chart.y);
		drawTick(low, chart.y + chart.h);
		if (low < 0 && high > 0) {
			const double zeroY = chart.y + chart.h * (static_cast<double>(high) / (static_cast<double>(high) - low));
			Line(chart.x, zeroY, chart.x + chart.w, zeroY).draw(Color(75, 95, 105));
		}
	}
	const auto date = [](const auto& record) { return U"{}年{}月"_fmt(record.year, record.month); };
	const double dateY = chart.y + chart.h + 5;
	if (monthSpan == 0) {
		font(date(first)).drawAt(chart.center().x, dateY + 7, muted);
	} else {
		font(date(first)).draw(chart.x, dateY, muted);
		const auto label = font(date(last));
		label.draw(chart.x + chart.w - label.region().w, dateY, muted);
	}
	Vec2 previous = point(first);
	Circle(previous, 3).draw(accent);
	for (size_t i = 1; i < m_monthly_history.size(); ++i) {
		const Vec2 next = point(m_monthly_history[i]);
		Line(previous, next).draw(2, accent);
		previous = next;
	}
	Circle(previous, 3).draw(accent);
}

bool Menu::bgmMenu() {
	if (!m_show_bgm_menu || !m_sound) {
		return false;
	}

	const int panelWidth = 300;
	const int headerHeight = 42;
	const int toggleHeight = 38;
	const int rowHeight = 32;
	const int maxVisibleRows = 6;
	const int trackCount = static_cast<int>(m_sound->getBGMCount());
	const int visibleRows = Min(Max(trackCount, 1), maxVisibleRows);
	const int panelHeight = headerHeight + toggleHeight + visibleRows * rowHeight + 12;
	const int bgmCenterX = m_position.x + static_cast<int>(m_button[U"bgm"].getHitbox().center().x);
	const int left = Clamp(bgmCenterX - panelWidth / 2, 0, Scene::Width() - panelWidth);
	const int top = m_position.y - panelHeight;
	m_popup_rect = Rect(left, top, panelWidth, panelHeight);
	m_popup_rect.draw(Color(45, 52, 54, 245));
	m_popup_rect.drawFrame(1, Color(95, 102, 104));

	(*m_font16)(U"BGM設定").draw(left + 14, top + 9);

	const Rect toggleRow(left + 10, top + headerHeight, panelWidth - 20, toggleHeight - 4);
	if (toggleRow.mouseOver()) {
		toggleRow.draw(Color(65, 72, 74));
	}
	(*m_font12)(U"BGM").draw(left + 16, toggleRow.y + 8);
	const Rect toggle(left + panelWidth - 76, toggleRow.y + 5, 54, 24);
	toggle.draw(m_sound->isBGMEnabled() ? Color(9, 132, 227) : Color(90, 95, 96));
	(*m_font12)(m_sound->isBGMEnabled() ? U"ON" : U"OFF").drawAt(toggle.center());

	bool changed = false;
	if (toggleRow.leftClicked()) {
		m_sound->setBGMEnabled(!m_sound->isBGMEnabled());
		changed = true;
	}

	const int listTop = top + headerHeight + toggleHeight;
	const Rect listRect(left + 10, listTop, panelWidth - 20, visibleRows * rowHeight);
	const int maxScroll = Max(trackCount - visibleRows, 0);
	if (listRect.mouseOver() && maxScroll > 0) {
		const double wheel = Mouse::Wheel();
		if (wheel > 0) {
			m_bgm_scroll = Max(m_bgm_scroll - 1, 0);
		} else if (wheel < 0) {
			m_bgm_scroll = Min(m_bgm_scroll + 1, maxScroll);
		}
	}
	m_bgm_scroll = Clamp(m_bgm_scroll, 0, maxScroll);

	if (trackCount == 0) {
		(*m_font12)(U"再生できる曲がありません").draw(left + 16, listTop + 8, Color(190));
	} else {
		for (int row = 0; row < visibleRows; ++row) {
			const int index = m_bgm_scroll + row;
			if (index >= trackCount) {
				break;
			}
			const Rect trackRow(left + 10, listTop + row * rowHeight, panelWidth - 30, rowHeight);
			const bool selected = (index == m_sound->getPlayingBGMIndex());
			if (selected) {
				trackRow.draw(Color(9, 132, 227, 150));
			} else if (trackRow.mouseOver()) {
				trackRow.draw(Color(75, 82, 84));
			}
			(*m_font12)(selected ? U"▶ " : U"  ").draw(trackRow.x + 6, trackRow.y + 7);
			(*m_font12)(m_sound->getBGMTitle(static_cast<size_t>(index))).draw(trackRow.x + 28, trackRow.y + 7);
			if (trackRow.leftClicked()) {
				m_sound->playBGM(static_cast<size_t>(index));
				changed = true;
			}
		}
	}

	if (maxScroll > 0) {
		const Rect scrollTrack(left + panelWidth - 14, listTop, 4, visibleRows * rowHeight);
		scrollTrack.draw(Color(75, 82, 84));
		const int thumbHeight = Max(20, scrollTrack.h * visibleRows / trackCount);
		const int thumbTravel = scrollTrack.h - thumbHeight;
		const int thumbY = scrollTrack.y + (thumbTravel * m_bgm_scroll / maxScroll);
		Rect(scrollTrack.x, thumbY, scrollTrack.w, thumbHeight).draw(Color(160, 166, 168));
	}

	return changed;
}

bool Menu::budgetMenu(SimulationSnapshot& simulation) {
	BudgetSettings budget{
		simulation.budget_police,
		simulation.budget_fire,
		simulation.budget_post,
		simulation.budget_education
	};
	TaxSettings tax{
		simulation.tax_residential,
		simulation.tax_commercial,
		simulation.tax_office,
		simulation.tax_industrial,
		simulation.tax_farm
	};

	const int panelWidth = 360;
	const int rowHeight = 25;
	const int panelHeight = 10 * rowHeight + 42;
	const int budgetCenterX = m_position.x + static_cast<int>(m_button[U"budget"].getHitbox().center().x);
	const int left = Clamp(budgetCenterX - panelWidth / 2, 0, Scene::Width() - panelWidth);
	const int top = m_position.y - panelHeight;
	m_popup_rect = Rect(left, top, panelWidth, panelHeight);
	m_popup_rect.draw(Color(45, 52, 54, 235));
	(*m_font16)(U"予算・税金").draw(left + 12, top + 8);
	(*m_font12)(U"各月の予算と税金。税率10%超で需要・稼働率が低下").draw(left + 12, top + 27, Color(200));

	bool changed = false;
	auto drawRow = [&](const String& label, const String& value, int row, auto decrease, auto increase) {
		const int y = top + 46 + row * rowHeight;
		(*m_font12)(label).draw(left + 12, y + 3);
		const Rect minus(left + 205, y, 28, 21);
		const Rect plus(left + 316, y, 28, 21);
		minus.draw(Color(75, 82, 84));
		plus.draw(Color(75, 82, 84));
		(*m_font16)(U"-").drawAt(minus.center());
		(*m_font16)(U"+").drawAt(plus.center());
		(*m_font12)(value).drawAt(left + 274, y + 10);
		if (minus.leftClicked()) {
			decrease();
			changed = true;
		}
		if (plus.leftClicked()) {
			increase();
			changed = true;
		}
	};
	auto decreaseBudget = [](int32& value) { value = (value < 10) ? 0 : value - 10; };
	auto increaseBudget = [](int32& value) { value = Min(value + 10, 200); };
	auto decreaseTax = [](double& value) { value = Max(value - 1.0, 0.0); };
	auto increaseTax = [](double& value) { value = Min(value + 1.0, 100.0); };

	drawRow(U"Police", Format(budget.police) + U"%", 0, [&]{ decreaseBudget(budget.police); }, [&]{ increaseBudget(budget.police); });
	drawRow(U"Fire", Format(budget.fire) + U"%", 1, [&]{ decreaseBudget(budget.fire); }, [&]{ increaseBudget(budget.fire); });
	drawRow(U"Post", Format(budget.post) + U"%", 2, [&]{ decreaseBudget(budget.post); }, [&]{ increaseBudget(budget.post); });
	drawRow(U"Education", Format(budget.education) + U"%", 3, [&]{ decreaseBudget(budget.education); }, [&]{ increaseBudget(budget.education); });
	drawRow(U"Residential", U"{:.1f}%"_fmt(tax.residential), 4, [&]{ decreaseTax(tax.residential); }, [&]{ increaseTax(tax.residential); });
	drawRow(U"Commercial", U"{:.1f}%"_fmt(tax.commercial), 5, [&]{ decreaseTax(tax.commercial); }, [&]{ increaseTax(tax.commercial); });
	drawRow(U"Office", U"{:.1f}%"_fmt(tax.office), 6, [&]{ decreaseTax(tax.office); }, [&]{ increaseTax(tax.office); });
	drawRow(U"Industrial", U"{:.1f}%"_fmt(tax.industrial), 7, [&]{ decreaseTax(tax.industrial); }, [&]{ increaseTax(tax.industrial); });
	drawRow(U"Farm", U"{:.1f}%"_fmt(tax.farm), 8, [&]{ decreaseTax(tax.farm); }, [&]{ increaseTax(tax.farm); });

	if (changed) {
		simulation = m_map->setFinanceSettings(budget, tax);
	}
	return changed;
}

void Menu::zoningMenu() {
	using rust::citymap::ZoneKind;
	const std::pair<ZoneKind, StringView> choices[] = {
		{ZoneKind::LowResidential, U"低密度住居"}, {ZoneKind::HighResidential, U"高密度住居"},
		{ZoneKind::LowCommercial, U"低密度商業"}, {ZoneKind::HighCommercial, U"高密度商業"},
		{ZoneKind::Office, U"オフィス"}, {ZoneKind::Industrial, U"工業"},
		{ZoneKind::Farm, U"農業"}, {ZoneKind::None, U"地区解除"},
	};
	const Rect panel = zoningPanel();
	panel.draw(Color(45, 52, 54));
	const int width = (panel.w - 16) / 4;
	for (int i = 0; i < 8; ++i) {
		const auto [zone, label] = choices[i];
		const Rect choice{panel.x + 8 + (i % 4) * width, panel.y + 5 + (i / 4) * 33, width - 4, 30};
		if (choice.leftClicked() && !(m_show_information_menu && informationPanel().mouseOver())) m_selected_zone = zone;
		choice.draw(m_selected_zone == zone ? Color(9, 105, 180) : Color(59, 68, 71));
		Rect(choice.x + 6, choice.y + 8, 14, 14).draw(CityMap::zoneColor(zone));
		(*m_font12)(label).draw(choice.x + 25, choice.y + 4);
	}
}

void Menu::addonMenu() {
	if (m_menu_mode == MenuMode::Zoning) {
		zoningMenu();
		return;
	}
	if (m_show_addons.size() == 0) {
		return;
	}
	
	const int iconRowTop = m_position.y - UIConfig::AddonMenuIconRowHeight;
	const int detailsTop = iconRowTop - UIConfig::AddonMenuDetailsHeight;
	const int menuHeight = UIConfig::AddonMenuIconRowHeight + UIConfig::AddonMenuDetailsHeight;
	Rect(m_position.x+16, iconRowTop, Scene::Width(), UIConfig::AddonMenuIconRowHeight).draw(Color(9, 132, 227, 200));
	Rect(m_position.x+16, detailsTop, Scene::Width(), UIConfig::AddonMenuDetailsHeight).draw(Color(45, 52, 54, 200));
	Rect(m_position.x, detailsTop, 16, menuHeight).draw(Color(45, 52, 54, 200));
	
	if (m_show_addons.size() > 0) {
		const bool overInformation = m_show_information_menu && informationPanel().mouseOver();
		int selectedI = -1, cursorI = -1;
		for (int i=0; i<(int)m_show_addons.size(); i++) {
			String addonName = m_show_addons[i]->getName(NameMode::English);
			const int iconSize = UIConfig::AddonIconSize;
			const int iconStep = UIConfig::AddonIconStep;
			const int iconX = m_position.x + 30 + iconStep * i;
			const int iconY = iconRowTop + (UIConfig::AddonMenuIconRowHeight - iconSize) / 2;
			
			bool cursorOn = (Cursor::Pos().x >= iconX && Cursor::Pos().y >= iconY && Cursor::Pos().x < iconX+iconSize && Cursor::Pos().y <= iconY+iconSize);
			if (cursorOn || m_selected_addon_name == addonName) {
				m_show_addons[i]->drawIcon(PositionStruct{iconX, iconY}, PositionStruct{0, 32}, Size(iconSize, iconSize));
				
				if (MouseL.down() && !overInformation &&
					Cursor::Pos().x >= m_position.x+30 && Cursor::Pos().x <= m_position.x-30+m_size.x &&
					Cursor::Pos().y >= iconY && Cursor::Pos().y <= iconY+iconSize) {
					if (m_selected_addon_name == addonName) {
						m_selected_addon_name = U"";
						m_selected_addon = nullptr;
					}
					else {
						m_selected_addon_name = addonName;
						m_selected_addon = m_show_addons[i];
					}
				}
				
				selectedI = i;
				
				if (cursorOn || cursorI == -1) {
					cursorI = i;
				}
			}
			else {
				m_show_addons[i]->drawIcon(PositionStruct{iconX, iconY}, PositionStruct{0, 0}, Size(iconSize, iconSize));
			}
		}
		
		if (cursorI == selectedI && selectedI >= 0) {
			// 名前と説明
			String nameJP = m_show_addons[selectedI]->getName(NameMode::Japanese);
			const int nameY = detailsTop + 4;
			const int summaryY = nameY + static_cast<int>((*m_font16)(nameJP).region().h) + UIConfig::AddonMenuTextGap;
			(*m_font16)(nameJP).draw(m_position.x+30, nameY);
			(*m_font12)(m_show_addons[selectedI]->getSummary()).draw(m_position.x+30, summaryY);
			
			// 効果アイコン
			::map<RateID::Type, EffectStruct> effects = m_show_addons[selectedI]->getEffects();
			int i = 0;
			int leftmost = m_position.x + 50 + (*m_font16)(nameJP).region().w;
			for (auto effect = effects.begin(); effect != effects.end(); effect++) {
				if (!m_effect_icons[effect->first].isEmpty()) {
					m_effect_icons[effect->first].draw(leftmost+i*48, nameY);
					(*m_font12)(U"{:+}"_fmt(effect->second.influence)).draw(leftmost+i*48+22, nameY);
					i++;
				}
			}
		}
		else if (cursorI >= 0) {
			String nameJP = m_show_addons[cursorI]->getName(NameMode::Japanese);
			const int nameY = detailsTop + 4;
			const int summaryY = nameY + static_cast<int>((*m_font16)(nameJP).region().h) + UIConfig::AddonMenuTextGap;
			(*m_font16)(nameJP).draw(m_position.x+30, nameY);
			(*m_font12)(m_show_addons[cursorI]->getSummary()).draw(m_position.x+30, summaryY);
			
			// 効果アイコン
			::map<RateID::Type, EffectStruct> effects = m_show_addons[cursorI]->getEffects();
			int i = 0;
			int leftmost = m_position.x + 50 + (*m_font16)(nameJP).region().w;
			for (auto effect = effects.begin(); effect != effects.end(); effect++) {
				if (!m_effect_icons[effect->first].isEmpty()) {
					m_effect_icons[effect->first].draw(leftmost+i*48, nameY);
					(*m_font12)(U"{:+}"_fmt(effect->second.influence)).draw(leftmost+i*48+22, nameY);
					i++;
				}
			}
		}
		
		for (int i=0; i<(int)m_category_buttons.size(); i++) {
			const int categoryIconSize = UIConfig::scaleIcon(16);
			const int categoryY = iconRowTop + UIConfig::AddonCategoryButtonGap + i * (categoryIconSize + UIConfig::AddonCategoryButtonGap);
			m_category_buttons[i].second.put(PositionStruct{0, categoryY});
			
			if (!overInformation && m_category_buttons[i].second.push()) {
				if (m_category_buttons[i].second.isActive()) {
					m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category, m_category_buttons[i].first});
					
					for (int j=0; j<(int)m_category_buttons.size(); j++) {
						if (j != i) {
							m_category_buttons[j].second.release();
						}
					}
				}
				else {
					m_show_addons = m_map->getFitAddons(Array<CategoryID::Type>{m_current_category});
				}
			}
		}
	}
}

Rect Menu::ratePanel() const {
	const int width = Min(420, Scene::Width());
	const int height = 122;
	const int buttonX = m_position.x + static_cast<int>(m_button.at(U"rate").getHitbox().center().x);
	return Rect(Clamp(buttonX - width / 2, 0, Scene::Width() - width),
		Max(0, mapAreaBottom() - height), width, height);
}

bool Menu::rateMenu() {
	using rust::citymap::DistrictKind;
	using rust::citymap::NoiseBand;
	const std::pair<StatisticsView, StringView> choices[] = {
		{StatisticsView::District, U"地区種別"}, {StatisticsView::LandPrice, U"地価"},
		{StatisticsView::Crime, U"犯罪率"}, {StatisticsView::Education, U"教育度"},
		{StatisticsView::Happiness, U"幸福度"}, {StatisticsView::Noise, U"騒音"},
		{StatisticsView::None, U"通常表示"},
	};
	const Rect panel = ratePanel();
	panel.draw(Color(45, 52, 54));
	const int buttonWidth = (panel.w - 16) / 4;
	bool changed = false;
	for (int i = 0; i < static_cast<int>(std::size(choices)); ++i) {
		const auto [view, label] = choices[i];
		const Rect button(panel.x + 8 + (i % 4) * buttonWidth, panel.y + 6 + (i / 4) * 32,
			buttonWidth - 4, 28);
		if (button.leftClicked()) {
			m_statistics_view = m_statistics_view == view ? StatisticsView::None : view;
			m_map->setStatisticsView(m_statistics_view);
			changed = true;
		}
		button.draw(m_statistics_view == view ? Color(9, 105, 180) : Color(59, 68, 71));
		(*m_font12)(label).drawAt(button.center(), Palette::White);
	}

	int legendIndex = 0;
	const auto legend = [&](Color color, StringView label) {
		const int x = panel.x + 10 + (legendIndex % 3) * ((panel.w - 16) / 3);
		const int y = panel.y + 73 + (legendIndex / 3) * 22;
		Rect(x, y + 3, 14, 14).draw(color);
		(*m_font12)(label).draw(x + 20, y, Palette::White);
		++legendIndex;
	};

	switch (m_statistics_view) {
	case StatisticsView::District:
		legend(CityMap::districtColor(DistrictKind::Residential), U"住居");
		legend(CityMap::districtColor(DistrictKind::Commercial), U"商業");
		legend(CityMap::districtColor(DistrictKind::Office), U"オフィス");
		legend(CityMap::districtColor(DistrictKind::Industrial), U"工業");
		legend(CityMap::districtColor(DistrictKind::Farm), U"農業");
		legend(CityMap::districtColor(DistrictKind::Public), U"公共施設");
		break;
	case StatisticsView::Noise:
		legend(CityMap::noiseColor(NoiseBand::AtMostMinus50), U"−50 以下");
		legend(CityMap::noiseColor(NoiseBand::Minus49ToMinus1), U"−49〜−1");
		legend(CityMap::noiseColor(NoiseBand::Zero), U"0  影響なし");
		legend(CityMap::noiseColor(NoiseBand::OneTo30), U"1〜30");
		legend(CityMap::noiseColor(NoiseBand::From31To60), U"31〜60");
		legend(CityMap::noiseColor(NoiseBand::AtLeast61), U"61 以上");
		break;
	case StatisticsView::Happiness:
		legend(CityMap::happinessColor(-30), U"−30 以下");
		legend(CityMap::happinessColor(10), U"10");
		legend(CityMap::happinessColor(40), U"40 以上");
		break;
	case StatisticsView::LandPrice:
	case StatisticsView::Crime:
	case StatisticsView::Education: {
		const bool crime = m_statistics_view == StatisticsView::Crime;
		const auto rate = crime ? RateID::CrimeRate
			: m_statistics_view == StatisticsView::LandPrice ? RateID::LandPrice : RateID::EducationRate;
		const int standard = crime ? 0 : 50;
		legend(Tile::rateColor(rate, standard - 50), U"低い");
		legend(Tile::rateColor(rate, standard), crime ? U"0" : U"50");
		legend(Tile::rateColor(rate, standard + 50), U"高い");
		break;
	}
	case StatisticsView::None:
		break;
	}
	return changed;
}
