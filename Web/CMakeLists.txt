cmake_minimum_required(VERSION 3.12)
project(CitiesBox_Web LANGUAGES CXX C)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(Siv3D REQUIRED)

# OpenSiv3D/Web/App から作業ディレクトリ直下のリンクを参照
get_filename_component(CITIES_BOX_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." REALPATH)
set(CITIES_BOX_SRC "${CITIES_BOX_ROOT}/src")
set(CITIES_BOX_WEB "${CMAKE_CURRENT_SOURCE_DIR}")
if(NOT SIV3D_WEB_APP)
    get_filename_component(SIV3D_WEB_APP
        "${CITIES_BOX_ROOT}/../opensiv3d-for-web/OpenSiv3D/Web/App" REALPATH)
endif()
if(NOT EXISTS "${SIV3D_WEB_APP}/Templates/Embeddable/web-player.html")
    message(FATAL_ERROR "Siv3D Web App templates not found: ${SIV3D_WEB_APP}")
endif()
set(CITIES_BOX_BRIDGE
    "${CITIES_BOX_ROOT}/Windows/Cities-Box.cpp/Cities-Box.cpp")
find_program(CARGO_EXECUTABLE cargo HINTS "$ENV{HOME}/.cargo/bin")
if(NOT CARGO_EXECUTABLE)
    message(FATAL_ERROR "Cargo is required to build Cities Box.")
endif()

set(CITIES_BOX_WEB_RUST_TOOLCHAIN "1.85.1" CACHE STRING "Rust toolchain for Emscripten")
set(CITIES_BOX_RUST_DIR "${CITIES_BOX_SRC}/citiesbox-rs")
set(CITIES_BOX_CARGO_TARGET_DIR "${CMAKE_CURRENT_BINARY_DIR}/cargo")
set(CITIES_BOX_RUST_TARGET wasm32-unknown-emscripten)
set(CITIES_BOX_RUST_LIB
    "${CITIES_BOX_CARGO_TARGET_DIR}/${CITIES_BOX_RUST_TARGET}/release/libcitiesbox_rs.a")

# Let Cargo track Rust inputs, and let CMake track the archive used by the linker.
add_custom_target(citiesbox_rust
    COMMAND "${CMAKE_COMMAND}" -E env
        "CC=${CMAKE_C_COMPILER}" "CXX=${CMAKE_CXX_COMPILER}" "AR=${CMAKE_AR}"
        "${CARGO_EXECUTABLE}" "+${CITIES_BOX_WEB_RUST_TOOLCHAIN}" build --locked
        --target "${CITIES_BOX_RUST_TARGET}" --target-dir "${CITIES_BOX_CARGO_TARGET_DIR}" --release
    WORKING_DIRECTORY "${CITIES_BOX_RUST_DIR}"
    BYPRODUCTS "${CITIES_BOX_RUST_LIB}"
    COMMENT "Building citiesbox-rs for Web"
    VERBATIM
)

add_executable(Siv3DApp
    "${CITIES_BOX_WEB}/Main.cpp"
    "${CITIES_BOX_WEB}/Specific.cpp"

    "${CITIES_BOX_SRC}/AbstractSetting.cpp"
    "${CITIES_BOX_SRC}/AddonLayer.cpp"
    "${CITIES_BOX_SRC}/AddonMaker.cpp"
    "${CITIES_BOX_SRC}/AddonType.cpp"
    "${CITIES_BOX_SRC}/Button.cpp"
    "${CITIES_BOX_SRC}/CBAddon.cpp"
    "${CITIES_BOX_SRC}/CitiesBox.cpp"
    "${CITIES_BOX_SRC}/CityMap_Build.cpp"
    "${CITIES_BOX_SRC}/CityMap_Draw.cpp"
    "${CITIES_BOX_SRC}/CityMap_GetData.cpp"
    "${CITIES_BOX_SRC}/CityMap_LoadData.cpp"
    "${CITIES_BOX_SRC}/CityMap_Road.cpp"
    "${CITIES_BOX_SRC}/CityMap_SaveData.cpp"
    "${CITIES_BOX_SRC}/ConnectableObject.cpp"
    "${CITIES_BOX_SRC}/DetailsBar.cpp"
    "${CITIES_BOX_SRC}/GeneralSetting.cpp"
    "${CITIES_BOX_SRC}/Images.cpp"
    "${CITIES_BOX_SRC}/Menu.cpp"
    "${CITIES_BOX_SRC}/NormalObject.cpp"
    "${CITIES_BOX_SRC}/Object.cpp"
    "${CITIES_BOX_SRC}/PulldownMenu.cpp"
    "${CITIES_BOX_SRC}/RouteSolver.cpp"
    "${CITIES_BOX_SRC}/Sound.cpp"
    "${CITIES_BOX_SRC}/StartUp.cpp"
    "${CITIES_BOX_SRC}/SubWindow.cpp"
    "${CITIES_BOX_SRC}/Tile.cpp"
    "${CITIES_BOX_SRC}/TitleMenu.cpp"
    "${CITIES_BOX_SRC}/UnitaryTools.cpp"

    "${CITIES_BOX_WEB}/bridge/rs-citymap.cpp"
    "${CITIES_BOX_WEB}/bridge/rs-images.cpp"
)

add_dependencies(Siv3DApp citiesbox_rust)

target_compile_features(Siv3DApp PRIVATE cxx_std_20)

target_include_directories(Siv3DApp PRIVATE
    "${CITIES_BOX_WEB}/bridge"
    "${CITIES_BOX_SRC}"
    "${CITIES_BOX_WEB}"
    "${CITIES_BOX_BRIDGE}"
)

# 元の Siv3D Web サンプルの Asyncify 設定
set(SIV3D_ASYNCIFY_ADD
    main
    "Main()"
    dynCall_v
    dynCall_vi
    "s3d::TryMain()"
    "s3d::CSystem::init()"
    "s3d::System::Update()"

    "s3d::AACDecoder::decode(*) const"
    "s3d::MP3Decoder::decode(*) const"
    "s3d::CAudioDecoder::decode(*)"
    "s3d::AudioDecoder::Decode(*)"
    "s3d::Wave::Wave(*)"
    "s3d::Audio::Audio(*)"

    "s3d::GenericDecoder::decode(*) const"
    "s3d::CImageDecoder::decode(*)"
    "s3d::Image::Image(*)"
    "s3d::Texture::Texture(*)"
    "s3d::ImageDecoder::Decode(*)"
    "s3d::ImageDecoder::GetImageInfo(*)"

    "s3d::Model::Model(*)"
    "s3d::CModel::create(*)"

    "s3d::CRenderer2D_GLES3::init()"
    "s3d::CRenderer2D_WebGPU::init()"

    "s3d::Clipboard::GetText(*)"
    "s3d::CClipboard::getText(*)"

    "s3d::SimpleHTTP::Save(*)"
    "s3d::SimpleHTTP::Load(*)"
    "s3d::SimpleHTTP::Get(*)"
    "s3d::SimpleHTTP::Post(*)"

    "s3d::VideoReader::VideoReader(*)"
    "s3d::VideoReader::open(*)"

    "s3d::Platform::Web::FetchFile(*)"
)

set(SIV3D_ASYNCIFY_IMPORTS
    siv3dRequestAnimationFrame
    siv3dGetClipboardText
    siv3dDecodeImageFromFile
    siv3dSleepUntilWaked
    citiesBoxSelectSaveDestination
    citiesBoxExportSaveData
    invoke_v
    invoke_vi
)

function(target_add_listed_link_options target option_name)
    set(option_list ${ARGN})
    list(TRANSFORM option_list REPLACE ".+" "'\\0'")
    string(REPLACE ";" "," option_list "${option_list}")
    target_link_options(${target} PRIVATE
        -s${option_name}=[${option_list}])
endfunction()

target_add_listed_link_options(
    Siv3DApp ASYNCIFY_IMPORTS ${SIV3D_ASYNCIFY_IMPORTS})
target_add_listed_link_options(
    Siv3DApp ASYNCIFY_ADD ${SIV3D_ASYNCIFY_ADD})

# .dataignore の各行を Emscripten の除外パターンとして渡す
set(CITIES_BOX_DATA_IGNORE "${CITIES_BOX_WEB}/.dataignore")
set(CITIES_BOX_PRELOAD_EXCLUDES)
if(EXISTS "${CITIES_BOX_DATA_IGNORE}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${CITIES_BOX_DATA_IGNORE}")
    file(STRINGS "${CITIES_BOX_DATA_IGNORE}" CITIES_BOX_EXCLUDE_LINES)
    foreach(CITIES_BOX_EXCLUDE_LINE IN LISTS CITIES_BOX_EXCLUDE_LINES)
        string(STRIP "${CITIES_BOX_EXCLUDE_LINE}" CITIES_BOX_EXCLUDE_LINE)
        if(CITIES_BOX_EXCLUDE_LINE STREQUAL "" OR
           CITIES_BOX_EXCLUDE_LINE MATCHES "^#")
            continue()
        endif()
        list(APPEND CITIES_BOX_PRELOAD_EXCLUDES
            "--exclude-file=${CITIES_BOX_WEB}/${CITIES_BOX_EXCLUDE_LINE}")
    endforeach()
endif()

# BGM は個別配信し、ファイル名だけを小さな manifest に同梱する
file(GLOB CITIES_BOX_BGM_FILES CONFIGURE_DEPENDS
    RELATIVE "${CITIES_BOX_WEB}/sound/BGM"
    "${CITIES_BOX_WEB}/sound/BGM/*.ogg"
    "${CITIES_BOX_WEB}/sound/BGM/*.mp3")
list(SORT CITIES_BOX_BGM_FILES)
string(REPLACE ";" "\n" CITIES_BOX_BGM_LIST "${CITIES_BOX_BGM_FILES}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/bgm-list.txt" "${CITIES_BOX_BGM_LIST}\n")

target_link_options(Siv3DApp PRIVATE
    --no-export-dynamic
    ${CITIES_BOX_PRELOAD_EXCLUDES}
    -sASYNCIFY=1
    -sUSE_WEBGPU=1
    --emrun
    -sMODULARIZE=1
    -sEXPORT_NAME=Runtime
    "--shell-file=${SIV3D_WEB_APP}/Templates/Embeddable/web-player.html"
    "--post-js=${SIV3D_WEB_APP}/Templates/Embeddable/web-player.js"

    # Siv3D Web サンプルのエンジン素材
    "--preload-file=${CMAKE_CURRENT_SOURCE_DIR}/resources/engine@/resources/engine"

    # Cities Box の素材。実行時には ./data などで参照できる
    "--preload-file=${CITIES_BOX_WEB}/data@/data"
    "--preload-file=${CITIES_BOX_WEB}/addons@/addons"
    "--preload-file=${CITIES_BOX_WEB}/fonts@/fonts"
    "--preload-file=${CITIES_BOX_WEB}/example/font/LogoTypeGothic@/fonts/LogoTypeGothic"
    "--preload-file=${CMAKE_CURRENT_BINARY_DIR}/bgm-list.txt@/bgm-list.txt"
)

target_link_libraries(Siv3DApp PRIVATE
    -Wl,--whole-archive
    Siv3D::Siv3DWebGPU
    -Wl,--no-whole-archive
    Siv3D::Siv3D
    Siv3D::Siv3DScript
    "${CITIES_BOX_RUST_LIB}"
)

set_target_properties(Siv3DApp PROPERTIES
    SUFFIX ".html"
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}"
)
