cmake_minimum_required(VERSION 3.16)
project(Blink LANGUAGES CXX)
if(WIN32)
    enable_language(RC)                # program icon
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)      # the AI players are much faster in Release
endif()

if(APPLE AND EXISTS /opt/homebrew)
    list(APPEND CMAKE_PREFIX_PATH /opt/homebrew)   # Qt from Homebrew
endif()

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# The original rule classes, used as they are.
add_library(games STATIC
    5x5_game.cpp Diamond_XO.cpp FourByFour_game.cpp FourInRow_Game.cpp
    Infinity_game.cpp Misere_XO.cpp Numerical_XO.cpp Pyramid_game.cpp
    SUS_Game.cpp Word_game.cpp XO_Game.cpp memory_XO.cpp)

# Choosing and running games. Knows nothing about widgets.
add_library(core STATIC
    gui/core/GameInfo.h
    gui/core/AppSettings.cpp gui/core/AppSettings.h
    gui/core/EngineSession.h
    gui/core/GameCatalog.cpp gui/core/GameCatalog.h
    gui/core/GameSelection.cpp gui/core/GameSelection.h
    gui/core/GameSession.h gui/core/GameSessionFactory.cpp)
target_link_libraries(core PUBLIC games Qt${QT_VERSION_MAJOR}::Core)

add_executable(Blink WIN32 MACOSX_BUNDLE
    gui/main.cpp
    gui/assets/assets.qrc
    gui/ui/BoardView.cpp gui/ui/BoardView.h
    gui/ui/EyeCreature.cpp gui/ui/EyeCreature.h
    gui/ui/GameIcon.cpp gui/ui/GameIcon.h
    gui/ui/GamePanel.cpp gui/ui/GamePanel.h
    gui/ui/GamePod.cpp gui/ui/GamePod.h
    gui/ui/HomeScreen.cpp gui/ui/HomeScreen.h
    gui/ui/MainWindow.cpp gui/ui/MainWindow.h
    gui/ui/NeonButton.cpp gui/ui/NeonButton.h
    gui/ui/PlayScreen.cpp gui/ui/PlayScreen.h
    gui/ui/SettingsPanel.cpp gui/ui/SettingsPanel.h
    gui/ui/Theme.cpp gui/ui/Theme.h
    gui/ui/TokenPad.cpp gui/ui/TokenPad.h)
target_link_libraries(Blink PRIVATE core Qt${QT_VERSION_MAJOR}::Widgets)

set_target_properties(Blink PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER com.fcai.blink
    MACOSX_BUNDLE_BUNDLE_NAME Blink)

if(WIN32)
    target_sources(Blink PRIVATE gui/assets/blink.rc)
endif()

if(MSVC)
    foreach(target games core Blink)
        target_compile_options(${target} PRIVATE /utf-8)
    endforeach()
endif()

# The word game reads this file from the program's folder.
add_custom_command(TARGET Blink POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/dic.txt $<TARGET_FILE_DIR:Blink>/dic.txt)
