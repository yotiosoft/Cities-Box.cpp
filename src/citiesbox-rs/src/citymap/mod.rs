mod autosave;
mod build;
mod connectable;
mod models;
mod network;
mod persistence;
mod rates;
mod state;
mod tile_statistics;
mod zoning;

use crate::simulation::{SimulationState, tile_happiness};
use autosave::{
    autosave_directory, autosave_files, display_font, monthly_autosave_enabled, set_display_font,
    set_monthly_autosave_enabled,
};
use build::plan_build;
use models::{RustObject, RustTile};
use persistence::SaveDataJson;
use std::collections::HashMap;
use tile_statistics::noise_band;

#[cxx::bridge(namespace = "rust::citymap")]
pub(crate) mod ffi {
    // Rust側の構造体をC++に見せる
    struct RawTileData {
        residents: i32,
        workers_commercial: i32,
        workers_office: i32,
        workers_industrial: i32,
        workers_farm: i32,
        workers_public: i32,
        students: i32,
    }

    #[derive(Debug)]
    enum ConnectableConnectionStatus {
        Apply = 0,
        AlreadyConnected = 1,
        InvalidDirection = 2,
    }

    struct ConnectableConnectionRequest {
        from_x: i32,
        from_y: i32,
        to_x: i32,
        to_y: i32,
        current_direction: i32,
        current_type: i32,
        allow_diagonal: bool,
        from_here: bool,
        connection_slot_occupied: bool,
        force_type: bool,
        forced_type: i32,
    }

    struct ConnectableConnectionDecision {
        status: ConnectableConnectionStatus,
        relative_direction: i32,
        updated_direction: i32,
        updated_type: i32,
    }

    struct ConnectableRemovalDecision {
        updated_direction: i32,
        updated_type: i32,
        isolated: bool,
    }

    struct ConnectableNetworkNode {
        object_id: i32,
        x: i32,
        y: i32,
        connectable_kind: i32,
        direction_id: i32,
        category_ids: Vec<i32>,
        under_construction: bool,
    }

    struct ConnectableNetworkEdge {
        from_object_id: i32,
        to_object_id: i32,
        from_direction: i32,
        to_direction: i32,
    }

    struct ConnectableNetworkAnalysis {
        component_count: i32,
        component_ids: Vec<i32>,
        isolated_object_ids: Vec<i32>,
        unfinished_isolated_object_ids: Vec<i32>,
        duplicate_object_ids: Vec<i32>,
        invalid_edge_indices: Vec<i32>,
    }

    // C++ 側の構造体を定義（POD: Plain Old Data として）
    #[derive(Clone)]
    struct TimeStruct {
        year: i32,
        month: i32,
        date: i32,
        hour: i32,
        minutes: i32,
    }

    #[derive(Clone)]
    struct RCOIFstruct {
        residential: f64,
        commercial: f64,
        office: f64,
        industrial: f64,
        farm: f64,
    }

    #[repr(u8)]
    enum SimulationSpeed {
        Slow = 1,
        Normal = 4,
        Fast = 8,
        VeryFast = 12,
        Maximum = 40,
    }

    #[repr(u8)]
    #[derive(Debug, PartialEq, Eq)]
    enum Weather {
        Sunny,
        Rain,
        Snow,
    }

    struct CitySettings {
        city_name: String,
        mayor_name: String,
        change_weather: bool,
        dark_on_night: bool,
    }

    #[derive(Clone)]
    struct SimulationSnapshot {
        paused: bool,
        speed: SimulationSpeed,
        time: TimeStruct,
        population: i32,
        money: i32,
        temperature: i32,
        weather: Weather,
        demand: RCOIFstruct,
        budget_police: i32,
        budget_fire: i32,
        budget_post: i32,
        budget_education: i32,
        tax_residential: f64,
        tax_commercial: f64,
        tax_office: f64,
        tax_industrial: f64,
        tax_farm: f64,
    }

    struct BudgetSettings {
        police: i32,
        fire: i32,
        post: i32,
        education: i32,
    }

    struct TaxSettings {
        residential: f64,
        commercial: f64,
        office: f64,
        industrial: f64,
        farm: f64,
    }

    struct ResidentialTileState {
        x: i32,
        y: i32,
        residents: i32,
        maximum_capacity: i32,
        ages: Vec<i32>,
        genders: Vec<String>,
        work_place_kinds: Vec<i32>,
        work_place_serial_numbers: Vec<i32>,
        school_kinds: Vec<i32>,
        school_serial_numbers: Vec<i32>,
    }

