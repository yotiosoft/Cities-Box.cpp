//
//  CityMap_GetData.cpp
//  Cities-Box
//
//  Created by YotioSoft on 2021/08/26.
//

#include "CityMap.hpp"

namespace {
	static_assert(CategoryID::Connectable == 1);
	static_assert(CategoryID::Road == 2);
	static_assert(CategoryID::Railroad == 6);
	static_assert(CategoryID::Waterway == 9);
	static_assert(CategoryID::ObjectType == 16);
	static_assert(CategoryID::HighDensity == 17);
	static_assert(CategoryID::LowDensity == 18);
	static_assert(CategoryID::PutType == 36);
	static_assert(CategoryID::Tile == 37);
	static_assert(CategoryID::Residential == 19);
	static_assert(CategoryID::Commecial == 20);
	static_assert(CategoryID::Office == 21);
	static_assert(CategoryID::Industrial == 22);
	static_assert(CategoryID::Farm == 23);
	static_assert(CategoryID::Public == 24);
	static_assert(CategoryID::FireDepartment == 25);
	static_assert(CategoryID::Police == 26);
	static_assert(CategoryID::PostOffice == 27);
	static_assert(CategoryID::Education == 28);
}

rust::citymap::CitySettings CityMap::citySettings() const {
	return m_rust_core->city_settings();
}

String CityMap::updateCitySettings(rust::citymap::CitySettings settings) {
	return Unicode::FromUTF8(std::string(m_rust_core->update_city_settings(std::move(settings))));
}

SimulationSnapshot CityMap::setFinanceSettings(BudgetSettings budget, TaxSettings tax) {
	return m_rust_core->set_finance_settings(budget, tax);
}

rust::citymap::CityInformation CityMap::cityInformation() {
	rust::Vec<rust::citymap::ResidentialTileState> residentialTiles;
	rust::Vec<rust::citymap::WorkPlaceTileState> workPlaceTiles;
	rust::Vec<rust::citymap::DemandTileState> demandTiles;
	m_collect_simulation_tiles(residentialTiles, workPlaceTiles, demandTiles, nullptr);
	return m_rust_core->city_information(
		{residentialTiles.data(), residentialTiles.size()},
		{workPlaceTiles.data(), workPlaceTiles.size()},
		{demandTiles.data(), demandTiles.size()});
}

rust::citymap::DemandTileState CityMap::m_demand_tile(const Tile& tile) {
	return {
		tile.getRate(RateID::LandPrice),
		tile.getRate(RateID::CrimeRate),
		tile.getRate(RateID::EducationRate),
		tile.getRate(RateID::NoiseRate),
	};
}

