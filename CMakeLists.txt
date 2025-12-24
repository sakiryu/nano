cmake_minimum_required(VERSION 3.5)

project(Nano VERSION 1.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_definitions(-DQUAZIP_STATIC)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_AUTOUIC_SEARCH_PATHS ${CMAKE_CURRENT_SOURCE_DIR}/src/forms)

find_package(Qt5 COMPONENTS Core Gui WebChannel WebEngine WebEngineWidgets Widgets REQUIRED)

include_directories(include deps/nlohmann/include deps/XorString/include deps/spdlog/include)
include_directories(deps/QuaZip/include deps/zlib/include)
include_directories(${CMAKE_CURRENT_BINARY_DIR})

link_directories(${CMAKE_SOURCE_DIR}/deps/QuaZip/lib ${CMAKE_SOURCE_DIR}/deps/zlib/lib)

set(UI_FILES src/forms/main_window.ui)

qt5_wrap_ui(UI_HEADERS ${UI_FILES})

set(SOURCES
    src/application.cpp
    src/launcher.cpp
    src/logger.cpp
    src/main.cpp
    src/pax_vfs.cpp
    src/ui_channel.cpp
    src/updater.cpp
    src/view.cpp
)

set(HEADERS
    include/application.h
    include/json_serializer.h
    include/launcher.h
    include/serialization.h
    include/logger.h
    include/pax_vfs.h
    include/settings.h
    include/ui_channel.h
    include/updater.h
    include/view.h
)

set(RESOURCES resources/resource.qrc)

add_executable(${PROJECT_NAME} ${SOURCES} ${UI_HEADERS} ${HEADERS} ${RESOURCES})

target_sources(${PROJECT_NAME} PRIVATE ${UI_FILES})

target_link_libraries(${PROJECT_NAME} Qt5::Core Qt5::Gui Qt5::WebChannel Qt5::WebEngine Qt5::WebEngineWidgets Qt5::Widgets
    debug ${CMAKE_SOURCE_DIR}/deps/QuaZip/lib/quazipd.lib
    optimized ${CMAKE_SOURCE_DIR}/deps/QuaZip/lib/quazip.lib
    ${CMAKE_SOURCE_DIR}/deps/zlib/lib/zlib.lib)