    struct WorkPlaceTileState {
        x: i32,
        y: i32,
        kind: i32,
        serial_number: i32,
        maximum_capacity: i32,
        workers: i32,
    }

    struct SchoolTileState {
        x: i32,
        y: i32,
        kind: i32,
        serial_number: i32,
        maximum_capacity: i32,
        students: i32,
    }

    struct DemandTileState {
        land_price: i32,
        crime_rate: i32,
        education_rate: i32,
        noise_rate: i32,
    }

    #[derive(Clone)]
    struct TileRateState {
        x: i32,
        y: i32,
        land_price: i32,
        crime_rate: i32,
        education_rate: i32,
        noise_rate: i32,
        happiness_rate: i32,
    }

    struct RateEffect {
        rate_kind: i32,
        influence: i32,
        range: i32,
        origin_x: i32,
        origin_y: i32,
        will_be_deleted: bool,
    }

    struct SpecialDemandState {
        residential: i32,
        commercial: i32,
        office: i32,
        industrial: i32,
        farm: i32,
    }

    struct SimulationObjectState {
        object_id: i32,
        category_ids: Vec<i32>,
        monthly_maintenance_police: i64,
        monthly_maintenance_fire: i64,
        monthly_maintenance_post: i64,
        monthly_maintenance_education: i64,
        has_monthly_maintenance_police: bool,
        has_monthly_maintenance_fire: bool,
        has_monthly_maintenance_post: bool,
        has_monthly_maintenance_education: bool,
    }

    struct SimulationUpdate {
        consumed_minutes: i32,
        snapshot: SimulationSnapshot,
        residential_tiles: Vec<ResidentialTileState>,
        work_place_tiles: Vec<WorkPlaceTileState>,
        school_tiles: Vec<SchoolTileState>,
        zone_buildings: Vec<ZoneBuilding>,
    }

    struct LoadedObjectData {
        id: i32,
        addon_name: String,
        original_name: String,
        type_name: String,
        direction_name: String,
        origin_x: i32,
        origin_y: i32,
        visible: bool,
    }

    struct LoadedTileObjectData {
        object_id: i32,
        relative_x: i32,
        relative_y: i32,
    }

    struct LoadedRateData {
        name: String,
        value: i32,
    }

    struct LoadedWorkPlaceData {
        kind: i32,
        serial_number: i32,
    }

    struct LoadedSchoolData {
        kind: i32,
        serial_number: i32,
    }

    struct LoadedTileData {
        residents: i32,
        workers_commercial: i32,
        workers_office: i32,
        workers_industrial: i32,
        workers_farm: i32,
        workers_public: i32,
        students: i32,
        reservation: i32,
        original_name: String,
        ages: Vec<i32>,
        genders: Vec<String>,
        objects: Vec<LoadedTileObjectData>,
        rates: Vec<LoadedRateData>,
        work_places: Vec<LoadedWorkPlaceData>,
        schools: Vec<LoadedSchoolData>,
    }

    struct LoadedCityData {
        addon_set_name: String,
        map_width: i32,
        map_height: i32,
        objects: Vec<LoadedObjectData>,
        tiles: Vec<LoadedTileData>,
    }

    struct LoadCityResult {
        success: bool,
        error_message: String,
        city: LoadedCityData,
    }

    #[derive(Clone)]
    struct BuildTile {
        x: i32,
        y: i32,
        has_road: bool,
        has_structure: bool,
        has_connectable: bool,
        has_nonconnectable_structure: bool,
    }

    #[derive(Clone)]
    struct BuildOption {
        direction: i32,
        width: i32,
        height: i32,
        available: bool,
    }

    #[derive(Clone)]
    struct BuildRequest {
        x: i32,
        y: i32,
        map_width: i32,
        map_height: i32,
        connectable: bool,
        put_type: bool,
        crossable: bool,
        selected_direction: i32, // -1 selects the first valid direction.
        build_limit: u32,
        live_object_ids: Vec<i32>,
        tiles: Vec<BuildTile>,
        options: Vec<BuildOption>,
    }

    #[derive(Clone, Copy, Debug, Default)]
    struct BuildPlacement {
        direction: i32,
        x: i32,
        y: i32,
        width: i32,
        height: i32,
        facing_x: i32,
        facing_y: i32,
    }

