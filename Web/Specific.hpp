//
//  Specific.hpp
//  Cities Box
//
//  注 : これはLinux向けです
//
//  Created by YotioSoft on 2021/04/03.
//

#ifndef Specific_h
#define Specific_h

#include <unistd.h>
#include <dirent.h>
#include <random>
#include <iostream>
#include <filesystem>

#include <UnitaryTools.hpp>

/* OS依存の定数など */
#define LINE_FEED_CODE			0		// 改行コードに用いる文字数
inline constexpr std::string_view OS = "Linux";	// OS

namespace specific {
	Array<FileStruct> getAllFilesName(string folderPath, string extension);

	void chdir(string dir);
	void moveToCurrentDir();
	String getFontsDir();

	bool isCursorEntered(Vec2 before_cursor_pos);
	void changeCursor();
	bool isTouchInput();
	Point mapEdgeTouchDirection(int mapBottom, const Rect& popup, const Rect& timeControls);

	bool openSaveData(String& file_path);
	bool selectSaveDataDestination(String& file_path, const String& suggested_file_name);
	bool exportSaveData(const String& file_path);
	int readAutosaveStorage(const String& directory, const String& filename = U"");
	int pollAutosaveStorage(int ticket);
	
	const String SaveDataFilePath = U"./data/maps/";
}

#endif /* Specific_h */
