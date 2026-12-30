cmake_minimum_required(VERSION 3.20)

project(RoyalCheckers
    VERSION 0.9.5
    DESCRIPTION "American/English Checkers for macOS"
    LANGUAGES CXX
)

# The AI's search effort is a node budget, so an unoptimized build makes the computer slow; make
# Release the default for single-configuration generators when none is given.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Assertion messages embed __FILE__; map the source and build directories to relative paths so the
# shipped binary does not contain the builder's home directory.
if(NOT MSVC)
    add_compile_options(
        -ffile-prefix-map=${CMAKE_SOURCE_DIR}=.
        -ffile-prefix-map=${CMAKE_BINARY_DIR}=build
    )
endif()

option(ROYAL_CHECKERS_BUILD_TESTS "Build unit tests" ON)
# Turn off to build only the engine, AI, storage, and tests, which need no wxWidgets.
option(ROYAL_CHECKERS_BUILD_APP "Build the wxWidgets desktop application" ON)

if(MSVC)
    set(ROYAL_CHECKERS_WARNING_OPTIONS /W4)
else()
    set(ROYAL_CHECKERS_WARNING_OPTIONS
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wsign-conversion
    )
endif()

add_library(royal_checkers_game STATIC
    src/game/board.cpp
    src/game/game.cpp
    src/game/rules.cpp
)

