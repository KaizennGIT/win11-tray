# Only the tray model, so the harness needs no KDE libraries.
cmake_minimum_required(VERSION 3.22)
project(win11-tray-e2e LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Qml DBus)
set(SRC ${CMAKE_CURRENT_SOURCE_DIR}/../../src)
qt_add_qml_module(trayplugin
    URI io.github.kaizenngit.tray VERSION 1.0
    PLUGIN_TARGET trayplugin
    SOURCES ${SRC}/tray.h ${SRC}/tray.cpp
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/io/github/kaizenngit/tray)
target_include_directories(trayplugin PRIVATE ${SRC})
target_link_libraries(trayplugin PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Qml Qt6::DBus)
