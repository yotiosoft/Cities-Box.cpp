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

EM_JS(int, citiesBoxIsTouchInput, (), {
    return Module.citiesBoxTouchInput ? 1 : 0;
});

bool specific::isTouchInput() {
    return citiesBoxIsTouchInput() != 0;
}

EM_JS(void, initAutosaveStorage, (), {
	if (Module.citiesBoxAutosaveStorage) return;
	const storage = {
		next: 1,
		results: new Map(),
		tail: Promise.resolve(),
		run(operation) {
			const ticket = this.next++;
			this.results.set(ticket, 0);
			this.tail = this.tail.then(operation).then(
				() => this.results.set(ticket, 1),
				() => this.results.set(ticket, -1));
			return ticket;
		},
		open() {
			return new Promise((resolve, reject) => {
				const request = indexedDB.open("CitiesBox", 1);
				request.onupgradeneeded = () => request.result.createObjectStore("autosaves");
				request.onsuccess = () => resolve(request.result);
				request.onerror = () => reject(request.error);
				request.onblocked = () => {
					request.onsuccess = () => request.result.close();
					reject(new Error("Autosave database is blocked"));
				};
			});
		},
		async transaction(mode, operation) {
			const db = await this.open();
			try {
				await new Promise((resolve, reject) => {
					const transaction = db.transaction("autosaves", mode);
					transaction.oncomplete = resolve;
					transaction.onabort = () => reject(transaction.error);
					try {
						operation(transaction.objectStore("autosaves"));
					} catch (error) {
						transaction.abort();
						reject(error);
					}
				});
			} finally {
				db.close();
			}
		}
	};
	Module.citiesBoxAutosaveStorage = storage;
});

extern "C" {
EM_JS(int, citiesBoxAutosavePreference, (int value), {
	try {
		const key = "CitiesBox.monthlyAutosave";
		if (value < 0) return localStorage.getItem(key) === "1" ? 1 : 0;
		localStorage.setItem(key, String(value));
		return value;
	} catch (error) {
		return -1;
	}
});

EM_JS(int, citiesBoxFontPreference, (int value), {
	try {
		const key = "CitiesBox.displayFont";
		if (value < 0) return Number(localStorage.getItem(key)) || 0;
		localStorage.setItem(key, String(value));
		return value;
	} catch (error) {
		return -1;
	}
});

EM_JS(int, queueAutosaveWrite, (const char* name, size_t nameLen, const uint8_t* data, size_t len,
	const char* gameTime, size_t gameTimeLen), {
	try {
		const key = new TextDecoder().decode(HEAPU8.subarray(name, name + nameLen));
		const bytes = HEAPU8.slice(data, data + len);
		const game_time = new TextDecoder().decode(HEAPU8.subarray(gameTime, gameTime + gameTimeLen));
		const storage = Module.citiesBoxAutosaveStorage;
		return storage.run(() => storage.transaction("readwrite", store => {
			const keys = store.getAllKeys();
			keys.onsuccess = () => {
				const suffix = key.slice(key.lastIndexOf("--"));
				const slot = keys.result.includes(key) ? key : keys.result.find(name =>
					typeof name === "string" && name.startsWith("都市_") && name.endsWith(suffix)) ?? key;
				const previous = store.get(slot);
				previous.onsuccess = () => {
					if (previous.result !== undefined) store.put(previous.result, slot + ".bak");
					store.put(bytes, slot);
					store.put({ game_time, modified_unix_seconds: Math.floor(Date.now() / 1000) }, slot + ".meta");
				};
			};
		}));
	} catch (error) {
		return -1;
	}
});

int citiesBoxAutosaveWrite(const char* name, size_t nameLen, const uint8_t* data, size_t len,
	const char* gameTime, size_t gameTimeLen) {
	initAutosaveStorage();
	return queueAutosaveWrite(name, nameLen, data, len, gameTime, gameTimeLen);
}

EM_JS(int, citiesBoxAutosavePoll, (int ticket), {
	const storage = Module.citiesBoxAutosaveStorage;
	const result = storage.results.get(ticket);
	if (result !== 0) storage.results.delete(ticket);
	return result === undefined ? -1 : result;
});
}

