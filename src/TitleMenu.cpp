//
//  TitleMenu.cpp
//  Cities Box
//
//  Created by YotioSoft on 2019/12/01.
//

#include "TitleMenu.hpp"
#include <rs-citymap.h>
#include <ctime>

namespace {
String localSaveTime(int64_t seconds) {
	if (seconds < 0) return U"不明";
	const std::time_t time = static_cast<std::time_t>(seconds);
	std::tm local{};
#ifdef _WIN32
	if (localtime_s(&local, &time) != 0) return U"不明";
#else
	if (!localtime_r(&time, &local)) return U"不明";
#endif
	char formatted[32]{};
	if (std::strftime(formatted, sizeof(formatted), "%Y/%m/%d %H:%M:%S", &local) == 0) {
		return U"不明";
	}
	return Unicode::FromUTF8(formatted);
}

bool selectAutosave(Font& font, String& filePath) {
	const String directory = Unicode::FromUTF8(std::string(rust::citymap::autosave_directory()));
	rust::Vec<rust::citymap::AutosaveEntry> files;
	int first = 0;
	Optional<int> scrollbarGrab;
#if SIV3D_PLATFORM(WEB)
	String selected;
	int request = specific::readAutosaveStorage(directory);
#else
	files = rust::citymap::autosave_files();
#endif
	String error;
	while (System::Update()) {
		font(U"オートセーブを復元").draw(20, 20, Palette::White);
#if SIV3D_PLATFORM(WEB)
		if (request != 0) {
			const int result = specific::pollAutosaveStorage(request);
			if (result == 0) {
				font(U"読み込み中…").draw(20, 105, Palette::White);
				continue;
			}
			request = 0;
			if (result < 0) {
				error = U"ブラウザの保存データを読み込めませんでした。";
				selected.clear();
			} else if (!selected.isEmpty()) {
				filePath = directory + U"/" + selected;
				return true;
			} else {
				files = rust::citymap::autosave_files();
			}
		}
#endif
		if (SimpleGUI::Button(U"戻る", Vec2(20, 58))) return false;
		if (!error.isEmpty()) font(error).draw(20, 101, Palette::Orange);
		else if (files.empty()) font(U"オートセーブがありません。").draw(20, 101, Palette::White);

		constexpr int rowHeight = 88;
		constexpr int listTop = 130;
		const int pageSize = Max(1, (Scene::Height() - listTop - 16) / rowHeight);
		const int maxFirst = Max(0, static_cast<int>(files.size()) - pageSize);
		const Rect listArea(20, listTop, Max(1, Scene::Width() - 40), pageSize * rowHeight);
		const bool scrollable = maxFirst > 0;
		first = Clamp(first, 0, maxFirst);
		if (scrollable && listArea.mouseOver() && Mouse::Wheel() != 0) {
			first = Clamp(first + (Mouse::Wheel() < 0 ? 1 : -1), 0, maxFirst);
		}

		if (!scrollable || !MouseL.pressed()) scrollbarGrab.reset();
		if (scrollable) {
			const Rect track(listArea.rightX() - 12, listTop, 12, listArea.h);
			const int thumbHeight = Max(24, track.h * pageSize / static_cast<int>(files.size()));
			const int travel = track.h - thumbHeight;
			const auto thumbTop = [&] { return track.y + static_cast<int>(std::round(double(travel) * first / maxFirst)); };
			if (track.leftClicked()) {
				const Rect thumb(track.x, thumbTop(), track.w, thumbHeight);
				scrollbarGrab = thumb.mouseOver() ? Cursor::Pos().y - thumb.y : thumbHeight / 2;
			}
			if (scrollbarGrab) {
				const double fraction = Clamp(double(Cursor::Pos().y - track.y - *scrollbarGrab) / travel, 0.0, 1.0);
				first = static_cast<int>(std::round(fraction * maxFirst));
			}
			track.rounded(4).draw(Color(65));
			Rect(track.x, thumbTop(), track.w, thumbHeight).rounded(4).draw(Color(scrollbarGrab ? 175 : 135));
		}

		const int buttonWidth = Max(1, listArea.w - (scrollable ? 22 : 0));
		for (int i = first; i - first < pageSize && static_cast<size_t>(i) < files.size(); ++i) {
			const auto& entry = files[i];
			const String name = Unicode::FromUTF8(std::string(entry.filename));
			const String gameTime = entry.game_time.empty() ? U"不明" : Unicode::FromUTF8(std::string(entry.game_time));
			const int y = listTop + rowHeight * (i - first);
			font(U"ゲーム日時  {}"_fmt(gameTime)).draw(28, y + 38, Palette::White);
			font(U"更新日時  {}"_fmt(localSaveTime(entry.modified_unix_seconds))).draw(28, y + 58, Palette::Silver);
			const size_t separator = std::u32string_view(name.data(), name.size()).rfind(U"--");
			constexpr size_t prefixSize = StringView(U"都市_").size();
			const String label = name.substr(prefixSize, separator - prefixSize)
				+ U" (" + name.substr(separator + 2, 8) + U")";
			if (SimpleGUI::Button(label, Vec2(20, y), buttonWidth, !scrollbarGrab)) {
#if SIV3D_PLATFORM(WEB)
				selected = name;
				request = specific::readAutosaveStorage(directory, selected);
				error.clear();
				break;
#else
				filePath = directory + U"/" + name;
				return true;
#endif
			}
		}

	}
	return false;
}
}

