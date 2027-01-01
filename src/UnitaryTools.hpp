//
//  UnitaryTools.hpp
//  Cities Box
//
//  Created by YotioSoft on 2019/11/27.
//

#ifndef OtherFunctions_hpp
#define OtherFunctions_hpp

#pragma once

#include "Header.hpp"

namespace UnitaryTools {
	Array<string> splitUTF8(string str, string separator);
	Array<String> split(String str, String separator);

	void cMes(Font& font, String str, PositionStruct topLeft, PositionStruct bottomRight, Color& color);
	void cMes(Font& font, String str, PositionStruct topLeft, Size size, Color& color);

	PositionStruct getStringTopLeft(Font& font, String str, PositionStruct topLeft, PositionStruct bottomRight);
	PositionStruct getStringTopLeft(Font& font, String str, PositionStruct topLeft, Size size);

	void saveTextFile(string filePath, string str);
	void addTextFile(string filePath, string str);
	void saveTextFile(string filePath, Array<string> strV);
	void saveTextFile(string filePath, Array<FileStruct> fs);
	void saveTextFile(string filePath, FileStruct fs);

	void debugInit();
	void showErrorMessage(const String& title, const String& detail);
	void debugLog(String str);
	void debugLog(String func_name, String str);
	void debugLog(String func_name, CoordinateStruct coordinate, String str);
	void debugLog(String func_name, DirectionID::Type direction_id);
	void debugLog(String func_name, TypeID::Type type_id);
	void debugLog(String func_name, CoordinateStruct coordinate, DirectionID::Type direction_id);
	void debugLog(String func_name, CoordinateStruct coordinate, TypeID::Type type_id);

	string replaceString(string beforeStr, string searchStr, string afterStr);

	RCOIFP::Type getRCOIFP(int number);
	School::Type getSchool(int number);

	string stringXOR(const std::string &data, const std::string &key);

	TypeID::Type typeNameToTypeID(String type_name);
	String typeIDToTypeName(TypeID::Type type_id);
	DirectionID::Type directionNameToDirectionID(String direction_name);
	String directionIDToDirectionName(DirectionID::Type direction_id);
	Array<DirectionID::Type> directionNameToDirectionID(Array<String> direction_name);

	DirectionID::Type getDirectionIDfromDifference(CoordinateStruct arg_before, CoordinateStruct arg_after, bool is_road);

	Array<CoordinateStruct> getCoordinateByDirectionID(CoordinateStruct from, DirectionID::Type direction_id);

	Array<DirectionID::Type> splitDirections(DirectionID::Type direction_id);

	DirectionID::Type addDirectionID(DirectionID::Type direction_id1, DirectionID::Type direction_id2);
	DirectionID::Type subDirectionID(DirectionID::Type direction_id1, DirectionID::Type direction_id2);

	CategoryID::Type categoryNameToCategoryID(String category_name);

	LayerType::Type timeToLayerType(TimeStruct time);

	LayerType::Type layerNameToLayerType(String layer_name);
	String layerTypeToLayerName(LayerType::Type layer_type);

	RateID::Type rateNameToRateID(String rate_name);
	String rateIDToRateName(RateID::Type rate_id);

	Color nightShading(LayerType::Type layerType);
	Color applyNightShading(Color color, Color shade);

	void setAlphaColor(Image& imageTemp, Color transparentRGB);

	Array<String> getStrArrayFromJsonArray(JSON json_array);
	Array<int> getIntArrayFromJsonArray(JSON json_array);
	bool getBoolFromJson(JSON json);
	Array<int> getIntArrayFromJson(JSON json);
	Array<String> getStrArrayFromJson(JSON json);
}

#endif /* UnitaryTools_hpp */