void CityMap::m_collect_simulation_tiles(
	rust::Vec<rust::citymap::ResidentialTileState>& residentialTiles,
	rust::Vec<rust::citymap::WorkPlaceTileState>& workPlaceTiles,
	rust::Vec<rust::citymap::DemandTileState>& demandTiles,
	rust::Vec<rust::citymap::SchoolTileState>* schoolTiles) {
	demandTiles.reserve(static_cast<size_t>(m_map_size.x) * m_map_size.y);
	for (int y = 0; y < m_map_size.y; ++y) {
		for (int x = 0; x < m_map_size.x; ++x) {
			Tile& tile = m_tiles[y][x];
			demandTiles.push_back(m_demand_tile(tile));
			Object* residentialObject = tile.hasCategory(CategoryID::Residential);
			if (residentialObject != nullptr && residentialObject->getAddonP() != nullptr) {
				rust::citymap::ResidentialTileState state;
				state.x = x;
				state.y = y;
				state.residents = tile.residents;
				state.maximum_capacity = residentialObject->getAddonP()->getMaximumCapacity();
				for (const String& gender : tile.gender) {
					state.genders.push_back(gender.toUTF8());
				}
				if (schoolTiles) {
					for (const int age : tile.age) {
						state.ages.push_back(age);
					}
					for (const WorkPlaceStruct& workPlace : tile.workPlaces) {
						state.work_place_kinds.push_back(static_cast<int32_t>(workPlace.workPlace));
						state.work_place_serial_numbers.push_back(workPlace.workPlacesSerialNumber);
					}
					for (const SchoolStruct& school : tile.schools) {
						state.school_kinds.push_back(static_cast<int32_t>(school.school));
						state.school_serial_numbers.push_back(school.schoolSerialNumber);
					}
				}
				residentialTiles.push_back(std::move(state));
			}

			auto addWorkPlace = [&](CategoryID::Type category, RCOIFP::Type kind, int workers) {
				Object* object = tile.hasCategory(category);
				if (object == nullptr || object->getAddonP() == nullptr) {
					return false;
				}
				rust::citymap::WorkPlaceTileState state;
				state.x = x;
				state.y = y;
				state.kind = static_cast<int32_t>(kind);
				state.serial_number = object->getObjectID();
				state.maximum_capacity = object->getAddonP()->getMaximumCapacity();
				state.workers = workers;
				workPlaceTiles.push_back(std::move(state));
				return true;
			};
			if (!addWorkPlace(CategoryID::Commecial, RCOIFP::Commercial, tile.workers.commercial)
				&& !addWorkPlace(CategoryID::Office, RCOIFP::Office, tile.workers.office)
				&& !addWorkPlace(CategoryID::Industrial, RCOIFP::Industrial, tile.workers.industrial)
				&& !addWorkPlace(CategoryID::Farm, RCOIFP::Farm, tile.workers.farm)) {
				addWorkPlace(CategoryID::Public, RCOIFP::Public, tile.workers.publicFacility);
			}

			if (!schoolTiles) continue;
			auto addSchool = [&](CategoryID::Type category, School::Type kind) {
				Object* object = tile.hasCategory(category);
				if (object == nullptr || object->getAddonP() == nullptr) {
					return false;
				}
				rust::citymap::SchoolTileState state;
				state.x = x;
				state.y = y;
				state.kind = static_cast<int32_t>(kind);
				state.serial_number = object->getObjectID();
				state.maximum_capacity = object->getAddonP()->getMaximumCapacity();
				state.students = tile.students;
				schoolTiles->push_back(std::move(state));
				return true;
			};
			if (!addSchool(CategoryID::ElementarySchool, School::ElementarySchool)
				&& !addSchool(CategoryID::JuniorHighSchool, School::JuniorHighSchool)
				&& !addSchool(CategoryID::HighSchool, School::HighSchool)) {
				addSchool(CategoryID::University, School::University);
			}
		}
	}
}

SimulationSnapshot CityMap::updateWorld(uint64_t elapsedNs, bool& mapChanged) {
	int remaining = m_rust_core->consume_elapsed_time(elapsedNs);
	while (remaining > 0) {
		const int minutes = m_update_world_step(remaining, mapChanged);
		if (minutes <= 0) break;
		remaining -= minutes;
		if (m_rust_core->autosave_pending()) {
			String error;
			m_sync_save_data(error);
			m_rust_core->finish_monthly_autosave(error.toUTF8());
		}
	}
	return getSimulationSnapshot();
}