target_include_directories(royal_checkers_game PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(royal_checkers_game PUBLIC cxx_std_17)
target_compile_options(royal_checkers_game PRIVATE ${ROYAL_CHECKERS_WARNING_OPTIONS})

find_package(Threads REQUIRED)

# JSON for save files; pinned by URL and hash like GoogleTest. Header-only, no extra build options.
include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(JSON_Install OFF CACHE INTERNAL "")  # `cmake --install` should install only the app
FetchContent_MakeAvailable(nlohmann_json)

add_library(royal_checkers_ai STATIC
    src/ai/ai.cpp
    src/ai/ai_worker.cpp
)

target_link_libraries(royal_checkers_ai PUBLIC royal_checkers_game Threads::Threads)
target_compile_options(royal_checkers_ai PRIVATE ${ROYAL_CHECKERS_WARNING_OPTIONS})

add_library(royal_checkers_storage STATIC
    src/storage/file_io.cpp
    src/storage/persistence.cpp
    src/storage/settings.cpp
    src/storage/statistics.cpp
)

target_link_libraries(royal_checkers_storage PUBLIC royal_checkers_ai nlohmann_json::nlohmann_json)
target_compile_options(royal_checkers_storage PRIVATE ${ROYAL_CHECKERS_WARNING_OPTIONS})

add_library(royal_checkers_ui_logic STATIC
    src/ui/game_setup.cpp
    src/ui/game_text.cpp
    src/ui/move_selector.cpp
    src/ui/sound.cpp
)

target_link_libraries(royal_checkers_ui_logic PUBLIC royal_checkers_game royal_checkers_ai)
target_compile_options(royal_checkers_ui_logic PRIVATE ${ROYAL_CHECKERS_WARNING_OPTIONS})

if(ROYAL_CHECKERS_BUILD_APP)
    find_package(wxWidgets 3.2 REQUIRED COMPONENTS core base)
    if(APPLE)
        # Sound playback uses NSSound (src/ui/sound_player.mm).
        enable_language(OBJCXX)
    endif()

    # Sound effects are copied into Contents/Resources/sounds, where SoundPlayer looks for them.
    set(ROYAL_CHECKERS_SOUNDS
        assets/sounds/move.wav
        assets/sounds/capture.wav
        assets/sounds/promotion.wav
        assets/sounds/game_end.wav
    )
    set_source_files_properties(${ROYAL_CHECKERS_SOUNDS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources/sounds)

    set_source_files_properties(src/ui/sound_player.mm PROPERTIES COMPILE_OPTIONS -fobjc-arc)

    # The icon goes to Contents/Resources like the sounds: Assets.car holds the layered icon that
    # macOS 26 and later draw at full size, and the .icns is the fallback for older releases. Both are
    # compiled by tools/make_icon.py and committed, so building needs no Xcode-only tools.
    set(ROYAL_CHECKERS_ICON assets/icon/RoyalCheckers.icns assets/icon/Assets.car)
    set_source_files_properties(${ROYAL_CHECKERS_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)

    add_executable(royal_checkers
        MACOSX_BUNDLE
        src/main.cpp
        src/ui/board_panel.cpp
        src/ui/dialogs.cpp
        src/ui/main_frame.cpp
        src/ui/piece_art.cpp
        src/ui/sidebar_panel.cpp
        src/ui/sound_player.mm
        ${ROYAL_CHECKERS_SOUNDS}
        ${ROYAL_CHECKERS_ICON}
    )

    target_link_libraries(royal_checkers PRIVATE royal_checkers_storage royal_checkers_ui_logic ${wxWidgets_LIBRARIES})
    # wxWidgets' flags apply to the app alone (not the engine, AI, storage, or tests), which is why
    # UseWxWidgets.cmake, which applies them to the whole directory, is not used.
    target_include_directories(royal_checkers SYSTEM PRIVATE ${wxWidgets_INCLUDE_DIRS})
    target_link_directories(royal_checkers PRIVATE ${wxWidgets_LIBRARY_DIRS})
    target_compile_definitions(royal_checkers PRIVATE ${wxWidgets_DEFINITIONS}
        $<$<CONFIG:Debug>:${wxWidgets_DEFINITIONS_DEBUG}>)
    target_compile_options(royal_checkers PRIVATE ${wxWidgets_CXX_FLAGS})

    target_include_directories(royal_checkers PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    # The About box shows the version from project(), so it cannot drift from the bundle's.
    target_compile_definitions(royal_checkers PRIVATE ROYAL_CHECKERS_VERSION="${PROJECT_VERSION}")

    target_compile_features(royal_checkers PRIVATE cxx_std_17)

    target_compile_options(royal_checkers PRIVATE ${ROYAL_CHECKERS_WARNING_OPTIONS})

    # Oldest macOS the bundle supports: the Homebrew wxWidgets libraries copied into it are built for
    # this release, so it cannot honestly be lower. Override at configure time if yours differ.
    set(ROYAL_CHECKERS_MIN_MACOS "27.0" CACHE STRING "Minimum macOS version written to Info.plist")

    set_target_properties(royal_checkers PROPERTIES
        OUTPUT_NAME "RoyalCheckers"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist.in"
        MACOSX_BUNDLE_BUNDLE_NAME "Royal Checkers"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.qsrahman.royalcheckers"
        MACOSX_BUNDLE_ICON_FILE "RoyalCheckers.icns"
        MACOSX_BUNDLE_COPYRIGHT "Copyright (c) 2026 Que (qsrahman). MIT License."
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    )

    # `cmake --install build --prefix <dir>` writes a self-contained RoyalCheckers.app: the Homebrew
    # libraries it uses (wxWidgets and what they depend on) are copied into Contents/Frameworks and
    # their install names are rewritten, then the bundle is signed ad hoc so it runs on Apple Silicon.
    # Ad hoc signing is not Developer ID signing and does not notarize the app (see README).
    if(APPLE)
        install(TARGETS royal_checkers BUNDLE DESTINATION .)
        install(CODE "
            # fixup_bundle needs an absolute path, and --prefix may be relative (for example dist).
            file(REAL_PATH \"\${CMAKE_INSTALL_PREFIX}/RoyalCheckers.app\" royalCheckersApp)
            include(BundleUtilities)
            fixup_bundle(\"\${royalCheckersApp}\" \"\" \"${wxWidgets_LIBRARY_DIRS};/opt/homebrew/lib\")
            execute_process(COMMAND codesign --force --deep --sign - \"\${royalCheckersApp}\"
                            RESULT_VARIABLE signResult)
            if(NOT signResult EQUAL 0)
                message(FATAL_ERROR \"codesign failed for the application bundle\")
            endif()
        ")
    endif()
endif()

if(ROYAL_CHECKERS_BUILD_TESTS)
    include(CTest)
    enable_testing()

    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
        URL_HASH SHA256=f179ec217f9b3b3f3c6e8b02d3e7eda997b49e4ce26d6b235c9053bec9c0bf9f
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_subdirectory(tests)
endif()