EM_JS(int, queueAutosaveRead, (const char* directory, const char* filename), {
	const folder = UTF8ToString(directory);
	const key = filename ? UTF8ToString(filename) : null;
	const storage = Module.citiesBoxAutosaveStorage;
	return storage.run(async () => {
		FS.mkdirTree(folder);
		if (key !== null) {
			let bytes;
			await storage.transaction("readonly", store => {
				const request = store.get(key);
				request.onsuccess = () => { bytes = request.result; };
			});
			if (!(bytes instanceof Uint8Array)) throw new Error("Autosave missing");
			FS.writeFile(folder + "/" + key, bytes);
			return;
		}
		for (const name of FS.readdir(folder)) {
			if (name !== "." && name !== "..") FS.unlink(folder + "/" + name);
		}
		await storage.transaction("readonly", store => {
			const keys = store.getAllKeys();
			keys.onsuccess = () => {
				for (const name of keys.result) {
					if (typeof name !== "string" || !name.endsWith(".cbj") || name.includes("/")) continue;
					const path = folder + "/" + name;
					const metadata = store.get(name + ".meta");
					metadata.onsuccess = () => {
						if (metadata.result !== undefined) {
							FS.writeFile(path, new Uint8Array(0));
							FS.writeFile(path + ".meta", JSON.stringify(metadata.result));
						} else {
							// Older entries have no metadata. Let Rust read the game time from the CBJ.
							const legacy = store.get(name);
							legacy.onsuccess = () => {
								if (legacy.result instanceof Uint8Array) FS.writeFile(path, legacy.result);
							};
						}
					};
				}
			};
		});
	});
});

int specific::readAutosaveStorage(const String& directory, const String& filename) {
	initAutosaveStorage();
	return queueAutosaveRead(directory.toUTF8().c_str(),
		filename.isEmpty() ? nullptr : filename.toUTF8().c_str());
}

int specific::pollAutosaveStorage(int ticket) {
	return citiesBoxAutosavePoll(ticket);
}