    struct BuildDecision {
        allowed: bool,
        placement: BuildPlacement,
        candidates: Vec<BuildPlacement>,
        error_code: i32,
        error_message: String,
    }

    // Codes 0–5 are reserved for the original RCOIFP save format.
    #[repr(i32)]
    enum ZoneKind {
        None = -1,
        LowResidential = 0,
        LowCommercial = 1,
        Office = 2,
        Industrial = 3,
        Farm = 4,
        HighResidential = 6,
        HighCommercial = 7,
    }

    #[derive(Debug, PartialEq, Eq)]
    enum DistrictKind {
        None,
        Residential,
        Commercial,
        Office,
        Industrial,
        Farm,
        Public,
    }

    #[derive(Debug, PartialEq, Eq)]
    enum NoiseBand {
        AtMostMinus50,
        Minus49ToMinus1,
        Zero,
        OneTo30,
        From31To60,
        AtLeast61,
    }

    struct ZoneAddon {
        addon_id: String,
        categories: Vec<i32>,
        options: Vec<BuildOption>,
        build_limit: u32,
        live_object_ids: Vec<i32>,
    }

    #[derive(Default)]
    struct ZoningInputs {
        last_object_id: i32,
        tiles: Vec<BuildTile>,
        addons: Vec<ZoneAddon>,
    }

    struct ZoneBuilding {
        object_id: i32,
        addon_id: String,
        direction: i32,
        x: i32,
        y: i32,
        width: i32,
        height: i32,
    }

    #[derive(Clone, Copy, Debug, PartialEq, Eq)]
    struct CityStatistics {
        population: i32,
        male_population: i32,
        female_population: i32,
        money: i32,
        approval: i32,
        commercial_workers: i64,
        office_workers: i64,
        industrial_workers: i64,
        farm_workers: i64,
    }

    #[derive(Clone, Copy, Debug, PartialEq, Eq)]
    struct MonthlyCityRecord {
        year: i32,
        month: i32,
        statistics: CityStatistics,
    }

    struct CityInformation {
        city_name: String,
        mayor_name: String,
        statistics: CityStatistics,
        public_workers: i64,
    }

    struct AutosaveEntry {
        filename: String,
        game_time: String,
        modified_unix_seconds: i64,
    }