pair<bool, GeneralSetting> titleMenu(ImagesStruct& images, Font& font16, String& filePath, bool& createMap, bool& restoreAutosave, String& cityName, Size& mapSize) {
	Scene::SetBackground(Color(50, 50, 50));
	
	ImageStruct* logo = &images.images["title_menu"]["logo"];
	
	// ボタンの宣言
	Button load_map_button(IconFont::Floppy, 50, 50, PositionStruct{3, 3}, U"読み込み", font16);			// 読み込み
	Button new_map_button(IconFont::Plus, 50, 50, PositionStruct{3, 3}, U"新しいマップ", font16);			// 新しいマップ
	Button new_addon_button(IconFont::Compass, 50, 50, PositionStruct{3, 3}, U"アドオンを作成する", font16);	// 新しいアドオン
	Button setting_button(IconFont::Setting, 32, 32, PositionStruct{0, 0}, U"設定", font16);				// 設定画面へ
	Button restore_autosave_button(IconFont::History, 32, 32, PositionStruct{0, 0}, U"オートセーブを復元", font16);
	Button developer_screen_button(IconFont::User, 32, 32, PositionStruct{0, 0}, U"開発者画面", font16);				// 開発者画面へ
	
	// 設定画面の宣言
	GeneralSetting general_setting;
	
	Color color_white = Color(Palette::White);

	// カーソル変更用の変数
	// ライブラリ側のWindows版でウィンドウのリサイズ後にカーソルがもとに戻らないバグに対する応急措置
	Vec2 before_cursor_pos = Cursor::Pos();
	bool changed_cursor_style = true;
	
	while (System::Update()) {
		// ウィンドウ内にカーソルが戻ったときに一度隠したカーソルをもとに戻す（Windowsのみ）
		if (OS == "Windows" && changed_cursor_style) {
			specific::changeCursor();
		}

		logo->texture.draw(Scene::Width()/2-logo->texture.width()/2, Scene::Height()/2-logo->texture.height()*1.75);
		
		UnitaryTools::cMes(font16, U"ver.{} (r{})"_fmt(VERSION, RELEASE_NUMBER), PositionStruct{0, Scene::Height()/2-(int)(logo->texture.height()*1.75)+150}, Size{Scene::Width(), 20}, color_white);
		
		load_map_button.put(PositionStruct{Scene::Width()/2-75-50, Scene::Height()*3/5});
		new_map_button.put(PositionStruct{Scene::Width()/2-25, Scene::Height()*3/5});
		new_addon_button.put(PositionStruct{Scene::Width()/2+75, Scene::Height()*3/5});
		
		const bool developerMode = general_setting.isDeveloperMode();
		constexpr int iconSize = 32;
		constexpr int iconSpacing = 64;
		const int lowerRowY = Scene::Height() * 3 / 4;
		const int firstIconX = (Scene::Width() - iconSize - iconSpacing * (developerMode ? 2 : 1)) / 2;
		setting_button.put(PositionStruct{firstIconX, lowerRowY});
		restore_autosave_button.put(PositionStruct{firstIconX + iconSpacing, lowerRowY});
		if (developerMode) {
			developer_screen_button.put(PositionStruct{firstIconX + iconSpacing * 2, lowerRowY});
		}

		if (restore_autosave_button.push()) {
			restore_autosave_button.release();
			if (selectAutosave(font16, filePath)) {
				restoreAutosave = true;
				System::Update();
				loadingScreen(font16);
				return { true, general_setting };
			}
		}

		if (load_map_button.push()) {
			// ファイル選択ダイアログ
			String filePathTemp;
			if (specific::openSaveData(filePathTemp)) {
				filePath = filePathTemp;
				
				System::Update();
				loadingScreen(font16);
				return pair<bool, GeneralSetting>(true, general_setting);
			}
			/*
			if (OS == "Linux" || const auto open = Dialog::OpenFile(ff, specific::SaveDataFilePath)) {
				if (OS == "Linux") {
					filePath = U"./data/maps/Sample_City.cbd.cbj";
				}
				else {
					//filePath = open.value();
				}
				
				b = System::Update();
				loadingScreen(font16);
				return pair<bool, GeneralSetting>(true, general_setting);
			}*/
		}
		if (new_map_button.push()) {
			new_map_button.release();
			TextEditState nameInput;
			TextEditState widthInput;
			TextEditState heightInput;
			nameInput.text = U"新しい都市";
			widthInput.text = U"100";
			heightInput.text = U"100";
			String error;
			while (System::Update()) {
				const int left = Scene::Width() / 2 - 220;
				font16(U"新しいマップ").draw(left, 80, Palette::White);
				font16(U"都市名").draw(left, 140, Palette::White);
				SimpleGUI::TextBox(nameInput, Vec2(left, 170), 440);
				font16(U"幅（1～500）").draw(left, 230, Palette::White);
				SimpleGUI::TextBox(widthInput, Vec2(left, 260), 200);
				font16(U"高さ（1～500）").draw(left + 240, 230, Palette::White);
				SimpleGUI::TextBox(heightInput, Vec2(left + 240, 260), 200);
				font16(error).draw(left, 315, Palette::Orange);
				if (SimpleGUI::Button(U"作成", Vec2(left, 370), 200)) {
					const auto width = ParseOpt<int>(widthInput.text);
					const auto height = ParseOpt<int>(heightInput.text);
					if (nameInput.text.isEmpty() || !width || !height || *width < 1 || *width > 500 || *height < 1 || *height > 500) {
						error = U"都市名と1～500のサイズを入力してください。";
						continue;
					}
#if SIV3D_PLATFORM(WEB)
					filePath = U"/tmp/New_City.cbj";
					cityName = nameInput.text;
					mapSize = Size(*width, *height);
					createMap = true;
					return pair<bool, GeneralSetting>(true, general_setting);
#else
					Array<FileFilter> filters = { { U"セーブデータ", { U"cbj" } } };
					if (const auto selected = Dialog::SaveFile(filters, specific::SaveDataFilePath)) {
						filePath = selected.value();
						cityName = nameInput.text;
						mapSize = Size(*width, *height);
						createMap = true;
						return pair<bool, GeneralSetting>(true, general_setting);
					}
#endif
				}
				if (SimpleGUI::Button(U"戻る", Vec2(left + 240, 370), 200)) break;
			}
		}
		if (new_addon_button.push()) {
			new_addon_button.release();
			AddonMaker addonMaker;
			addonMaker.sMenu(font16);
		}
		if (setting_button.push()) {
			setting_button.release();
			general_setting.screen(font16);
		}
		if (developer_screen_button.push()) {
			developerScreen();
		}
		
		System::Sleep(50);

		// ウィンドウ内にカーソルが戻ったときに矢印カーソルに戻すために一度カーソルを隠す（Windowsのみ）
		if (OS == "Windows") {
			changed_cursor_style = specific::isCursorEntered(before_cursor_pos);
		}
	}
	
	return pair<bool, GeneralSetting>(false, general_setting);
}

void developerScreen() {
	// カーソル変更用の変数
	// ライブラリ側のWindows版でウィンドウのリサイズ後にカーソルがもとに戻らないバグに対する応急措置
	Vec2 before_cursor_pos = Cursor::Pos();
	bool changed_cursor_style = true;

	while (System::Update()) {
		// ウィンドウ内にカーソルが戻ったときに一度隠したカーソルをもとに戻す（Windowsのみ）
		if (OS == "Windows" && changed_cursor_style) {
			specific::changeCursor();
		}

		// ウィンドウ内にカーソルが戻ったときに矢印カーソルに戻すために一度カーソルを隠す（Windowsのみ）
		if (OS == "Windows") {
			changed_cursor_style = specific::isCursorEntered(before_cursor_pos);
		}
	}
}

bool loadingScreen(Font& font16) {
	font16(U"Loading...").draw(Scene::Width()/2-35, Scene::Height()/2-8, Color(Palette::White));
	return System::Update();
}
