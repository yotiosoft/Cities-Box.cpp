//
//  GeneralSetting.cpp
//  Cities-Box
//
//  Created by YotioSoft on 2021/03/20.
//

#include "GeneralSetting.hpp"
#include "CityMap.hpp"
#include "Sound.hpp"

namespace {
	// IDs are saved across versions and platforms.
	struct FontChoice {
		int id;
		String label;
		FilePath regular;
		FilePath bold;
	};

	Array<FontChoice> fontChoices() {
		const FilePath dir = specific::getFontsDir();
		Array<FontChoice> choices{
			{0, U"Noto Sans CJK JP（既定）", dir + U"/NotoSansCJKjp/NotoSansCJKjp-Regular.otf",
				dir + U"/NotoSansCJKjp/NotoSansCJKjp-Bold.otf"}
		};
#if SIV3D_PLATFORM(WINDOWS)
		const FilePath windowsFonts = FileSystem::GetFolderPath(SpecialFolder::SystemFonts);
		choices << FontChoice{1, U"Yu Gothic", windowsFonts + U"/YuGothR.ttc", {}};
		choices << FontChoice{2, U"Meiryo", windowsFonts + U"/meiryo.ttc", {}};
#elif SIV3D_PLATFORM(MACOS)
		choices << FontChoice{3, U"ヒラギノ角ゴ", U"/System/Library/Fonts/ヒラギノ角ゴシック W3.ttc", {}};
#elif SIV3D_PLATFORM(LINUX)
		choices << FontChoice{4, U"Noto Serif CJK JP", U"/usr/share/fonts/opentype/noto/NotoSerifCJK-Regular.ttc", {}};
		choices << FontChoice{5, U"MigMix 1P", U"/usr/share/fonts/truetype/migmix/migmix-1p-regular.ttf", {}};
		choices << FontChoice{6, U"ロゴたいぷゴシック", U"./example/font/LogoTypeGothic/LogoTypeGothic.otf", {}};
#elif SIV3D_PLATFORM(WEB)
		choices << FontChoice{6, U"ロゴたいぷゴシック", U"/fonts/LogoTypeGothic/LogoTypeGothic.otf", {}};
#endif
		choices.remove_if([](const FontChoice& choice) {
			if (choice.id == 0) return false;
			if (!FileSystem::IsFile(choice.regular)) return true;
			const Font font(UIConfig::FontLarge, choice.regular);
			return font.isEmpty() || !font.hasGlyph(U'都') || !font.hasGlyph(U'あ');
		});
		return choices;
	}

	const FontChoice& activeFont(const Array<FontChoice>& choices, int id) {
		const auto found = std::find_if(choices.begin(), choices.end(),
			[id](const auto& choice) { return choice.id == id; });
		return found == choices.end() ? choices.front() : *found;
	}

	Font loadFont(int size, const FontChoice& choice, const FontChoice& fallback, bool bold = false) {
		const auto open = [size, bold](const FontChoice& selected) {
			return Font(size, bold && !selected.bold.isEmpty() ? selected.bold : selected.regular);
		};
		Font font = open(choice);
		if (!font && choice.id != fallback.id) font = open(fallback);
		if (!font) font = Font(size, Typeface::CJK_Regular_JP);
		if (!font) font = Font(size);
		return font;
	}

	String fromRust(const rust::String& text) {
		return Unicode::FromUTF8(std::string(text));
	}

	void drawNameField(TextEditState& input, const Point position, int width) {
		const auto& font = SimpleGUI::GetFont();
		const String composing = input.active ? TextInput::GetEditingText() : String{};
		const double caret = font(input.text.substr(0, input.cursorPos) + composing).region().w;
		const double scroll = Max(0.0, caret + 24 - width);
		const double textWidth = font(input.text + composing).region().w;
		const auto region = SimpleGUI::TextBoxRegion(position, width);
		const Rect previousScissor = Graphics2D::GetScissorRect();
		const ScopedRenderStates2D clip(RasterizerState::SolidCullNoneScissor);
		Graphics2D::SetScissorRect(Rect(position, Size(width, static_cast<int>(std::ceil(region.h)))));
		SimpleGUI::TextBox(input, Vec2(position.x - scroll, position.y), Max(width + scroll, textWidth + 24));
		Graphics2D::SetScissorRect(previousScissor);
	}
}

std::array<Font, 3> GeneralSetting::displayFonts() {
	const auto choices = fontChoices();
	const auto& choice = activeFont(choices, rust::citymap::display_font());
	return {loadFont(UIConfig::FontLarge, choice, choices.front(), true),
		loadFont(UIConfig::FontMedium, choice, choices.front()),
		loadFont(UIConfig::FontSmall, choice, choices.front())};
}

void GeneralSetting::screen(Font& font16) {
	show(font16, nullptr, nullptr, nullptr, {});
}

void GeneralSetting::cityScreen(std::array<Font, 3>& fonts, CityMap& map, Sound& bgm,
	const std::function<void(bool applied, bool darkOnNightPreview)>& drawGame) {
	show(fonts[0], &fonts, &map, &bgm, drawGame);
}

