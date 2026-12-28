cmake_minimum_required(VERSION 3.16)
project(CitiesBox_Linux LANGUAGES CXX)

find_package(Siv3D REQUIRED)
find_program(CARGO_EXECUTABLE cargo HINTS "$ENV{HOME}/.cargo/bin")
if(NOT CARGO_EXECUTABLE)
    message(FATAL_ERROR "Cargo is required to build Cities Box.")
endif()

set(CITIES_BOX_SRC "${CMAKE_CURRENT_SOURCE_DIR}/../src")
set(CITIES_BOX_BRIDGE "${CMAKE_CURRENT_SOURCE_DIR}/../Windows/Cities-Box.cpp/Cities-Box.cpp")
set(CITIES_BOX_RUST_DIR "${CITIES_BOX_SRC}/citiesbox-rs")
set(CITIES_BOX_CARGO_TARGET_DIR "${CMAKE_CURRENT_BINARY_DIR}/cargo")
set(CITIES_BOX_RUST_LIB "${CITIES_BOX_CARGO_TARGET_DIR}/release/libcitiesbox_rs.a")

# Cargo handles incremental builds even when only Rust sources change.
add_custom_target(citiesbox_rust
    COMMAND "${CARGO_EXECUTABLE}" build --locked
        --target-dir "${CITIES_BOX_CARGO_TARGET_DIR}" --release
    WORKING_DIRECTORY "${CITIES_BOX_RUST_DIR}"
    BYPRODUCTS "${CITIES_BOX_RUST_LIB}"
    COMMENT "Building citiesbox-rs for Linux"
    VERBATIM
)

add_executable(Cities-Box_Lin
    Main.cpp
    Specific.cpp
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

    "${CITIES_BOX_BRIDGE}/rs-citymap.cpp"
    "${CITIES_BOX_BRIDGE}/rs-images.cpp"
)
add_dependencies(Cities-Box_Lin citiesbox_rust)
target_compile_features(Cities-Box_Lin PRIVATE cxx_std_20)
target_include_directories(Cities-Box_Lin PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CITIES_BOX_SRC}"
    "${CITIES_BOX_BRIDGE}"
)
target_link_libraries(Cities-Box_Lin PRIVATE Siv3D::Siv3D "${CITIES_BOX_RUST_LIB}")
set_target_properties(Cities-Box_Lin PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