int CityMap::m_update_world_step(int remaining, bool& mapChanged) {
	const int minutesDelta = m_rust_core->simulation_step_minutes(remaining);
	if (minutesDelta <= 0) return 0;
	rust::Vec<rust::citymap::ResidentialTileState> residentialTiles;
	rust::Vec<rust::citymap::WorkPlaceTileState> workPlaceTiles;
	rust::Vec<rust::citymap::SchoolTileState> schoolTiles;
	rust::Vec<rust::citymap::DemandTileState> demandTiles;
	rust::Vec<rust::citymap::SimulationObjectState> simulationObjects;
	const bool runsDailyUpdate = m_rust_core->will_run_daily_update(minutesDelta);

	// 日付をまたぐ場合だけ、C++が所有する最新の住宅状態を値として渡す。
	if (runsDailyUpdate) {
		for (const auto& [objectID, object] : m_objects) {
			if (object == nullptr || object->isDeleted() || object->getAddonP() == nullptr) {
				continue;
			}

			rust::citymap::SimulationObjectState state;
			state.object_id = objectID;
			CBAddon* addon = object->getAddonP();
			for (const CategoryID::Type category : addon->getCategories()) {
				state.category_ids.push_back(static_cast<int32_t>(category));
			}
			state.monthly_maintenance_police = addon->getMonthlyMaintenancePolice();
			state.monthly_maintenance_fire = addon->getMonthlyMaintenanceFire();
			state.monthly_maintenance_post = addon->getMonthlyMaintenancePost();
			state.monthly_maintenance_education = addon->getMonthlyMaintenanceEducation();
			state.has_monthly_maintenance_police = addon->hasMonthlyMaintenancePolice();
			state.has_monthly_maintenance_fire = addon->hasMonthlyMaintenanceFire();
			state.has_monthly_maintenance_post = addon->hasMonthlyMaintenancePost();
			state.has_monthly_maintenance_education = addon->hasMonthlyMaintenanceEducation();
			simulationObjects.push_back(std::move(state));
		}

		m_collect_simulation_tiles(residentialTiles, workPlaceTiles, demandTiles, &schoolTiles);
	}

	auto update = m_rust_core->update_world(
		remaining,
		std::move(residentialTiles),
		std::move(workPlaceTiles),
		std::move(schoolTiles),
		std::move(demandTiles),
		rust::citymap::SpecialDemandState{},
		std::move(simulationObjects),
		m_rust_core->will_run_zoning(minutesDelta) ? m_zoning_inputs() : rust::citymap::ZoningInputs{}
	);
	for (const auto& state : update.residential_tiles) {
		if (state.x < 0 || state.y < 0 || state.x >= m_map_size.x || state.y >= m_map_size.y) {
			continue;
		}

		Tile& tile = m_tiles[state.y][state.x];
		tile.residents = state.residents;
		tile.age.clear();
		tile.gender.clear();
		for (const int age : state.ages) {
			tile.age << age;
		}
		for (const auto& gender : state.genders) {
			tile.gender << Unicode::FromUTF8(std::string(gender.data(), gender.size()));
		}
		tile.workPlaces.clear();
		const size_t workPlaceCount = Min(state.work_place_kinds.size(), state.work_place_serial_numbers.size());
		for (size_t i = 0; i < workPlaceCount; ++i) {
			tile.workPlaces << WorkPlaceStruct{
				UnitaryTools::getRCOIFP(state.work_place_kinds[i]),
				state.work_place_serial_numbers[i]
			};
		}
		tile.schools.clear();
		const size_t schoolCount = Min(state.school_kinds.size(), state.school_serial_numbers.size());
		for (size_t i = 0; i < schoolCount; ++i) {
			tile.schools << SchoolStruct{
				UnitaryTools::getSchool(state.school_kinds[i]),
				state.school_serial_numbers[i]
			};
		}

		if (runsDailyUpdate) {
			auto workKindName = [](int32_t kind) {
				switch (UnitaryTools::getRCOIFP(kind)) {
				case RCOIFP::Commercial: return U"commercial";
				case RCOIFP::Office: return U"office";
				case RCOIFP::Industrial: return U"industrial";
				case RCOIFP::Farm: return U"farm";
				case RCOIFP::Public: return U"public";
				default: return U"unknown";
				}
			};
			auto schoolKindName = [](int32_t kind) {
				switch (UnitaryTools::getSchool(kind)) {
				case School::ElementarySchool: return U"elementary";
				case School::JuniorHighSchool: return U"junior-high";
				case School::HighSchool: return U"high-school";
				case School::University: return U"university";
				default: return U"unknown";
				}
			};
			String destinations;
			for (size_t i = 0; i < workPlaceCount; ++i) {
				if (!destinations.isEmpty()) {
					destinations += U", ";
				}
				destinations += U"{}#{}"_fmt(workKindName(state.work_place_kinds[i]), state.work_place_serial_numbers[i]);
			}
			String schools;
			for (size_t i = 0; i < schoolCount; ++i) {
				if (!schools.isEmpty()) {
					schools += U", ";
				}
				schools += U"{}#{}"_fmt(schoolKindName(state.school_kinds[i]), state.school_serial_numbers[i]);
			}
			UnitaryTools::debugLog(
				U"employment",
				CoordinateStruct{ state.x, state.y },
				U"residents={}, workers={}, workplaces=[{}], students={}, schools=[{}]"_fmt(
					state.residents, workPlaceCount, destinations, schoolCount, schools
				)
			);
		}
	}

	for (const auto& state : update.work_place_tiles) {
		if (state.x < 0 || state.y < 0 || state.x >= m_map_size.x || state.y >= m_map_size.y) {
			continue;
		}
		Tile& tile = m_tiles[state.y][state.x];
		switch (UnitaryTools::getRCOIFP(state.kind)) {
		case RCOIFP::Commercial: tile.workers.commercial = state.workers; break;
		case RCOIFP::Office: tile.workers.office = state.workers; break;
		case RCOIFP::Industrial: tile.workers.industrial = state.workers; break;
		case RCOIFP::Farm: tile.workers.farm = state.workers; break;
		case RCOIFP::Public: tile.workers.publicFacility = state.workers; break;
		default: break;
		}
	}

	for (const auto& state : update.school_tiles) {
		if (state.x >= 0 && state.y >= 0 && state.x < m_map_size.x && state.y < m_map_size.y) {
			m_tiles[state.y][state.x].students = state.students;
		}
	}

	for (const auto& building : update.zone_buildings) {
		const auto id = Unicode::FromUTF8(std::string(building.addon_id.data(), building.addon_id.size()));
		m_place_building(building.object_id, m_addons.at(id), TypeID::Normal,
			static_cast<DirectionID::Type>(building.direction), {building.x, building.y},
			{building.width, building.height});
		m_max_object_id = building.object_id;
		mapChanged = true;
	}

	return update.consumed_minutes;
}