void GeneralSetting::show(Font& font16, std::array<Font, 3>* fonts, CityMap* map, Sound* bgm,
	const std::function<void(bool applied, bool darkOnNightPreview)>& drawGame) {
	auto settings = map ? map->citySettings() : rust::citymap::CitySettings{};
	TextEditState cityName{fromRust(settings.city_name)};
	TextEditState mayorName{fromRust(settings.mayor_name)};
	bool monthlyAutosave = rust::citymap::monthly_autosave_enabled();
	bool bgmEnabled = bgm && bgm->isBGMEnabled();
	String cityStatus;
	String displayError;
	String autosaveError;
	const auto choices = fontChoices();
	int fontId = rust::citymap::display_font();
	bool redrawMap = false;
	const Font titleFont = loadFont(UIConfig::FontMedium, choices.front(), choices.front());

	Vec2 beforeCursor = Cursor::Pos();
	bool changedCursorStyle = true;
	while (System::Update()) {
		if (OS == "Windows" && changedCursorStyle) specific::changeCursor();
		if (drawGame) drawGame(redrawMap, settings.dark_on_night);
		redrawMap = false;

		const int width = Min(Scene::Width(), 490);
		const int left = (Scene::Width() - width) / 2;
		const int top = map ? Clamp(Scene::Height() - 430, 40, 108) : 20;
		const int x = left + 16;
		const int fieldX = x + 73;
		const int fieldWidth = Max(100, width - 106);
		Rect(left, top, width, map ? 414 : 236).draw(Color(26, 35, 44, 250)).drawFrame(1, Color(75, 95, 105));
		font16(map ? U"都市設定" : U"設定").draw(x, top + 9);
		if (SimpleGUI::Button(map ? U"閉じる" : U"戻る", Vec2(left + width - 110, top + 6), 94)
			|| (KeyEscape.down() && TextInput::GetEditingText().isEmpty())) {
			return;
		}

		int displayTop = top + 52;
		if (map) {
			titleFont(U"都市名").draw(x, top + 62);
			titleFont(U"市長名").draw(x, top + 101);
			drawNameField(cityName, Point(fieldX, top + 52), fieldWidth);
			drawNameField(mayorName, Point(fieldX, top + 91), fieldWidth);
			SimpleGUI::CheckBox(settings.change_weather, U"天候の変化", Vec2(x, top + 129));
			if (SimpleGUI::CheckBox(settings.dark_on_night, U"夜間は暗くする", Vec2(x + 185, top + 129))) {
				const auto time = map->getSimulationSnapshot().time;
				const auto layer = UnitaryTools::timeToLayerType(time);
				const bool lowLight = UnitaryTools::nightShading(layer).a != 0;
				cityStatus = lowLight ? U"プレビュー中。「適用」で確定します。"
					: U"夜間に効果が出ます。「適用」で確定します。";
			}
			if (SimpleGUI::Button(U"適用", Vec2(x, top + 169), 94)) {
				settings.city_name = rust::String(cityName.text.toUTF8());
				settings.mayor_name = rust::String(mayorName.text.toUTF8());
				cityStatus = map->updateCitySettings(settings);
				if (cityStatus.isEmpty()) {
					settings = map->citySettings();
					cityName = TextEditState{fromRust(settings.city_name)};
					mayorName = TextEditState{fromRust(settings.mayor_name)};
					cityStatus = U"都市設定を適用しました";
					redrawMap = true;
				}
			}
			titleFont(cityStatus).draw(x, top + 205, Palette::White);
			displayTop = top + 233;
		}

		font16(U"表示設定").draw(x, displayTop);
		const auto& selectedFont = activeFont(choices, fontId);
		font16(selectedFont.label).draw(x, displayTop + 38);
		if (SimpleGUI::Button(U"次のフォント", Vec2(left + width - 172, displayTop + 31), 156, choices.size() > 1)) {
			const size_t next = (&selectedFont - choices.data() + 1) % choices.size();
			const auto& choice = choices[next];
			if (rust::citymap::set_display_font(choice.id)) {
				fontId = choice.id;
				font16 = loadFont(UIConfig::FontLarge, choice, choices.front(), true);
				if (fonts) {
					(*fonts)[1] = loadFont(UIConfig::FontMedium, choice, choices.front());
					(*fonts)[2] = loadFont(UIConfig::FontSmall, choice, choices.front());
				}
				displayError.clear();
			}
			else {
				displayError = U"フォント設定を保存できませんでした。";
			}
		}
		titleFont(displayError).draw(x, displayTop + 67, Palette::Orange);

		const int optionsY = displayTop + 88;
		if (SimpleGUI::CheckBox(monthlyAutosave, U"月次オートセーブ", Vec2(x, optionsY))) {
			autosaveError = fromRust(rust::citymap::set_monthly_autosave_enabled(monthlyAutosave));
			if (!autosaveError.isEmpty()) monthlyAutosave = !monthlyAutosave;
		}
		if (bgm && SimpleGUI::CheckBox(bgmEnabled, U"BGM", Vec2(x + 240, optionsY))) {
			bgm->setBGMEnabled(bgmEnabled);
		}
		if (!map) SimpleGUI::CheckBox(m_developer_mode, U"開発者設定", Vec2(x + 240, optionsY));
		titleFont(autosaveError).draw(x, optionsY + 36, Palette::Orange);

		if (OS == "Windows") changedCursorStyle = specific::isCursorEntered(beforeCursor);
	}
}

bool GeneralSetting::isDeveloperMode() {
	return m_developer_mode;
}

void GeneralSetting::save() {
}
