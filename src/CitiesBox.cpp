//
//  CitiesBox.cpp
//  Cities-Box
//
//	main関数で実行する内容
//
//  Created by YotioSoft on 2021/03/23.
//

#include "CitiesBox.hpp"
#include <chrono>
#include <random>

namespace {
	using SimulationSpeed = rust::citymap::SimulationSpeed;
	class Precipitation {
	public:
		void draw(rust::citymap::Weather weather, bool paused, double elapsed) {
			using rust::citymap::Weather;
			if (weather == Weather::Sunny) return;
			const bool snow = weather == Weather::Snow;
			if (!paused) m_time += elapsed;
			const double width = Scene::Width();
			const double height = Scene::Height() - UIConfig::MenuBarHeight;
			if (width <= 0 || height <= 0) return;
			const size_t count = snow ? snowParticleCount : rainParticleCount;
			for (size_t i = 0; i < count; ++i) {
				const auto& particle = m_particles[i];
				const double speed = (snow ? 52.0 : 255.0) * particle.speed;
				const double y = std::fmod(particle.y * (height + 24.0) + m_time * speed, height + 24.0) - 24.0;
				const double x = particle.x * width + (snow ? std::sin(m_time * 2.0 + i) * 10.0 : 0.0);
				if (snow) {
					Circle(x, y, particle.speed * 1.6).draw(Color(250, 250, 255, 220));
				}
				else if (y > -20.0) {
					Line(x, Max(0.0, y), x, Min(height, y + 20)).draw(1.5, Color(203, 226, 255, 196));
				}
			}
		}

		Precipitation() {
			std::minstd_rand engine(std::random_device{}());
			std::uniform_real_distribution<double> unit(0.0, 1.0);
			for (auto& particle : m_particles) {
				particle = {unit(engine), unit(engine), 0.7 + unit(engine) * 0.6};
			}
		}

	private:
		static constexpr size_t rainParticleCount = 70;
		static constexpr size_t snowParticleCount = 50;
		struct Particle { double x, y, speed; };
		std::array<Particle, rainParticleCount> m_particles;
		double m_time = 0.0;
	};

	constexpr int speedButtonWidth = 86;
	constexpr int pauseButtonWidth = 44;
	constexpr int timeControlsWidth = speedButtonWidth + pauseButtonWidth;

	const char* speedIcon(SimulationSpeed speed) {
		switch (speed) {
		case SimulationSpeed::Slow: return "slow";
		case SimulationSpeed::Fast: return "fast";
		case SimulationSpeed::VeryFast: return "very_fast";
		case SimulationSpeed::Maximum: return "very_very_fast";
		default: return "normal";
		}
	}

	void drawTimeButton(const Rect& rect, bool selected = false) {
		rect.stretched(-1).rounded(4).draw(selected ? Color(33, 111, 115)
			: rect.mouseOver() ? Color(65, 80, 92) : Color(26, 35, 44));
	}
}