    extern "Rust" {
        type RustCityMap;
        fn zone_at(&self, x: i32, y: i32) -> ZoneKind;
        fn district_at(&self, x: i32, y: i32, object_categories: &[u64]) -> DistrictKind;
        fn noise_band(noise_rate: i32) -> NoiseBand;
        fn tile_happiness(tile: &DemandTileState) -> i32;
        fn set_zone(&mut self, tile: BuildTile, zone: ZoneKind) -> bool;
        fn will_run_zoning(&self, minutes_delta: i32) -> bool;

        fn new_city_map() -> Box<RustCityMap>;
        fn plan_build(request: BuildRequest) -> BuildDecision;

        // 生ポインタやOpenSiv3D型を含まない接続状態の純粋計算
        fn plan_connectable_connection(
            request: ConnectableConnectionRequest,
        ) -> ConnectableConnectionDecision;
        fn plan_connectable_removal(
            current_direction: i32,
            removed_direction: i32,
        ) -> ConnectableRemovalDecision;
        fn connectable_categories_can_connect(left: &[i32], right: &[i32]) -> bool;
        fn connectable_categories_match(left: &[i32], right: &[i32], hint: i32) -> bool;
        fn connectable_crossing_type(first: i32, second: i32) -> i32;
        fn analyze_connectable_network(
            nodes: Vec<ConnectableNetworkNode>,
            edges: Vec<ConnectableNetworkEdge>,
        ) -> ConnectableNetworkAnalysis;
        fn rebuild_connectable_network(
            &mut self,
            nodes: Vec<ConnectableNetworkNode>,
        ) -> ConnectableNetworkAnalysis;
        fn upsert_connectable_node(&mut self, node: ConnectableNetworkNode);
        fn connect_connectable_nodes(&mut self, edge: ConnectableNetworkEdge) -> bool;
        fn remove_connectable_node(&mut self, object_id: i32) -> bool;
        fn take_unfinished_isolated_connectable_ids(&mut self) -> Vec<i32>;

        // セーブデータを一括で読み込み、C++側の構築成功後にRust状態へ反映する
        fn load_city_map(&mut self, path: String) -> LoadCityResult;
        fn commit_loaded_city_map(&mut self) -> bool;
        fn monthly_autosave_enabled() -> bool;
        fn display_font() -> i32;
        fn set_display_font(value: i32) -> bool;
        fn set_monthly_autosave_enabled(enabled: bool) -> String;
        fn autosave_directory() -> String;
        fn autosave_files() -> Vec<AutosaveEntry>;
        fn use_monthly_autosave(&mut self, enabled: bool);
        fn simulation_step_minutes(&self, minutes: i32) -> i32;
        fn autosave_pending(&self) -> bool;
        fn finish_monthly_autosave(&mut self, sync_error: String);
        fn take_autosave_status(&mut self) -> String;

        // オブジェクトの登録
        fn clear_objects(&mut self);
        fn add_object(
            &mut self,
            id: i32,
            addon_en: String,
            orig_name: String,
            type_id: String,
            dir_id: String,
            x: i32,
            y: i32,
            visible: bool,
        );

        // タイルデータの詳細設定
        fn set_tile_basic(
            &mut self,
            x: i32,
            y: i32,
            residents: i32,
            students: i32,
            orig_name: String,
        );
        fn add_tile_object_ref(
            &mut self,
            x: i32,
            y: i32,
            obj_id: i32,
            rel_x: i32,
            rel_y: i32,
            visible: bool,
        );
        fn set_tile_stats(&mut self, x: i32, y: i32, ages: Vec<i32>, genders: Vec<String>);
        fn add_tile_rate(&mut self, x: i32, y: i32, key: String, value: i32);
        fn update_rates(
            &mut self,
            width: i32,
            height: i32,
            tiles: Vec<TileRateState>,
            effects: Vec<RateEffect>,
        ) -> Vec<TileRateState>;
        fn add_tile_work_place(&mut self, x: i32, y: i32, kind: i32, serial_number: i32);
        fn add_tile_school(&mut self, x: i32, y: i32, kind: i32, serial_number: i32);

        // シミュレーション状態の取得と更新
        fn simulation_snapshot(&self) -> SimulationSnapshot;
        fn city_settings(&self) -> CitySettings;
        fn update_city_settings(&mut self, settings: CitySettings) -> String;
        fn consume_elapsed_time(&mut self, elapsed_ns: u64) -> i32;
        fn toggle_simulation_pause(&mut self);
        fn cycle_simulation_speed(&mut self);
        fn city_information(
            &self,
            residential_tiles: &[ResidentialTileState],
            work_place_tiles: &[WorkPlaceTileState],
            demand_tiles: &[DemandTileState],
        ) -> CityInformation;
        fn monthly_history_revision(&self) -> u64;
        fn monthly_history(&self) -> Vec<MonthlyCityRecord>;
        fn set_finance_settings(
            &mut self,
            budget: BudgetSettings,
            tax: TaxSettings,
        ) -> SimulationSnapshot;
        fn charge_construction_cost(&mut self);
        fn will_run_daily_update(&self, minutes_delta: i32) -> bool;
        #[allow(clippy::too_many_arguments)]
        fn update_world(
            &mut self,
            minutes_delta: i32,
            residential_tiles: Vec<ResidentialTileState>,
            work_place_tiles: Vec<WorkPlaceTileState>,
            school_tiles: Vec<SchoolTileState>,
            demand_tiles: Vec<DemandTileState>,
            special_demand: SpecialDemandState,
            simulation_objects: Vec<SimulationObjectState>,
            zoning: ZoningInputs,
        ) -> SimulationUpdate;

        // 基本情報の同期用
        fn set_save_version(&mut self, version: i32);
        fn set_new_city_metadata(&mut self, city_name: String, addon_set_name: String);

        // スライス（配列の参照）として一括で受け取る
        fn bulk_set_tiles(&mut self, data: &[RawTileData], width: i32, height: i32);
        // 保存まで実行
        fn save_to_file(&self, path: String) -> bool;
        fn save_to_file_with_error(&self, path: String) -> String;
    }
}

fn analyze_connectable_network(
    nodes: Vec<ffi::ConnectableNetworkNode>,
    edges: Vec<ffi::ConnectableNetworkEdge>,
) -> ffi::ConnectableNetworkAnalysis {
    network::analyze(nodes, edges)
}

