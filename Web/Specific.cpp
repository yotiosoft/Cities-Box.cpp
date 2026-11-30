//
//  Specific.cpp
//  Cities Box
//
//  注 : これはLinux向けです
//
//  Created by YotioSoft on 2021/04/03.
//

#include "Specific.hpp"
#include <emscripten.h>

EM_JS(int, citiesBoxMapEdgeTouchDirection, (int sceneWidth, int mapBottom,
	double sceneOriginX, double sceneOriginY, double sceneUnitsPerPixel,
	int popupX, int popupY, int popupWidth, int popupHeight), {
	if (!Module.citiesBoxMapEdgeTouch) {
		const canvas = Module["canvas"];
		let updateDirection;
		let touchId = null;
		let touch = null;
		let pendingDirection = 0;

		// Capture edge gestures before GLFW converts canvas touches into mouse input.
		const capture = { capture: true, passive: false };
		const consume = (event) => {
			event.preventDefault();
			event.stopPropagation();
		};
		const target = canvas.parentElement;
		target.addEventListener("touchstart", (event) => {
			if (event.target !== canvas) return;
			if (touchId !== null) {
				consume(event);
				return;
			}
			if (event.touches.length !== 1) return;

			const firstTouch = event.changedTouches[0];
			const direction = updateDirection(firstTouch);
			if (!direction) return;
			touchId = firstTouch.identifier;
			touch = firstTouch;
			pendingDirection = direction;
			consume(event);
		}, capture);
		target.addEventListener("touchmove", (event) => {
			if (event.target !== canvas || touchId === null) return;
			touch = Array.from(event.touches).find((point) => point.identifier === touchId) || null;
			consume(event);
		}, capture);
		const finish = (event) => {
			if (event.target !== canvas || touchId === null) return;
			touch = Array.from(event.touches).find((point) => point.identifier === touchId) || null;
			if (event.type === "touchcancel") pendingDirection = 0;
			if (event.targetTouches.length === 0) touchId = null;
			consume(event);
		};
		target.addEventListener("touchend", finish, capture);
		target.addEventListener("touchcancel", finish, capture);
		const reset = () => {
			touchId = null;
			touch = null;
			pendingDirection = 0;
		};
		window.addEventListener("blur", reset);
		document.addEventListener("visibilitychange", () => {
			if (document.hidden) reset();
		});

		Module.citiesBoxMapEdgeTouch = (getDirection) => {
			updateDirection = getDirection;
			// Keep a short tap that starts and ends between game frames.
			const direction = pendingDirection || (touch ? getDirection(touch) : 0);
			pendingDirection = 0;
			return direction;
		};
	}

	return Module.citiesBoxMapEdgeTouch((touch) => {
		const canvas = Module["canvas"];
		const bounds = canvas.getBoundingClientRect();
		if (!bounds.width || !bounds.height) return 0;
		const unitsX = canvas.width / bounds.width * sceneUnitsPerPixel;
		const unitsY = canvas.height / bounds.height * sceneUnitsPerPixel;
		const x = (touch.clientX - bounds.left) * unitsX + sceneOriginX;
		const y = (touch.clientY - bounds.top) * unitsY + sceneOriginY;
		if (x < 0 || x >= sceneWidth || y < 0 || y >= mapBottom) return 0;
		if (x >= popupX && x < popupX + popupWidth && y >= popupY && y < popupY + popupHeight) return 0;

		const edgeWidth = Math.min(32 * unitsX, sceneWidth / 4);
		const edgeHeight = Math.min(32 * unitsY, mapBottom / 4);
		const horizontal = x < edgeWidth ? 1 : x >= sceneWidth - edgeWidth ? 2 : 0;
		const vertical = y < edgeHeight ? 4 : y >= mapBottom - edgeHeight ? 8 : 0;
		return horizontal | vertical;
	});
});

Point specific::mapEdgeTouchDirection(int mapBottom, const Rect& popup) {
	const Vec2 origin = Scene::ClientToScene(Vec2{0, 0});
	const double unitsPerPixel = Scene::ClientToScene(Vec2{1, 0}).x - origin.x;
	const int direction = citiesBoxMapEdgeTouchDirection(Scene::Width(), mapBottom,
		origin.x, origin.y, unitsPerPixel, popup.x, popup.y, popup.w, popup.h);
	return Point{ ((direction & 2) != 0) - ((direction & 1) != 0),
		((direction & 8) != 0) - ((direction & 4) != 0) };
}

