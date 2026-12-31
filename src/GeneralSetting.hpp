//
//  GeneralSetting.hpp
//  Cities-Box
//
//  Created by YotioSoft on 2021/03/20.
//

#ifndef GeneralSetting_hpp
#define GeneralSetting_hpp

#include "AbstractSetting.hpp"
#include <array>
#include <functional>

class CityMap;
class Sound;

class GeneralSetting : public AbstractSetting {
public:
	// 設定画面
	void screen(Font& font16) override;
	void cityScreen(std::array<Font, 3>& fonts, CityMap& map, Sound& bgm,
		const std::function<void(bool applied, bool darkOnNightPreview)>& drawGame);
	static std::array<Font, 3> displayFonts();
	
	// 開発者モードの取得
	bool isDeveloperMode();
	
	// 保存
	void save() override;
	
private:
	void show(Font& font16, std::array<Font, 3>* fonts, CityMap* map, Sound* bgm,
		const std::function<void(bool applied, bool darkOnNightPreview)>& drawGame);
	bool m_developer_mode = false;
};

#endif /* GeneralSetting_hpp */
