cmake_minimum_required(VERSION 3.21)
project(StarGems LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)
find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia)
if(MSVC)
    add_compile_options(/utf-8)
endif()
add_library(GameUI OBJECT
    common/Game.h mock/MockGame.cpp mock/MockGame.h
    ui/GameWindow.cpp ui/GameWindow.h ui/Art.h ui/Layout.h ui/Hud.cpp ui/Board.cpp
    animation/Playback.cpp animation/Playback.h effects/Effects.cpp effects/Effects.h
    audio/Sound.cpp audio/Sound.h dialogs/Overlay.cpp dialogs/Overlay.h
    dialogs/Ranking.cpp dialogs/Ranking.h dialogs/rankdialog.ui
    resources/art.qrc)
set_target_properties(GameUI PROPERTIES AUTOUIC ON)
target_link_libraries(GameUI PUBLIC Qt6::Widgets Qt6::Multimedia)
add_executable(StarGems WIN32 MACOSX_BUNDLE main.cpp)
target_link_libraries(StarGems PRIVATE GameUI)
include(CTest)
if(BUILD_TESTING)
    add_executable(StarGemsTests tests/Tests.cpp)
    target_link_libraries(StarGemsTests PRIVATE GameUI)
    if(WIN32)
        add_test(NAME GameChecks COMMAND StarGemsTests -platform windows)
    else()
        add_test(NAME GameChecks COMMAND StarGemsTests -platform offscreen)
    endif()
    set_tests_properties(GameChecks PROPERTIES TIMEOUT 60)
endif()
