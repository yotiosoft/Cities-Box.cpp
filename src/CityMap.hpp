//
//  CityMap.hpp
//  Cities Box
//
//  Created by YotioSoft on 2019/11/27.
//

#pragma once

#ifndef CityMap_hpp
#define CityMap_hpp

#include <Specific.hpp>
#include "CBAddon.hpp"
#include "UnitaryTools.hpp"
#include "Tile.hpp"
#include "NormalObject.hpp"
#include "ConnectableObject.hpp"
#include <rs-citymap.h>

enum class StatisticsView {
    None,
    District,
    LandPrice,
    Crime,
    Education,
    Happiness,
    Noise,
};

class CityMap {
public:
	struct BuildingOverview {
		int objectID = -1;
		String name;
		String type;
		String headcountLabel;
		int headcount = 0;
		map<RateID::Type, EffectStruct> effects;
	};
	bool getBuildingOverview(CoordinateStruct coordinate, BuildingOverview& overview);
	bool renameBuilding(int objectID, const String& name);
	// コンストラクタ
	CityMap()
		: m_rust_core(rust::citymap::new_city_map()) // Rust側のオブジェクトを初期化
	{}

	// マップの読み込み
	bool load(String loadMapFilePath, bool restoreAutosave = false);
	bool create(String mapFilePath, String cityName, Size mapSize);
	const String& getLastLoadError() const { return m_last_load_error; }
	void useMonthlyAutosave(bool enabled) { m_rust_core->use_monthly_autosave(enabled); }
	String takeAutosaveStatus() { return Unicode::FromUTF8(std::string(m_rust_core->take_autosave_status())); }
	const String& getLastSaveError() const { return m_last_save_error; }
	const String& getLastBuildError() const { return m_last_build_error; }
	const String& getMapFilePath() const { return m_map_file_path; }
	
	// カテゴリに当てはまるアドオンの一覧を返す
	Array<CBAddon*> getFitAddons(Array<CategoryID::Type> selectedCategories);
	
	// アドオンリストを返す
	map<String, CBAddon*> getAllAddons();
	
	// 読込中画面
	void loadingScreen();
	
	// マップの描画
	void draw(CameraStruct camera, CursorStruct& cursor, Optional<bool> nightPreview = none);
	
	// Addon構造体の取得
	Array<CBAddon> getAddon(CoordinateStruct coordinate);
	
	// マップサイズの取得
	Size getMapSize();
	
	// いずれかのアドオンがカテゴリに含まれているか
	bool hasCategory(CategoryID::Type searchCategory, CoordinateStruct coordinate);
	
	// アドオンを更新
	void update(CoordinateStruct position, ObjectStruct* object_struct, Array<CoordinateStruct>& needUpdate);
    
    // アドオンを設置
    bool build(CursorStruct cursor, CursorStruct before_cursor, CBAddon* selectedAddon, bool needToBreak,
        DirectionID::Type direction = DirectionID::Disabled);
    rust::citymap::BuildDecision previewBuilding(CoordinateStruct coordinate, CBAddon* addon,
        DirectionID::Type direction);
    void drawBuildingPreview(CameraStruct camera, CoordinateStruct anchor,
        const rust::citymap::BuildPlacement& placement);
    
    // アドオンを除去
    void breaking(CoordinateStruct coordinate, bool isTemporaryDelete, bool updateAroundTiles, bool deleteThis);
    
    // 建設状態のアップデート
    void breakUnconnectedRoads();
    
    // 座標から描画位置、描画位置から座標を取得
    Vec2 tileScreenCenter(CoordinateStruct coordinate, CameraStruct camera);
    CoordinateStruct positionToCoordinate(PositionStruct position, CameraStruct camera, bool clampToMap = true);
    PositionStruct coordinateToPosition(CoordinateStruct coordinate, CameraStruct camera);
	
	// レート表示モード
	void setStatisticsView(StatisticsView view);
	
	// マップ保存
	bool save(bool exportToBrowser = true);
	bool saveAs(String saveMapFilePath);
	
	// メモリ解放
	void freeMapAndAddons();
	