fn plan_connectable_connection(
    request: ffi::ConnectableConnectionRequest,
) -> ffi::ConnectableConnectionDecision {
    let decision = connectable::plan_connection(connectable::ConnectionRequest {
        from: connectable::Coordinate {
            x: request.from_x,
            y: request.from_y,
        },
        to: connectable::Coordinate {
            x: request.to_x,
            y: request.to_y,
        },
        current_direction: request.current_direction,
        current_type: request.current_type,
        allow_diagonal: request.allow_diagonal,
        from_here: request.from_here,
        connection_slot_occupied: request.connection_slot_occupied,
        forced_type: request.force_type.then_some(request.forced_type),
    });
    ffi::ConnectableConnectionDecision {
        status: match decision.status {
            connectable::ConnectionStatus::Apply => ffi::ConnectableConnectionStatus::Apply,
            connectable::ConnectionStatus::AlreadyConnected => {
                ffi::ConnectableConnectionStatus::AlreadyConnected
            }
            connectable::ConnectionStatus::InvalidDirection => {
                ffi::ConnectableConnectionStatus::InvalidDirection
            }
        },
        relative_direction: decision.relative_direction,
        updated_direction: decision.updated_direction,
        updated_type: decision.updated_type,
    }
}

fn plan_connectable_removal(
    current_direction: i32,
    removed_direction: i32,
) -> ffi::ConnectableRemovalDecision {
    let decision = connectable::plan_removal(current_direction, removed_direction);
    ffi::ConnectableRemovalDecision {
        updated_direction: decision.updated_direction,
        updated_type: decision.updated_type,
        isolated: decision.isolated,
    }
}

fn connectable_categories_can_connect(left: &[i32], right: &[i32]) -> bool {
    connectable::categories_can_connect(left, right)
}

fn connectable_categories_match(left: &[i32], right: &[i32], hint: i32) -> bool {
    connectable::categories_match(left, right, hint)
}

fn connectable_crossing_type(first: i32, second: i32) -> i32 {
    connectable::crossing_type(first, second)
}

pub(crate) struct RustCityMap {
    // OpenSiv3Dに依存しない都市状態。simulation.rs はこの値だけを更新し、
    // 保存用のタイル・オブジェクト写像を参照しない。
    pub(crate) simulation: SimulationState,

    // 都市の基本情報
    version: i32,
    addon_set_name: String,
    pub(crate) city_name: String,
    pub(crate) mayor_name: String,
    // 設定
    pub(crate) change_weather: bool,
    dark_on_night: bool,

    // マップ形状
    map_size: [i32; 2], // [width, height]

    // オブジェクト管理 (m_objects)
    objects: HashMap<i32, RustObject>, // Key : ObjectID

    // タイルデータ
    tiles: Vec<Vec<RustTile>>,

    pending_load: Option<SaveDataJson>,
    city_id: String,
    autosave: autosave::MonthlyAutosave,

    // 保存形式とは独立した、実行中の接続ネットワーク状態
    connectable_network: network::ConnectableNetwork,
}

fn new_city_map() -> Box<RustCityMap> {
    Box::new(RustCityMap {
        // --- 基本メタデータ ---
        version: 142,
        addon_set_name: String::new(),
        city_name: String::from("New City"),
        mayor_name: String::from("Mayor"),
        simulation: SimulationState::new(),

        // --- 設定フラグ ---
        change_weather: true,
        dark_on_night: true,

        // --- マップ形状 (初期値は 0, 0 または最小サイズ) ---
        map_size: [0, 0],

        // --- オブジェクト・タイル管理 (最初は空) ---
        objects: HashMap::new(),
        tiles: Vec::new(),
        pending_load: None,
        city_id: autosave::new_city_id(),
        autosave: Default::default(),
        connectable_network: network::ConnectableNetwork::default(),
    })
}

impl RustCityMap {
    fn rebuild_connectable_network(
        &mut self,
        nodes: Vec<ffi::ConnectableNetworkNode>,
    ) -> ffi::ConnectableNetworkAnalysis {
        self.connectable_network.rebuild(nodes)
    }

    fn upsert_connectable_node(&mut self, node: ffi::ConnectableNetworkNode) {
        self.connectable_network.upsert_node(node);
    }

    fn connect_connectable_nodes(&mut self, edge: ffi::ConnectableNetworkEdge) -> bool {
        self.connectable_network.connect(edge)
    }

    fn remove_connectable_node(&mut self, object_id: i32) -> bool {
        self.connectable_network.remove_node(object_id)
    }

    fn take_unfinished_isolated_connectable_ids(&mut self) -> Vec<i32> {
        self.connectable_network
            .take_unfinished_isolated_object_ids()
    }
}

#[cfg(test)]
mod tests;
