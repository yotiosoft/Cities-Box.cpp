//
//  AddonType.cpp
//  Cities-Box
//
//  Created by YotioSoft on 2021/02/28.
//

#include "AddonType.hpp"

AddonType::AddonType() {
}

AddonType::AddonType(TypeID::Type arg_type_ID) {
	m_type_id = arg_type_ID;
}

void AddonType::draw(TimeStruct time, DirectionID::Type direction_id, PositionStruct position, RelativeCoordinateStruct coordinate, Color add_color, bool darkOnNight) {
	position = getPosition(direction_id, position, m_directions[direction_id].requiredTiles, coordinate);
	
	unsigned short int topLeftX = m_directions[direction_id].topLeft.x;
	topLeftX += CHIP_SIZE/2 * coordinate.relative.x + CHIP_SIZE/2 * (m_directions[direction_id].requiredTiles.y - 1 - coordinate.relative.y);
	
	unsigned short int topLeftY = m_directions[direction_id].topLeft.y;
	//topLeftY += CHIP_SIZE/2 * coordinate.relative.y;
	
	unsigned short int sizeWidth = m_directions[direction_id].size.x;
	sizeWidth = CHIP_SIZE;
	
	unsigned short int sizeHeight = m_directions[direction_id].size.y;
	
	//position.x -= CHIP_SIZE/2 * coordinate.relative.x;
	//position.y -= CHIP_SIZE/4 * coordinate.relative.y;
	
	// オブジェクトの描画
	if (add_color.a > 0) {
		getTexture(time, darkOnNight)(topLeftX, topLeftY, sizeWidth, sizeHeight).draw(position.x, position.y, add_color);
	}
	else {
		getTexture(time, darkOnNight)(topLeftX, topLeftY, sizeWidth, sizeHeight).draw(position.x, position.y);
	}
}

PositionStruct AddonType::getPosition(DirectionID::Type directionID, PositionStruct position, Size useTiles, RelativeCoordinateStruct tilesCount) {
	position.y = position.y + CHIP_SIZE/2 - m_directions[directionID].size.y + CHIP_SIZE/4 * (max(1, useTiles.x) - 1 - tilesCount.relative.x);
	if (useTiles.y > 1) {
		position.y += CHIP_SIZE*1/4 * (1 - tilesCount.relative.y);
	}
	
	return position;
}

Texture AddonType::getTexture(TimeStruct time, bool darkOnNight) {
	const auto timeLayer = UnitaryTools::timeToLayerType(time);
	const auto layer = m_layer_exists_list[timeLayer] ? timeLayer : m_get_default_layer(timeLayer);
	const bool useFullLayer = darkOnNight || m_get_default_layer(layer) == LayerType::Normal;
	if (m_texture.isEmpty() || m_before_layer_type != layer || m_before_full_layer != useFullLayer) {
		m_before_layer_type = layer;
		m_before_full_layer = useFullLayer;
		m_texture = Texture(useFullLayer ? m_images.at(layer) : m_compose_layers(layer, false));
	}
	return m_texture;
}

void AddonType::setLayers(Array<AddonLayer> layers) {
	m_layers = layers;
	m_texture = Texture{};
	
	// 各LayerType独自のレイヤの有無を確認
	for (int i=0; i<LAYER_TYPES; i++) {
		// デフォルトレイヤ（Normal, Evening, Night）は必ず存在するものとする
		if (AllLayerTypes[i] % 10 == 0) {
			m_layer_exists_list[AllLayerTypes[i]] = true;
			continue;
		}
		
		m_layer_exists_list[AllLayerTypes[i]] = false;
		for(auto iter = begin(m_layers); iter != end(m_layers); ++iter) {
			auto& layer = *iter;
			
			if (layer.isExists(AllLayerTypes[i])) {
				m_layer_exists_list[AllLayerTypes[i]] = true;
				break;
			}
		}
	}
	
	// m_imagesの作成
	m_make_all_textures();
}

Array<AddonLayer>& AddonType::getLayers() {
	return m_layers;
}

int AddonType::countLayers() {
	return (int)m_layers.size();
}

void AddonType::addAddonDirectionStruct(AddonDirectionStruct arg_direction_struct) {
	m_directions[arg_direction_struct.directionID] = arg_direction_struct;
	m_addon_direction_ids << arg_direction_struct.directionID;
}

AddonDirectionStruct AddonType::getDirectionStruct(DirectionID::Type direction_id) {
	return m_directions[direction_id];
}

map<DirectionID::Type, AddonDirectionStruct> AddonType::getDirectionStructs() {
	return m_directions;
}

DirectionID::Type AddonType::getDirectionID(int num) {
	return m_addon_direction_ids[num];
}

Array<DirectionID::Type> AddonType::getDirectionIDs() {
	return m_addon_direction_ids;
}

void AddonType::m_make_all_textures() {
	for (int i=0; i<LAYER_TYPES; i++) {
		// 独自レイヤが存在しない場合は作成を省く（デフォルトレイヤで対応する）
		if (!m_layer_exists_list[AllLayerTypes[i]]) {
			continue;
		}
		
		m_images[AllLayerTypes[i]] = m_compose_layers(AllLayerTypes[i], true);
	}
}

bool AddonType::m_is_there(DirectionID::Type direction_id) {
	if (m_directions.count(direction_id) == 0) {
		return false;
	}
	
	return true;
}

Image AddonType::m_compose_layers(LayerType::Type layerType, bool darkOnNight) {
	Image result(m_layers.front().getImage().size(), Color{0, 0});
	const Color shade = UnitaryTools::nightShading(layerType);
	const bool shadeBase = darkOnNight && shade.a != 0;
	Grid<uint8> emissive;
	if (shadeBase) emissive.resize(result.size(), 0);

	for (auto& layer : m_layers) {
		if (!layer.isEnable(layerType)) continue;

		const bool lighting = shade.a != 0 && !layer.isEnable(LayerType::Normal);
		const Image image = layer.getImage();
		for (int y = 0; y < image.height(); ++y) {
			for (int x = 0; x < image.width(); ++x) {
				const Color pixel = image[y][x];
				if (pixel.a == 0) continue;

				Color& base = result[y][x];
				// Night images can contain dark replacement pixels as well as lights.
				const bool glows = lighting && (base.a == 0
					|| pixel.grayscale0_255() > base.grayscale0_255());
				if (!darkOnNight && lighting && !glows) continue;
				base = pixel;
				if (shadeBase) emissive[y][x] = glows;
			}
		}
	}

	if (shadeBase) {
		for (int y = 0; y < result.height(); ++y) {
			for (int x = 0; x < result.width(); ++x) {
				Color& pixel = result[y][x];
				if (pixel.a && !emissive[y][x]) {
					pixel = UnitaryTools::applyNightShading(pixel, shade);
				}
			}
		}
	}
	return result;
}

LayerType::Type AddonType::m_get_default_layer(LayerType::Type layer_type) {
	return (LayerType::Type)(layer_type / 10 * 10);
}
