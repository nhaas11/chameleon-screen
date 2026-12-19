cmake_minimum_required(VERSION 3.20)
project(chameleon-screen VERSION 0.4 LANGUAGES CXX)

set(QT_MIN_VERSION 6.5)
set(KF_MIN_VERSION 6.0)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ECM ${KF_MIN_VERSION} REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Core DBus Network Widgets Qml Quick)
find_package(KF6 ${KF_MIN_VERSION} REQUIRED COMPONENTS Config IdleTime)

# Settings and the saver list, without any windows: shared with the tests
add_library(chameleon-screen-core STATIC src/settings.cpp)
target_link_libraries(chameleon-screen-core PUBLIC Qt6::Core KF6::ConfigCore)

# The savers, the watcher and the settings window, shared with the window test
add_library(chameleon-screen-ui STATIC src/session.cpp src/watcher.cpp src/settingswindow.cpp)
qt_add_resources(chameleon-screen-ui "savers" PREFIX "/" FILES
    qml/Aurora.qml qml/Gecko.qml qml/Clock.qml qml/Message.qml qml/Photos.qml
    qml/Settings.qml)
target_compile_definitions(chameleon-screen-ui PUBLIC CHAMELEON_SCREEN_VERSION="${PROJECT_VERSION}")
target_link_libraries(chameleon-screen-ui PUBLIC chameleon-screen-core
    Qt6::DBus Qt6::Network Qt6::Widgets Qt6::Qml Qt6::Quick KF6::IdleTime)

add_executable(chameleon-screen src/main.cpp)
target_link_libraries(chameleon-screen PRIVATE chameleon-screen-ui)

install(TARGETS chameleon-screen ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES chameleon-screen.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES chameleon-screen.svg DESTINATION ${KDE_INSTALL_FULL_ICONDIR}/hicolor/scalable/apps)

if(BUILD_TESTING)
    add_executable(test-settings tests/test_settings.cpp)
    target_link_libraries(test-settings PRIVATE chameleon-screen-core)
    add_test(NAME settings COMMAND test-settings)
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Test)
    add_executable(test-window tests/test_window.cpp)
    target_link_libraries(test-window PRIVATE chameleon-screen-ui Qt6::Test)
    add_test(NAME window COMMAND test-window)
endif()