void CitiesBox() {
	Window::SetTitle(TITLE);
	specific::moveToCurrentDir();
	
	UnitaryTools::debugInit();
	
	Window::SetStyle(WindowStyle::Sizable);
	Scene::SetResizeMode(ResizeMode::Virtual);
	
	Scene::SetBackground(Color(50, 50, 50));
	
	/*---------------------------------------------
					ファイル読み込み
	 --------------------------------------------*/
	// 画像の読み込み
	ImagesStruct images;
	loadImages(images);
	const auto& speedImages = images.images.at("speed");
	
	// サウンドファイルの読み込み
	Sound bgm;
	bgm.searchSoundFiles("./sound/BGM");
	
	// フォントの宣言
	auto fonts = GeneralSetting::displayFonts();
	auto& [font16, font12, font8] = fonts;
	
	// タイトルメニュー画面
	String mapFilePath;
	bool createMap = false;
	bool restoreAutosave = false;
	String cityName;
	Size newMapSize{ 100, 100 };
	pair<bool, GeneralSetting> title_menu_ret = titleMenu(images, font16, mapFilePath, createMap, restoreAutosave, cityName, newMapSize);
	if (!title_menu_ret.first) {
		return;				// タイトル画面でウィンドウを閉じたらプログラム終了
	}
	GeneralSetting general_setting = title_menu_ret.second;
	fonts = GeneralSetting::displayFonts();
	Size before_window_size = Scene::Size();
	
	// マップとアドオンの読み込み
	CityMap map;
	if (!(createMap ? map.create(mapFilePath, cityName, newMapSize) : map.load(mapFilePath, restoreAutosave))) {
		UnitaryTools::showErrorMessage(U"マップの読み込みに失敗しました。", map.getLastLoadError());
		return;
	}
	
	map.useMonthlyAutosave(rust::citymap::monthly_autosave_enabled());
	String autosaveStatus;
	double autosaveStatusUntil = 0.0;

	// カメラの初期位置
	CameraStruct camera;
	camera.position = PositionStruct{-Scene::Width()/2+64/2, -150};
	
	// カーソルの位置
	CursorStruct cursor;
	cursor.texture = &(images.images["pointer"]["blue"].texture);
	CursorStruct cursor_before = cursor;
	
	// 描画処理
	RenderTexture bufferTexture(Scene::Width(), Scene::Height(), Color(30, 30, 30));
	bool updateMap = true, firstLoop = true;
	
	// サブウィンドウ
	//SubWindow subWindow(U"Test Window", &font16, Size(400, 200), Color(Palette::White));
	//SubWindow subWindow2(U"Test Window2", &font16, Size(300, 150), Color(Palette::White));
	
	// メニュー
	Menu menu;
	menu.set(PositionStruct{0, Scene::Height()-UIConfig::MenuBarHeight}, Size(Scene::Width(), UIConfig::MenuBarHeight), &map, &bgm, &font8, &font12, &font16);
	
	// 選択されたアドオン
	CBAddon* selectedAddon = nullptr;
    Optional<CoordinateStruct> previewTile;
    auto selectedDirection = DirectionID::Disabled;
    struct TouchBuildTap {
        double time;
        DirectionID::Type direction;
    };
    Optional<TouchBuildTap> firstBuildTap;
    constexpr double doubleTapSeconds = 0.65;
    bool touchTurnVisible = false;
    bool buildGesture = false;
	
	// 前回左クリックしたときのマップ上の座標
	Optional<CoordinateStruct> lastBuildTile;
	bool paintingZone = false;
	bool popupPress = false;
	Optional<CoordinateStruct> lastZoneTile;
	bool buildErrorShown = false;
	CityMap::BuildingOverview buildingOverview;
	bool showBuildingOverview = false;
	bool editingBuildingName = false;
	TextEditState buildingNameInput;
	constexpr int overviewWidth = 280;
	constexpr int overviewHeight = 200;
	constexpr int overviewTop = 90;
	Vec2 overviewPosition{ 10, overviewTop };
	CoordinateStruct overviewCoordinate{ -1, -1 };
	
	// Rust側の都市状態（表示用スナップショット）
	SimulationSnapshot simulation = map.getSimulationSnapshot();
	TimeStruct time = simulation.time;
	
	// Details Barの設定
	DetailsBar detailsBar(PositionStruct{Scene::Size().x-UIConfig::DetailsBarWidth, 10}, &font16);
	
	Precipitation precipitation;
	const auto drawDetails = [&](const SimulationSnapshot& snapshot) {
		detailsBar.printWeather(snapshot.weather);
		detailsBar.printTemperature(snapshot.temperature);
		detailsBar.printPopulation(snapshot.population);
		detailsBar.printMoney(snapshot.money);
		detailsBar.printTime(snapshot.time);
	};

	// BGMの再生（ランダム）
	bgm.playBGM();
	
	// 更新前のLayerType
	LayerType::Type before_layer_type = UnitaryTools::timeToLayerType(time);

	// カーソル変更用の変数
	// ライブラリ側のWindows版でウィンドウのリサイズ後にカーソルがもとに戻らないバグに対する応急措置
	Vec2 before_cursor_pos = Cursor::Pos();
	bool changed_cursor_style = true;
	const auto nowInNanoseconds = [] {
		return std::chrono::time_point_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now());
	};
	auto lastFrame = nowInNanoseconds();
	bool timeControlsCaptured = false;
	
	while (System::Update()) {
		const auto frame = nowInNanoseconds();
		const auto elapsedNs = (frame - lastFrame).count();
		lastFrame = frame;
		// ウィンドウサイズが変更されたら再描画
		if (before_window_size != Scene::Size()) {
			Size new_size = Scene::Size();

			// テクスチャをリサイズ
			bufferTexture = RenderTexture(new_size.x, new_size.y, Color(30, 30, 30));

			// メニューを再設置
			menu.set(PositionStruct{ 0, new_size.y - UIConfig::MenuBarHeight }, Size(new_size.x, UIConfig::MenuBarHeight), &map, &bgm, &font8, &font12, &font16);

			// Details Barの位置を変更
			detailsBar.setPos(PositionStruct{ new_size.x - UIConfig::DetailsBarWidth, 10 });

			before_window_size = new_size;
			updateMap = true;
		}

		const Rect timeControls(Max(0, Scene::Width() - timeControlsWidth - 10), 42, timeControlsWidth, 42);
		const bool overTimeControls = timeControls.mouseOver() && !menu.isPointerOverPopup();
		if (MouseL.down()) {
			timeControlsCaptured = overTimeControls;
		}
		else if (!MouseL.pressed()) {
			timeControlsCaptured = false;
		}
		const bool blockMapPointer = overTimeControls || timeControlsCaptured;

		// カメラの操作
		Point touchPan{0, 0};
#if SIV3D_PLATFORM(WEB)
		touchPan = specific::mapEdgeTouchDirection(menu.mapAreaBottom(), menu.activePopupRect(), timeControls);
#endif
		if (!editingBuildingName && (KeyLeft.pressed() || touchPan.x < 0)) {
			camera.position.x -= 20 * Max(1, -touchPan.x);
			updateMap = true;
		}
		if (!editingBuildingName && (KeyRight.pressed() || touchPan.x > 0)) {
			camera.position.x += 20 * Max(1, touchPan.x);
			updateMap = true;
		}
		if (!editingBuildingName && (KeyUp.pressed() || touchPan.y < 0)) {
			camera.position.y -= 10 * Max(1, -touchPan.y);
			updateMap = true;
		}
		if (!editingBuildingName && (KeyDown.pressed() || touchPan.y > 0)) {
			camera.position.y += 10 * Max(1, touchPan.y);
			updateMap = true;
		}
		
		// カーソルの位置を取得
		if (updateMap || Cursor::Delta().x != 0 || Cursor::Delta().y != 0 || MouseL.pressed() != cursor.pressed) {
			cursor_before = cursor;
			
			cursor.position = PositionStruct{Cursor::Pos().x, Cursor::Pos().y};
			cursor.coordinate = map.positionToCoordinate(cursor.position, camera);
			cursor.position_per_tiles = map.coordinateToPosition(cursor.coordinate, camera);
			cursor.pressed = MouseL.pressed();
			
			updateMap = true;
		}
		
		// マップなどを更新する必要がある場合はバッファに描画（更新）する
		if (updateMap) {
			bufferTexture.clear(Color(30, 30, 30));
			
			// マップの描画
			ScopedRenderTarget2D target(bufferTexture);
			map.draw(camera, cursor);
			
			if (firstLoop) {
				firstLoop = false;
			}
			else {
				updateMap = false;
			}
		}
		
		// 更新すべき時刻になったら更新を有効にする
		LayerType::Type layer_type = UnitaryTools::timeToLayerType(time);
		if (layer_type != before_layer_type) {
			updateMap = true;
			before_layer_type = layer_type;
		}
		
		// バッファを描画
		bufferTexture.draw(0, 0);
		
		// このフレームまでの経過時間を、速度や一時停止の操作より先に反映する。
		simulation = map.updateWorld(elapsedNs, updateMap);
		precipitation.draw(simulation.weather, simulation.paused,
			Min(0.05, static_cast<double>(elapsedNs) / 1'000'000'000));
		if (const String status = map.takeAutosaveStatus(); !status.isEmpty()) {
			autosaveStatus = status;
			autosaveStatusUntil = Scene::Time() + 10.0;
		}
		if (Scene::Time() < autosaveStatusUntil) {
			const Rect area(10, 48, Max(1, Scene::Width() - 20), 38);
			area.draw(Color(25, 30, 35, 235));
			font12(autosaveStatus).draw(RectF(area.stretched(-5)), Palette::White);
		}
		time = simulation.time;
		const Rect speedButton(timeControls.x, timeControls.y, speedButtonWidth, timeControls.h);
		const Rect pauseButton(speedButton.x + speedButton.w, timeControls.y, pauseButtonWidth, timeControls.h);
		if (overTimeControls && speedButton.leftClicked()) {
			map.cycleSimulationSpeed();
			simulation = map.getSimulationSnapshot();
		}
		else if (overTimeControls && pauseButton.leftClicked()) {
			map.toggleSimulationPause();
			simulation = map.getSimulationSnapshot();
		}
		drawTimeButton(speedButton);
		drawTimeButton(pauseButton, simulation.paused);
		const auto speed = simulation.speed;
		const String speedLabel = speed == SimulationSpeed::Slow ? U"¼×"
			: U"{}×"_fmt(static_cast<int>(speed) / static_cast<int>(SimulationSpeed::Normal));
		speedImages.at(speedIcon(speed)).texture.drawAt(speedButton.x + 22, speedButton.center().y);
		font12(speedLabel).drawAt(speedButton.x + 62, speedButton.center().y, Palette::White);
		speedImages.at("pause").texture(0, simulation.paused ? 32 : 0, 32, 32).drawAt(pauseButton.center());
		menu.update(simulation, camera.zoom);
		
		// Details Barの表示
		drawDetails(simulation);
		
		// メニュー及びアドオン選択メニューの表示
		// アドオンが選択されたら、選択されたアドオンのポインタを返す
		auto* previousAddon = selectedAddon;
		selectedAddon = menu.draw(updateMap, simulation, camera.zoom);
        if (previousAddon != selectedAddon) {
            previewTile.reset();
            firstBuildTap.reset();
            touchTurnVisible = false;
            selectedDirection = DirectionID::Disabled;
            buildGesture = false;
        }
		if (menu.settingsRequested()) {
			firstBuildTap.reset();
			buildGesture = false;
			paintingZone = false;
			editingBuildingName = false;
			Optional<bool> drawnNightPreview;
			general_setting.cityScreen(fonts, map, bgm, [&](bool applied, bool previewDarkOnNight) {
				if (applied) menu.refreshCityInformation();
				if (drawnNightPreview != previewDarkOnNight || bufferTexture.size() != Scene::Size()) {
					if (bufferTexture.size() != Scene::Size()) {
						bufferTexture = RenderTexture(Scene::Size(), Color(30, 30, 30));
						detailsBar.setPos(PositionStruct{Scene::Width() - UIConfig::DetailsBarWidth, 10});
					}
					bufferTexture.clear(Color(30, 30, 30));
					const ScopedRenderTarget2D target(bufferTexture);
					map.draw(camera, cursor, previewDarkOnNight);
					drawnNightPreview = previewDarkOnNight;
				}
				bufferTexture.draw(0, 0);
				simulation = map.getSimulationSnapshot();
				precipitation.draw(simulation.weather, true, 0.0);
				drawDetails(simulation);
				menu.drawCityInformation(false);
				bgm.playingBGM();
			});
			map.useMonthlyAutosave(rust::citymap::monthly_autosave_enabled());
			lastFrame = nowInNanoseconds();
			updateMap = true;
			continue;
		}
		menu.addonMenu();
		if (menu.bgmMenu()) {
			updateMap = true;
		}
		const bool overPopup = menu.isPointerOverPopup();
		if (MouseL.down()) popupPress = overPopup;
		const auto zone = menu.selectedZone();
		if (MouseL.down() && !blockMapPointer && selectedAddon == nullptr && !zone && !overPopup && cursor.position.y < Scene::Height() - UIConfig::MenuBarHeight) {
			const Rect panel(static_cast<int>(overviewPosition.x), static_cast<int>(overviewPosition.y), overviewWidth, overviewHeight);
			if (!showBuildingOverview || !panel.mouseOver()) {
				showBuildingOverview = map.getBuildingOverview(cursor.coordinate, buildingOverview);
				editingBuildingName = false;
				if (showBuildingOverview) {
					overviewCoordinate = cursor.coordinate;
				}
			}
		}
		
		//font16(U"{:04d}"_fmt(time.year)+U"/"+U"{:02d}"_fmt(time.month)+U"/"+U"{:02d}"_fmt(time.date)+U" "+U"{:02d}"_fmt(time.hour)+U":"+U"{:02d}"_fmt(time.minutes)).draw(230, Scene::Height()-25-3);
		
		const bool overZoneMap = !blockMapPointer && !overPopup && cursor.position.y < menu.mapAreaBottom();
		if (MouseL.down()) {
			paintingZone = zone.has_value() && overZoneMap;
			lastZoneTile.reset();
		}
		if (paintingZone && zone && MouseL.pressed() && overZoneMap) {
			const auto tile = map.positionToCoordinate(cursor.position, camera, false);
			const Size size = map.getMapSize();
			if (tile.x >= 0 && tile.y >= 0 && tile.x < size.x && tile.y < size.y) {
				if (!lastZoneTile) {
					updateMap |= map.setZone(tile, *zone);
				}
				else {
					const int dx = tile.x - lastZoneTile->x;
					const int dy = tile.y - lastZoneTile->y;
					const int steps = Max(std::abs(dx), std::abs(dy));
					for (int i = 1; i <= steps; ++i) {
						const double ratio = static_cast<double>(i) / steps;
						updateMap |= map.setZone({
							lastZoneTile->x + static_cast<int>(std::lround(dx * ratio)),
							lastZoneTile->y + static_cast<int>(std::lround(dy * ratio))
						}, *zone);
					}
				}
				lastZoneTile = tile;
			}
			else {
				lastZoneTile.reset();
			}
		}
		else {
			lastZoneTile.reset();
		}

        const bool buildingTool = selectedAddon && !selectedAddon->isInCategories(CategoryID::Connectable)
            && !selectedAddon->isInCategories(CategoryID::Tile)
            && !selectedAddon->isInCategories(CategoryID::PutType);
        const bool overOverview = showBuildingOverview
            && RectF(overviewPosition, overviewWidth, overviewHeight).mouseOver();
        const bool overBuildMap = overZoneMap && !(MouseL.pressed() && popupPress)
            && !overOverview && !editingBuildingName;
        bool touchBuilding = false;
        const Rect turnButton(Scene::Width() / 2 - 62, 65, 124, 36);
#if SIV3D_PLATFORM(WEB)
        touchBuilding = buildingTool && specific::isTouchInput();
#endif
        // Reserve the turn control so tapping it can never arm or confirm construction.
        const bool overTurnButton = touchBuilding && touchTurnVisible && turnButton.mouseOver();
        touchTurnVisible = false;
        const bool overTarget = overBuildMap && !overTurnButton;
        const bool mapTap = touchBuilding && overTarget && MouseL.down();
        if (!touchBuilding || (MouseL.down() && !mapTap)) {
            firstBuildTap.reset();
        }

        CursorStruct target = cursor;
        if (buildingTool && overTarget && (!touchBuilding || mapTap)) {
            const auto next = map.positionToCoordinate(cursor.position, camera, false);
            if (!previewTile || previewTile->x != next.x || previewTile->y != next.y) {
                selectedDirection = DirectionID::Disabled;
                firstBuildTap.reset();
            }
            previewTile = next;
        }

        const double now = Scene::Time();
        const bool doubleTap = mapTap && firstBuildTap && now - firstBuildTap->time <= doubleTapSeconds;
        auto buildDirection = selectedDirection;
        bool confirmTouchBuild = false;
        bool turnPressed = false;
        if (buildingTool && previewTile && (overTarget || touchBuilding)) {
            target.coordinate = *previewTile;
            const auto previewDirection = doubleTap ? firstBuildTap->direction : selectedDirection;
            auto preview = map.previewBuilding(*previewTile, selectedAddon, previewDirection);
            const bool canTurn = preview.candidates.size() > 1
                || (!preview.allowed && !preview.candidates.empty());
            turnPressed = canTurn && overBuildMap
                && ((overTarget && KeySpace.down()) || (overTurnButton && MouseL.down()));
            if (turnPressed) {
                const auto& candidates = preview.candidates;
                size_t next = 0;
                for (size_t i = 0; preview.allowed && i < candidates.size(); ++i) {
                    if (candidates[i].direction == preview.placement.direction) {
                        next = (i + 1) % candidates.size();
                        break;
                    }
                }
                preview.placement = candidates[next];
                preview.allowed = true;
                selectedDirection = static_cast<DirectionID::Type>(preview.placement.direction);
                buildDirection = selectedDirection;
                firstBuildTap.reset();
                buildGesture = false;
            }

            if (preview.allowed) {
                const Rect previousScissor = Graphics2D::GetScissorRect();
                {
                    const ScopedRenderStates2D clip(RasterizerState::SolidCullNoneScissor);
                    Graphics2D::SetScissorRect(Rect(0, 0, Scene::Width(), menu.mapAreaBottom()));
                    map.drawBuildingPreview(camera, *previewTile, preview.placement);
                    Graphics2D::SetScissorRect(previousScissor);
                }
            }
            if (mapTap && !turnPressed) {
                firstBuildTap.reset();
                if (preview.allowed) {
                    buildDirection = static_cast<DirectionID::Type>(preview.placement.direction);
                    confirmTouchBuild = doubleTap;
                    if (!doubleTap) {
                        firstBuildTap = TouchBuildTap{now, buildDirection};
                    }
                }
            }
            touchTurnVisible = touchBuilding && canTurn;
            if (touchTurnVisible) {
                turnButton.rounded(5).draw(Color(36, 76, 93));
                font12(U"向きを変更").drawAt(turnButton.center(), Palette::White);
            }

            String message;
            if (!preview.allowed) {
                message = U"建設不可\n"
                    + Unicode::FromUTF8(std::string(preview.error_message.data(), preview.error_message.size()));
            }
            else if (touchBuilding) {
                message = U"建設可能  同じマスをダブルタップ";
            }
            else {
                message = canTurn ? U"建設可能  Space で向きを切り替え" : U"建設可能";
            }
            const auto label = font12(message);
            const RectF labelSize = label.region().stretched(9, 4);
            const Vec2 anchor = map.tileScreenCenter(*previewTile, camera);
            const double minY = (touchTurnVisible ? turnButton.y + turnButton.h : 38)
                + labelSize.h / 2 + 6;
            const double maxY = Max(minY, menu.mapAreaBottom() - labelSize.h / 2 - 4);
            const double minX = Min(labelSize.w / 2 + 4, Scene::Width() / 2.0);
            const Vec2 center{
                Clamp(anchor.x, minX, Scene::Width() - minX),
                Clamp(anchor.y - CHIP_SIZE / 4.0 * camera.zoom - labelSize.h / 2 - 6, minY, maxY)
            };
            const Color status = preview.allowed ? Color(25, 69, 63, 240) : Color(104, 41, 42, 240);
            label.regionAt(center).stretched(9, 4).rounded(4).draw(status);
            label.drawAt(center, Palette::White);
        }

        if (MouseL.down()) {
            buildGesture = selectedAddon && overTarget && !touchBuilding && !turnPressed;
        }
        if (!MouseL.pressed()) {
            buildGesture = false;
            lastBuildTile.reset();
            buildErrorShown = false;
        }
        if (selectedAddon && (confirmTouchBuild || (buildGesture && MouseL.pressed() && overTarget))) {
            if (confirmTouchBuild || !lastBuildTile || lastBuildTile->x != target.coordinate.x
                || lastBuildTile->y != target.coordinate.y) {
                const bool built = map.build(target, cursor_before, selectedAddon, true, buildDirection);
                if (!built && !buildErrorShown && !map.getLastBuildError().isEmpty()) {
                    UnitaryTools::showErrorMessage(U"建設できません。", map.getLastBuildError());
                    buildErrorShown = true;
                }
                if (built && touchBuilding) {
                    previewTile.reset();
                    touchTurnVisible = false;
                    selectedDirection = DirectionID::Disabled;
                }
                lastBuildTile = target.coordinate;
                updateMap |= built;
            }
        }

		if (showBuildingOverview) {
			CityMap::BuildingOverview currentOverview;
			if (map.getBuildingOverview(overviewCoordinate, currentOverview)
				&& currentOverview.objectID == buildingOverview.objectID) {
				buildingOverview = std::move(currentOverview);
			}
			else {
				showBuildingOverview = false;
				editingBuildingName = false;
			}
		}

		if (showBuildingOverview) {
			const Vec2 anchor = map.tileScreenCenter(overviewCoordinate, camera);
			overviewPosition = Vec2{
				Clamp(anchor.x - overviewWidth / 2, 8.0, static_cast<double>(Max(8, Scene::Width() - overviewWidth - 8))),
				Clamp(anchor.y >= overviewHeight + 112 ? anchor.y - overviewHeight - 42 : anchor.y + 42,
					static_cast<double>(overviewTop), static_cast<double>(Max(overviewTop, Scene::Height() - overviewHeight - 60)))
			};
			const int x = static_cast<int>(overviewPosition.x);
			const int y = static_cast<int>(overviewPosition.y);
			const Vec2 lineStart{
				Clamp(anchor.x, static_cast<double>(x + 10), static_cast<double>(x + overviewWidth - 10)),
				anchor.y >= y + overviewHeight / 2 ? static_cast<double>(y + overviewHeight) : static_cast<double>(y)
			};
			Line(lineStart, anchor).draw(5, Color(15, 28, 35));
			Line(lineStart, anchor).draw(2, Color(109, 229, 222));
			Circle(anchor, 8).draw(Color(15, 28, 35));
			Circle(anchor, 6).draw(Palette::White);
			Circle(anchor, 3).draw(Color(71, 184, 184));
			Rect(x, y, overviewWidth, overviewHeight).draw(Color(26, 35, 44, 245));
			Rect(x, y, overviewWidth, 3).draw(Color(71, 184, 184));
			font12(buildingOverview.name).draw(x + 10, y + 11, Palette::White);
			const Rect closeButton(x + overviewWidth - 36, y + 7, 28, 28);
			const Rect editButton(closeButton.x - 34, closeButton.y, closeButton.w, closeButton.h);
			auto drawIconButton = [](const Rect& button) {
				button.rounded(4).draw(button.mouseOver() ? Color(213, 232, 244) : Palette::White);
			};
			drawIconButton(closeButton);
			const Vec2 closeCenter = closeButton.center();
			const Color iconColor(26, 35, 44);
			Line(closeCenter + Vec2{-5, -5}, closeCenter + Vec2{5, 5}).draw(2, iconColor);
			Line(closeCenter + Vec2{-5, 5}, closeCenter + Vec2{5, -5}).draw(2, iconColor);
			if (!overPopup && closeButton.leftClicked()) {
				showBuildingOverview = false;
				editingBuildingName = false;
			}
			else if (!editingBuildingName) {
				drawIconButton(editButton);
				const Vec2 center = editButton.center();
				Line(center + Vec2{-3, 3}, center + Vec2{5, -5}).draw(5, iconColor);
				Triangle(center + Vec2{-7, 7}, center + Vec2{-5, 1}, center + Vec2{-1, 5}).draw(iconColor);
				if (!overPopup && editButton.leftClicked()) {
					buildingNameInput.text = buildingOverview.name;
					buildingNameInput.cursorPos = buildingNameInput.text.size();
					editingBuildingName = true;
				}
			}
			font12(U"種類: {}"_fmt(buildingOverview.type)).draw(x + 10, y + 40, Palette::White);
			if (!buildingOverview.headcountLabel.isEmpty()) {
				font12(U"{}: {} 人"_fmt(buildingOverview.headcountLabel, buildingOverview.headcount)).draw(x + 10, y + 60, Palette::White);
			}
			const auto& effects = buildingOverview.effects;
			auto effectText = [&](RateID::Type rate, const String& label, int row) {
				const auto it = effects.find(rate);
				const int value = (it == effects.end()) ? 0 : it->second.influence;
				font12(U"{}: {:+d}"_fmt(label, value)).draw(x + 10, y + 84 + row * 18, Palette::White);
			};
			effectText(RateID::CrimeRate, U"治安への影響", 0);
			effectText(RateID::LandPrice, U"地価への影響", 1);
			effectText(RateID::EducationRate, U"教育への影響", 2);
			effectText(RateID::NoiseRate, U"騒音への影響", 3);
			if (editingBuildingName) {
				constexpr int nameInputWidth = 178;
				const Point nameInputPosition(x + 10, y + 156);
				const RectF region = SimpleGUI::TextBoxRegion(nameInputPosition, nameInputWidth);
				const auto& font = SimpleGUI::GetFont();
				const String prefix = buildingNameInput.text.substr(0, buildingNameInput.cursorPos);
				const String composition = buildingNameInput.active ? TextInput::GetEditingText() : String{};
				const double caretWidth = font(prefix + composition).region().w;
				const double scroll = Max(0.0, caretWidth - (nameInputWidth - 24.0));
				const double textWidth = font(buildingNameInput.text + composition).region().w;
				const Rect previousScissor = Graphics2D::GetScissorRect();
				{
					// Keep the native text editing and IME behavior, but clip the scrolled drawing.
					const ScopedRenderStates2D clip(RasterizerState::SolidCullNoneScissor);
					Graphics2D::SetScissorRect(Rect(nameInputPosition, Size(nameInputWidth, static_cast<int>(std::ceil(region.h)))));
					SimpleGUI::TextBox(buildingNameInput,
						Vec2(nameInputPosition.x - scroll, nameInputPosition.y),
						Max(nameInputWidth + scroll, textWidth + 24.0));
					Graphics2D::SetScissorRect(previousScissor);
				}
				if (SimpleGUI::Button(U"保存", Vec2(x + 194, y + 156), 76) && map.renameBuilding(buildingOverview.objectID, buildingNameInput.text)) {
					buildingOverview.name = buildingNameInput.text;
					editingBuildingName = false;
				}
			}
		}
		
		menu.drawCityInformation();

		// BGMの再生中の処理
		bgm.playingBGM();
		
		System::Sleep(20);
	}
	
	map.freeMapAndAddons();
	
	return;
}