	// Rust側の都市状態を更新し、表示に必要な値を一括で取得する
	rust::citymap::CityInformation cityInformation();
	uint64_t monthlyHistoryRevision() const { return m_rust_core->monthly_history_revision(); }
	rust::Vec<rust::citymap::MonthlyCityRecord> monthlyHistory() const {
		return m_rust_core->monthly_history();
	}
	SimulationSnapshot updateWorld(uint64_t elapsedNs, bool& mapChanged);
	void toggleSimulationPause() { m_rust_core->toggle_simulation_pause(); }
	void cycleSimulationSpeed() { m_rust_core->cycle_simulation_speed(); }
	bool setZone(CoordinateStruct coordinate, rust::citymap::ZoneKind zone);
	static Color zoneColor(rust::citymap::ZoneKind zone);
	static Color districtColor(rust::citymap::DistrictKind district);
	static Color happinessColor(int happiness);
	static Color noiseColor(rust::citymap::NoiseBand band);
	SimulationSnapshot getSimulationSnapshot() {
		return m_rust_core->simulation_snapshot();
	}
	rust::citymap::CitySettings citySettings() const;
	String updateCitySettings(rust::citymap::CitySettings settings);
	SimulationSnapshot setFinanceSettings(BudgetSettings budget, TaxSettings tax);
	
private:
	void m_collect_simulation_tiles(
		rust::Vec<rust::citymap::ResidentialTileState>& residentialTiles,
		rust::Vec<rust::citymap::WorkPlaceTileState>& workPlaceTiles,
		rust::Vec<rust::citymap::DemandTileState>& demandTiles,
		rust::Vec<rust::citymap::SchoolTileState>* schoolTiles);
	/* プライベート関数 */
    bool m_is_there_crossable_object(CBAddon *addon, CoordinateStruct coordinate);
    
    // マップの読み込み
    bool m_load_CBJ(String loadMapFilePath);
    
    // アドオンの読み込み
    void m_load_addons(String addonSetName, map<String, CBAddon*>& destination);
    
    // 対象物の接続可能なタイプを取得
    CategoryID::Type m_get_connectable_CategoryID(CBAddon* addon);
    CategoryID::Type m_get_connectable_CategoryID_explicitly(CBAddon* addon);
    
    // 描画範囲を取得
    pair<CoordinateStruct, CoordinateStruct> m_get_draw_area(CameraStruct camera);
    
    // アドオンを設置
    bool m_build_connectable_type(CursorStruct cursor, CursorStruct before_cursor, CBAddon* selectedAddon, bool needToBreak);
    bool m_update_connection_type(CursorStruct cursor, CursorStruct before_cursor, CBAddon* selectedAddon, bool needToBreak);
    bool m_build_building(CoordinateStruct coordinate, CBAddon* addon, DirectionID::Type direction);
    rust::citymap::BuildDecision m_plan_build(CoordinateStruct coordinate, CBAddon* addon,
        bool connectable, TypeID::Type type, DirectionID::Type direction, bool crossable = false);
    rust::citymap::BuildTile m_build_tile(int x, int y);
    rust::citymap::ZoningInputs m_zoning_inputs();
    void m_place_building(int objectID, CBAddon* addon, TypeID::Type type, DirectionID::Type direction,
        CoordinateStruct origin, CoordinateStruct size);

    // 道路を接続
    void m_connect_objects(CoordinateStruct from, CoordinateStruct to, int object_id);
    void m_register_connectable_object(Object* object, bool under_construction);
    void m_rebuild_connectable_network();
    
    // 効果の指定
    void m_set_rate(Object* arg_object, CoordinateStruct arg_origin_coordinate, bool will_be_deleted);
    
    // アドオンを除去
    void m_break_only_category(CategoryID::Type category, CoordinateStruct coordinate, bool isTemporaryDelete, bool updateAroundTiles, bool deleteThis);
    void m_break_once(ObjectStruct &object_struct, CoordinateStruct coordinate, bool isTemporaryDelete, bool updateAroundTiles, bool deleteThis);
    
    // 道路の敷設の可否、TypeID, DirectionIDの設定
    TypeID::Type m_set_road_type(CoordinateStruct coordinate, CBAddon* addon);
    DirectionID::Type m_set_road_direction(CoordinateStruct coordinate, CBAddon* addon);
    
    // 建物の建設の可否、TypeID, DirectionIDの設定
    
    // アドオンの接続状態を更新
    Array<CoordinateStruct> m_update_connected_tiles(CoordinateStruct position);
    
    // 踏切を設置（道路と線路が交差していれば）
    bool m_put_train_crossing(CBAddon* addon, CoordinateStruct coordinate, TypeID::Type &type);
    
    // 橋を設置（道路/線路と水路が交差していれば）
    bool m_put_bridge(CBAddon* addon, CoordinateStruct coordinate, TypeID::Type &type);
    
	// 次のObjectID
	int m_get_next_objectID();
	
	// 芝生を置く
	void m_put_grass(CoordinateStruct arg_coordinate);
	
private:
	// Rust 側のコアロジック
	rust::Box<rust::citymap::RustCityMap> m_rust_core;

	/* プライベート変数 */
	Size m_map_size;
	
	Array<Array<Tile>> m_tiles;
	
	map<String, CBAddon*> m_addons;
	
	map<int, Object*> m_objects;
    map<String, Object*> m_common_objects;
	int m_max_object_id = 0;
	
	String m_map_file_path;
	String m_last_load_error;
	int m_update_world_step(int remaining, bool& mapChanged);
	bool m_sync_save_data(String& error);
	String m_last_save_error;
	String m_last_build_error;
	
	static rust::citymap::DemandTileState m_demand_tile(const Tile& tile);
	StatisticsView m_statistics_view = StatisticsView::None;
};

#endif /* CityMap_hpp */
