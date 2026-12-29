//
//  GeneralSetting.cpp
//  Cities-Box
//
//  Created by YotioSoft on 2021/03/20.
//

#include "GeneralSetting.hpp"
#include <rs-citymap.h>

void GeneralSetting::screen(Font& font16) {
	bool monthlyAutosave = rust::citymap::monthly_autosave_enabled();
	String autosaveError;
	Button return_button(IconFont::LeftWithCircle, 30, 30, PositionStruct{0, 0});

	// カーソル変更用の変数
	// ライブラリ側のWindows版でウィンドウのリサイズ後にカーソルがもとに戻らないバグに対する応急措置
	Vec2 before_cursor_pos = Cursor::Pos();
	bool changed_cursor_style = true;
	
	while (System::Update()) {
		// ウィンドウ内にカーソルが戻ったときに一度隠したカーソルをもとに戻す（Windowsのみ）
		if (OS == "Windows" && changed_cursor_style) {
			specific::changeCursor();
		}

		Rect(0, 0, Scene::Size().x/5, Scene::Size().y).draw(Color(40, 40, 40));
		font16(U"設定").draw(60, 23, Palette::White);
		
		// メニューボタンの設置
		return_button.put(PositionStruct{20, 20});				// 戻る
		font16(U"開発者設定").draw(20, 80, Palette::White);		// 開発者設定
		
		// 画面本体
		int leftmost = Scene::Size().x/5 + 20;
		SimpleGUI::CheckBox(m_developer_mode, U"", Vec2(leftmost, 30));
		if (SimpleGUI::CheckBox(monthlyAutosave, U"月次オートセーブ", Vec2(leftmost, 80))) {
			const auto error = rust::citymap::set_monthly_autosave_enabled(monthlyAutosave);
			autosaveError = Unicode::FromUTF8(std::string(error));
			if (!error.empty()) monthlyAutosave = !monthlyAutosave;
		}
		font16(autosaveError).draw(leftmost, 125, Palette::Orange);
		
		// 戻るボタンの処理
		if (return_button.push()) {
			return_button.release();
			return;
		}

		// ウィンドウ内にカーソルが戻ったときに矢印カーソルに戻すために一度カーソルを隠す（Windowsのみ）
		if (OS == "Windows") {
			changed_cursor_style = specific::isCursorEntered(before_cursor_pos);
		}
	}
}

bool GeneralSetting::isDeveloperMode() {
	return m_developer_mode;
}

void GeneralSetting::save() {
	
}