Array<CBAddon> CityMap::getAddon(CoordinateStruct coordinate) {
	Array<CBAddon> retAddons;

	for (int i = 0; i < (int)m_tiles[coordinate.y][coordinate.x].addons.size(); i++) {
		retAddons << *(m_tiles[coordinate.y][coordinate.x].addons[i]);
	}

	return retAddons;
}

bool CityMap::getBuildingOverview(CoordinateStruct coordinate, BuildingOverview& overview) {
	if (coordinate.x < 0 || coordinate.y < 0 || coordinate.x >= m_map_size.x || coordinate.y >= m_map_size.y) return false;
	Tile& tile = m_tiles[coordinate.y][coordinate.x];
	for (Object* object : tile.getObjectsP(CategoryID::ObjectType)) {
		if (object == nullptr || object->isDeleted() || object->getAddonP() == nullptr) continue;
		CBAddon* addon = object->getAddonP();
		overview.objectID = object->getObjectID();
		overview.name = object->getOriginalName().isEmpty() ? addon->getName(NameMode::Japanese) : object->getOriginalName();
		overview.type = addon->getName(NameMode::Japanese);
		overview.headcountLabel.clear();
		overview.headcount = 0;
		const auto setHeadcount = [&](const String& label, int count) {
			overview.headcountLabel = label;
			overview.headcount = count;
		};
		if (addon->isInCategories(CategoryID::Residential)) {
			setHeadcount(U"人口", tile.residents);
		}
		else if (addon->isInCategories(CategoryID::ElementarySchool)
			|| addon->isInCategories(CategoryID::JuniorHighSchool)
			|| addon->isInCategories(CategoryID::HighSchool)
			|| addon->isInCategories(CategoryID::University)) {
			setHeadcount(U"在籍者数", tile.students);
		}
		else if (addon->isInCategories(CategoryID::Commecial)) {
			setHeadcount(U"労働者数", tile.workers.commercial);
		}
		else if (addon->isInCategories(CategoryID::Office)) {
			setHeadcount(U"労働者数", tile.workers.office);
		}
		else if (addon->isInCategories(CategoryID::Industrial)) {
			setHeadcount(U"労働者数", tile.workers.industrial);
		}
		else if (addon->isInCategories(CategoryID::Farm)) {
			setHeadcount(U"労働者数", tile.workers.farm);
		}
		else if (addon->isInCategories(CategoryID::Public)) {
			setHeadcount(U"労働者数", tile.workers.publicFacility);
		}
		overview.effects = addon->getEffects();
		return true;
	}
	return false;
}

