cmake_minimum_required(VERSION 3.22)
project(win11-tray LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml DBus)
set(QML_DIR "/usr/lib64/qt6/qml" CACHE PATH "Qt QML dir (Fedora default)")
set(MOD io/github/kaizenngit/tray)
set(OUT ${CMAKE_BINARY_DIR}/qml/${MOD})

qt_add_qml_module(trayplugin
    URI io.github.kaizenngit.tray VERSION 1.0
    PLUGIN_TARGET trayplugin
    SOURCES src/tray.h src/tray.cpp
    OUTPUT_DIRECTORY ${OUT})
target_include_directories(trayplugin PRIVATE src)
target_link_libraries(trayplugin PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::DBus)

install(TARGETS trayplugin DESTINATION ${QML_DIR}/${MOD})
install(FILES ${OUT}/qmldir ${OUT}/trayplugin.qmltypes DESTINATION ${QML_DIR}/${MOD})