EM_JS(int, citiesBoxMapEdgeTouchDirection, (int sceneWidth, int mapBottom,
	double sceneOriginX, double sceneOriginY, double sceneUnitsPerPixel,
	int popupX, int popupY, int popupWidth, int popupHeight,
	int controlsX, int controlsY, int controlsWidth, int controlsHeight), {
	if (!Module.citiesBoxMapEdgeTouch) {
		const canvas = Module["canvas"];
		let updateDirection;
		let touchId = null;
		let touch = null;
		let edgePointer = null;
		let edgePoint = null;
		let pendingDirection = 0;
		let buttonDirection = 0;
		let buttonPointer = null;
		const buttons = [];
		const target = canvas.parentElement;
		canvas.style.touchAction = "none";
		canvas.addEventListener("pointerdown", (event) => {
			Module.citiesBoxTouchInput = event.pointerType === "touch";
		}, true);

		if (navigator.maxTouchPoints > 0 || matchMedia("(any-pointer: coarse)").matches) {
			const controls = [
				{ direction: 1, rotation: 135, label: "左" },
				{ direction: 2, rotation: -45, label: "右" },
				{ direction: 4, rotation: -135, label: "上" },
				{ direction: 8, rotation: 45, label: "下" },
			];
			controls.forEach((control) => {
				const direction = control.direction;
				const button = document.createElement("button");
				button.type = "button";
				button.setAttribute("aria-label", control.label + "へマップを移動");
				button.style.cssText = "position:fixed;z-index:9;width:44px;height:44px;padding:0;"
					+ "border:0;border-radius:50%;appearance:none;-webkit-appearance:none;"
					+ "background:radial-gradient(circle,rgba(18,24,29,.38) 14px,transparent 15px);"
					+ "touch-action:none;user-select:none;-webkit-user-select:none;"
					+ "-webkit-touch-callout:none;-webkit-tap-highlight-color:transparent;";
				const arrow = document.createElement("span");
				arrow.setAttribute("aria-hidden", "true");
				arrow.style.cssText = "position:absolute;left:50%;top:50%;width:8px;height:8px;"
					+ "border-right:2px solid rgba(255,255,255,.82);border-bottom:2px solid rgba(255,255,255,.82);"
					+ "pointer-events:none;transform:translate(-50%,-50%) rotate(" + control.rotation + "deg);";
				button.appendChild(arrow);
				button.addEventListener("pointerdown", (event) => {
					if (event.button !== 0 || buttonPointer !== null || touchId !== null || edgePointer !== null) return;
					buttonPointer = event.pointerId;
					buttonDirection = direction;
					pendingDirection = direction;
					button.setPointerCapture(event.pointerId);
				});
				const release = (event) => {
					if (event.pointerId !== buttonPointer) return;
					buttonPointer = null;
					buttonDirection = 0;
					if (event.type !== "pointerup") pendingDirection = 0;
				};
				button.addEventListener("pointerup", release);
				button.addEventListener("pointercancel", release);
				button.addEventListener("lostpointercapture", release);
				button.addEventListener("click", (event) => {
					if (event.detail === 0 || !window.PointerEvent) pendingDirection = direction;
				});
				button.addEventListener("contextmenu", (event) => event.preventDefault());
				target.appendChild(button);
				buttons.push(button);
			});
		}

		canvas.addEventListener("pointerdown", (event) => {
			if (event.pointerType !== "touch" || !event.isPrimary || buttonPointer !== null) return;
			const direction = updateDirection(event);
			if (!direction) return;
			edgePointer = event.pointerId;
			edgePoint = event;
			if (touchId === null) pendingDirection = direction;
			canvas.setPointerCapture(event.pointerId);
			event.preventDefault();
		});
		canvas.addEventListener("pointermove", (event) => {
			if (event.pointerId === edgePointer) edgePoint = event;
		});
		const releaseEdgePointer = (event) => {
			if (event.pointerId !== edgePointer) return;
			edgePointer = null;
			edgePoint = null;
			if (event.type !== "pointerup") pendingDirection = 0;
		};
		canvas.addEventListener("pointerup", releaseEdgePointer);
		canvas.addEventListener("pointercancel", releaseEdgePointer);
		canvas.addEventListener("lostpointercapture", releaseEdgePointer);

		// Capture edge gestures before GLFW converts canvas touches into mouse input.
		const capture = { capture: true, passive: false };
		const consume = (event) => {
			event.preventDefault();
			event.stopPropagation();
		};
		target.addEventListener("touchstart", (event) => {
			if (event.target !== canvas) return;
			if (touchId !== null) {
				consume(event);
				return;
			}
			if (event.touches.length !== 1 || buttonPointer !== null) return;

			const firstTouch = event.changedTouches[0];
			const direction = updateDirection(firstTouch);
			if (!direction) return;
			touchId = firstTouch.identifier;
			touch = firstTouch;
			if (edgePointer === null) pendingDirection = direction;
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
			edgePointer = null;
			edgePoint = null;
			pendingDirection = 0;
			buttonDirection = 0;
			buttonPointer = null;
		};
		window.addEventListener("blur", reset);
		document.addEventListener("visibilitychange", () => {
			if (document.hidden) reset();
		});

		Module.citiesBoxMapEdgeTouch = (getDirection, getLayout) => {
			updateDirection = getDirection;
			if (buttons.length) {
				const layout = getLayout();
				buttons.forEach((button, index) => {
					const position = layout[index];
					button.hidden = !position;
					if (!position) return;
					button.style.left = position.x + "px";
					button.style.top = position.y + "px";
				});
			}
			// Keep a short tap that starts and ends between game frames.
			const point = edgePoint || touch;
			const direction = pendingDirection ? pendingDirection | 16
				: buttonDirection || (point ? getDirection(point) : 0);
			pendingDirection = 0;
			return direction;
		};
	}

	const getGeometry = () => {
		const canvas = Module["canvas"];
		const bounds = canvas.getBoundingClientRect();
		if (!bounds.width || !bounds.height || sceneUnitsPerPixel <= 0) return null;
		const unitsX = canvas.width / bounds.width * sceneUnitsPerPixel;
		const unitsY = canvas.height / bounds.height * sceneUnitsPerPixel;
		if (!unitsX || !unitsY) return null;
		return { bounds, unitsX, unitsY };
	};
	const getDirection = (touch) => {
		const geometry = getGeometry();
		if (!geometry) return 0;
		const bounds = geometry.bounds;
		const unitsX = geometry.unitsX;
		const unitsY = geometry.unitsY;
		const x = (touch.clientX - bounds.left) * unitsX + sceneOriginX;
		const y = (touch.clientY - bounds.top) * unitsY + sceneOriginY;
		if (x < 0 || x >= sceneWidth || y < 0 || y >= mapBottom) return 0;
		if (x >= popupX && x < popupX + popupWidth && y >= popupY && y < popupY + popupHeight) return 0;
		if (x >= controlsX && x < controlsX + controlsWidth && y >= controlsY && y < controlsY + controlsHeight) return 0;

		const edgeWidth = Math.min(32 * unitsX, sceneWidth / 4);
		const edgeHeight = Math.min(32 * unitsY, mapBottom / 4);
		const horizontal = x < edgeWidth ? 1 : x >= sceneWidth - edgeWidth ? 2 : 0;
		const vertical = y < edgeHeight ? 4 : y >= mapBottom - edgeHeight ? 8 : 0;
		return horizontal | vertical;
	};
	const getLayout = () => {
		const geometry = getGeometry();
		if (!geometry) return [];
		const bounds = geometry.bounds;
		const unitsX = geometry.unitsX;
		const unitsY = geometry.unitsY;
		const toClientX = (x) => bounds.left + (x - sceneOriginX) / unitsX;
		const toClientY = (y) => bounds.top + (y - sceneOriginY) / unitsY;
		const viewport = window.visualViewport;
		const viewportLeft = viewport ? viewport.offsetLeft : 0;
		const viewportTop = viewport ? viewport.offsetTop : 0;
		const left = Math.max(bounds.left, viewportLeft, toClientX(0));
		const top = Math.max(bounds.top, viewportTop, toClientY(0));
		const right = Math.min(bounds.right, viewport ? viewportLeft + viewport.width : innerWidth,
			toClientX(sceneWidth));
		const bottom = Math.min(bounds.bottom, viewport ? viewportTop + viewport.height : innerHeight,
			toClientY(mapBottom));
		const inset = 20;
		const size = 44;
		if (right - left < 2 * (inset + size) || bottom - top < 2 * (inset + size)) return [];
		const centerX = (left + right - size) / 2;
		const centerY = (top + bottom - size) / 2;
		const positions = [{ x: left + inset, y: centerY }, { x: right - inset - size, y: centerY },
			{ x: centerX, y: top + inset }, { x: centerX, y: bottom - inset - size }];
		return positions.map((position) => {
			const x = position.x;
			const y = position.y;
			const overlaps = (rectX, rectY, width, height) =>
				width > 0 && height > 0 && x < toClientX(rectX + width)
				&& x + size > toClientX(rectX) && y < toClientY(rectY + height)
				&& y + size > toClientY(rectY);
			if (overlaps(popupX, popupY, popupWidth, popupHeight)
				|| overlaps(controlsX, controlsY, controlsWidth, controlsHeight)) return null;
			return { x: Math.round(x), y: Math.round(y) };
		});
	};
	return Module.citiesBoxMapEdgeTouch(getDirection, getLayout);
});

Point specific::mapEdgeTouchDirection(int mapBottom, const Rect& popup, const Rect& timeControls) {
	const Vec2 origin = Scene::ClientToScene(Vec2{0, 0});
	const double unitsPerPixel = Scene::ClientToScene(Vec2{1, 0}).x - origin.x;
	const int direction = citiesBoxMapEdgeTouchDirection(Scene::Width(), mapBottom,
		origin.x, origin.y, unitsPerPixel, popup.x, popup.y, popup.w, popup.h,
		timeControls.x, timeControls.y, timeControls.w, timeControls.h);
	const int step = (direction & 16) ? 3 : 1;
	return Point{ (((direction & 2) != 0) - ((direction & 1) != 0)) * step,
		(((direction & 8) != 0) - ((direction & 4) != 0)) * step };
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
