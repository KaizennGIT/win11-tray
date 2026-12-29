cmake_minimum_required(VERSION 3.22)
project(win11-tray LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Qml DBus)
find_package(KF6PulseAudioQt REQUIRED)
find_package(KF6BluezQt REQUIRED)
find_package(KF6NetworkManagerQt REQUIRED)
set(QML_DIR "/usr/lib64/qt6/qml" CACHE PATH "Qt QML dir (Fedora default)")
set(MOD io/github/kaizenngit/tray)
set(OUT ${CMAKE_BINARY_DIR}/qml/${MOD})

qt_add_qml_module(trayplugin
    URI io.github.kaizenngit.tray VERSION 1.0
    PLUGIN_TARGET trayplugin
    SOURCES src/tray.h src/tray.cpp src/volume.h src/volume.cpp src/nightlight.h src/nightlight.cpp src/bluetooth.h src/bluetooth.cpp src/wifi.h src/wifi.cpp src/powermode.h src/powermode.cpp src/battery.h src/battery.cpp src/brightness.h src/brightness.cpp
    OUTPUT_DIRECTORY ${OUT})
target_include_directories(trayplugin PRIVATE src)
target_link_libraries(trayplugin PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Qml Qt6::DBus KF6::PulseAudioQt KF6::BluezQt KF6::NetworkManagerQt)

# Self-check: dbus-run-session python3 tests/fake_tray.py
qt_add_executable(traycheck tests/check.cpp src/tray.h src/tray.cpp)
target_include_directories(traycheck PRIVATE src)
target_link_libraries(traycheck PRIVATE Qt6::Widgets Qt6::Qml Qt6::DBus)

# Self-check: tests/volume.sh (starts its own private PulseAudio)
qt_add_executable(volumecheck tests/volume_check.cpp src/volume.h src/volume.cpp)
target_include_directories(volumecheck PRIVATE src)
target_link_libraries(volumecheck PRIVATE Qt6::Core Qt6::Qml KF6::PulseAudioQt)

# Self-check: dbus-run-session python3 tests/fake_kwin.py
find_package(Qt6 REQUIRED COMPONENTS Test)
qt_add_executable(nightcheck tests/night_check.cpp src/nightlight.h src/nightlight.cpp)
target_include_directories(nightcheck PRIVATE src)
target_link_libraries(nightcheck PRIVATE Qt6::Qml Qt6::DBus Qt6::Test)

# Self-check: dbus-run-session python3 tests/fake_bluez.py
qt_add_executable(btcheck tests/bluetooth_check.cpp src/bluetooth.h src/bluetooth.cpp)
target_include_directories(btcheck PRIVATE src)
target_link_libraries(btcheck PRIVATE Qt6::Core Qt6::Qml Qt6::Test KF6::BluezQt)

# Self-check: dbus-run-session python3 tests/fake_nm.py
qt_add_executable(wificheck tests/wifi_check.cpp src/wifi.h src/wifi.cpp)
target_include_directories(wificheck PRIVATE src)
target_link_libraries(wificheck PRIVATE Qt6::Core Qt6::Qml Qt6::Test KF6::NetworkManagerQt)

# Self-check: dbus-run-session python3 tests/fake_power.py
qt_add_executable(powercheck tests/power_check.cpp src/powermode.h src/powermode.cpp)
target_include_directories(powercheck PRIVATE src)
target_link_libraries(powercheck PRIVATE Qt6::Qml Qt6::DBus Qt6::Test)

# Self-check: dbus-run-session python3 tests/fake_upower.py
qt_add_executable(batterycheck tests/battery_check.cpp src/battery.h src/battery.cpp)
target_include_directories(batterycheck PRIVATE src)
target_link_libraries(batterycheck PRIVATE Qt6::Qml Qt6::DBus Qt6::Test)

# Self-check: dbus-run-session python3 tests/fake_brightness.py
qt_add_executable(brightnesscheck tests/brightness_check.cpp src/brightness.h src/brightness.cpp)
target_include_directories(brightnesscheck PRIVATE src)
target_link_libraries(brightnesscheck PRIVATE Qt6::Qml Qt6::DBus Qt6::Test)

install(TARGETS trayplugin DESTINATION ${QML_DIR}/${MOD})
install(FILES ${OUT}/qmldir ${OUT}/trayplugin.qmltypes DESTINATION ${QML_DIR}/${MOD})