EM_ASYNC_JS(int, citiesBoxSelectSaveDestination, (const char* suggestedFileName), {
	const suggestedName = UTF8ToString(suggestedFileName);

	if (typeof window.showSaveFilePicker !== "function") {
		Module.citiesBoxSaveFileHandle = null;
		return 1;
	}

	return await new Promise((resolve) => {
		siv3dRegisterUserAction(async () => {
			try {
				Module.citiesBoxSaveFileHandle = await window.showSaveFilePicker({
					suggestedName,
					types: [{
						description: "Cities Box save data",
						accept: { "application/json": [".cbj"] }
					}],
					excludeAcceptAllOption: true
				});
				resolve(1);
			}
			catch (error) {
				Module.citiesBoxSaveFileHandle = null;
				if (error.name === "AbortError") {
					resolve(0);
					return;
				}
				console.warn("Save picker is unavailable; falling back to a download", error);
				resolve(1);
			}
		});
	});
});

EM_ASYNC_JS(int, citiesBoxExportSaveData, (const char* filePath, const char* downloadFileName), {
	try {
		const path = UTF8ToString(filePath);
		const fileName = UTF8ToString(downloadFileName);
		const data = FS.readFile(path);
		const handle = Module.citiesBoxSaveFileHandle;

		if (handle) {
			const writable = await handle.createWritable();
			await writable.write(data);
			await writable.close();
			Module.citiesBoxSaveFileHandle = null;
			return 1;
		}

		const blob = new Blob([data], { type: "application/json" });
		const url = URL.createObjectURL(blob);
		const link = document.createElement("a");
		link.href = url;
		link.download = fileName;
		link.click();
		setTimeout(() => URL.revokeObjectURL(url), 1000);
		return 1;
	}
	catch (error) {
		console.error("Failed to export save data", error);
		Module.citiesBoxSaveFileHandle = null;
		return 0;
	}
});

Array<FileStruct> specific::getAllFilesName(string folderPath, string extension) {
	Array<FileStruct> retStr;
	const char* targetDirlog = folderPath.c_str();
	const char* targetFileExtension = ("."+extension).c_str();
	DIR* dp = opendir(targetDirlog);
	if (dp == NULL) {
		return retStr;
	}
	
	struct dirent* dent = NULL;
	while(true) {
		dent = readdir(dp);
		if(dent == NULL) {
			break;
		}
		string fileName = dent->d_name;
		
		FileStruct newFS;
		
		if (dent != NULL && fileName != "." && fileName != "..") {
			// サブディレクトリの中身も検索
			if (fileName.find(".") == string::npos) {
				Array<FileStruct> subDirStr = getAllFilesName(folderPath+"/"+fileName, extension);
				copy(subDirStr.begin(), subDirStr.end(), back_inserter(retStr));
			}
			
			if (extension.size() == 0 || fileName.find(targetFileExtension) != string::npos) {
				newFS.file_path = folderPath+"/"+fileName;
				
				newFS.folder_path = folderPath;
				newFS.folder_name = UnitaryTools::splitUTF8(folderPath, "/").back();
				newFS.file_name = fileName;
				
				retStr.push_back(newFS);
			}
		}
	};
	
	closedir(dp);
	
	return retStr;
}

void specific::chdir(string dir) {
	::chdir(dir.c_str());
}

void specific::moveToCurrentDir() {
	chdir("./");
}

bool specific::isCursorEntered(Vec2 before_cursor_pos) {
	return false;	// Linux版では何もしない
}

void specific::changeCursor() {
	return;			// Linux版では何もしない
}

String specific::getFontsDir() {
	return U"./fonts";
}

bool specific::openSaveData(String& file_path) {
	const Array<FileFilter> filters = { { U"セーブデータ", { U"cbj" } } };
	if (const auto selected = Dialog::OpenFile(filters, specific::SaveDataFilePath)) {
		file_path = selected.value();
		return true;
	}

	return false;
}

bool specific::selectSaveDataDestination(String& file_path, const String& suggested_file_name) {
	String fileName = FileSystem::FileName(suggested_file_name);
	if (fileName.isEmpty()) {
		fileName = U"CitiesBox.cbj";
	}
	if (FileSystem::Extension(fileName).lowercased() != U"cbj") {
		fileName += U".cbj";
	}

	if (!citiesBoxSelectSaveDestination(fileName.toUTF8().c_str())) {
		return false;
	}

	file_path = U"/tmp/" + fileName;
	return true;
}

bool specific::exportSaveData(const String& file_path) {
	const String fileName = FileSystem::FileName(file_path);
	return citiesBoxExportSaveData(file_path.toUTF8().c_str(), fileName.toUTF8().c_str());
}