bool CityMap::renameBuilding(int objectID, const String& name) {
	auto it = m_objects.find(objectID);
	if (it == m_objects.end() || it->second == nullptr || it->second->isDeleted() || name.isEmpty()) return false;
	it->second->setOriginalName(name);
	return true;
}

Size CityMap::getMapSize() {
	return m_map_size;
}

CategoryID::Type CityMap::m_get_connectable_CategoryID(CBAddon* addon) {
	// 対象物のカテゴリを取得
	CategoryID::Type object_category = CategoryID::Disabled;
	
	Array<CategoryID::Type> object_categories = addon->getCategories();
	bool isConnectable = false;
	for (auto object_category_single : object_categories) {
		if (object_category_single == CategoryID::Connectable) {
			isConnectable = true;
		}
		
		if (object_category_single == CategoryID::Road || 
			object_category_single == CategoryID::Train ||
			object_category_single == CategoryID::Waterway || 
			object_category_single == CategoryID::Airport) {
			
			object_category = object_category_single;
			break;
		}
	}
	
	if (!isConnectable) {
		return CategoryID::Disabled;
	}
	
	return object_category;
}

CategoryID::Type CityMap::m_get_connectable_CategoryID_explicitly(CBAddon* addon) {
	// 対象物のカテゴリを取得
	CategoryID::Type object_category = CategoryID::Disabled;
	
	Array<CategoryID::Type> object_categories = addon->getCategories();
	bool isConnectable = false;
	for (auto object_category_single : object_categories) {
		if (object_category_single == CategoryID::Connectable) {
			isConnectable = true;
		}
		
		if (object_category_single == CategoryID::Road ||
			object_category_single == CategoryID::Railroad ||
			object_category_single == CategoryID::Station ||
			object_category_single == CategoryID::Waterway ||
			object_category_single == CategoryID::Taxiway ||
			object_category_single == CategoryID::Runway) {
			
			object_category = object_category_single;
			break;
		}
	}
	
	if (!isConnectable) {
		return CategoryID::Disabled;
	}
	
	return object_category;
}

Array<CBAddon*> CityMap::getFitAddons(Array<CategoryID::Type> selectedCategories) {
	Array<CBAddon*> retAddons;

	for (auto addon = m_addons.begin(); addon != m_addons.end(); addon++) {

		Array<CategoryID::Type> anAddonCategories = addon->second->getCategories();
		vector<bool> fit = vector<bool>(selectedCategories.size(), false);

		for (auto categoryName = anAddonCategories.begin(); categoryName != anAddonCategories.end(); categoryName++) {
			for (int i = 0; i < (int)selectedCategories.size(); i++) {
				if (selectedCategories[i] == *categoryName) {
					fit[i] = true;
					break;
				}
			}
		}

		bool fitted = true;
		for (int i = 0; i < (int)fit.size(); i++) {
			if (!fit[i]) {
				fitted = false;
			}
		}
		if (fitted) {
			retAddons << addon->second;
		}
	}

	return retAddons;
}

map<String, CBAddon*> CityMap::getAllAddons() {
	return m_addons;
}

// いずれかのアドオンがカテゴリに含まれているか
bool CityMap::hasCategory(CategoryID::Type searchCategory, CoordinateStruct coordinate) {
	Tile* currentTile = &m_tiles[coordinate.y][coordinate.x];

	for (int i = 0; i < (int)currentTile->addons.size(); i++) {
		if (currentTile->addons[i]->isInCategories(searchCategory)) {
			return true;
		}
	}

	return false;
}

int CityMap::m_get_next_objectID() {
	m_max_object_id++;
	int next_objectID = m_max_object_id;
	return next_objectID;
}
