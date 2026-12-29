cmake_minimum_required(VERSION 3.20)

project(RoyalCheckers
    VERSION 0.1.0
    DESCRIPTION "American/English Checkers for macOS"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ROYAL_CHECKERS_BUILD_TESTS "Build unit tests" ON)

if(APPLE)
    set(CMAKE_MACOSX_BUNDLE ON)
endif()

find_package(wxWidgets 3.2 REQUIRED COMPONENTS core base)
include(${wxWidgets_USE_FILE})

add_executable(royal_checkers
    MACOSX_BUNDLE
    src/main.cpp
)

target_link_libraries(royal_checkers PRIVATE ${wxWidgets_LIBRARIES})

target_include_directories(royal_checkers PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_features(royal_checkers PRIVATE cxx_std_17)

if(MSVC)
    target_compile_options(royal_checkers PRIVATE /W4)
else()
    target_compile_options(royal_checkers PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wsign-conversion
    )
endif()

set_target_properties(royal_checkers PROPERTIES
    OUTPUT_NAME "RoyalCheckers"
    MACOSX_BUNDLE_BUNDLE_NAME "Royal Checkers"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.qsrahman.royalcheckers"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
)

if(ROYAL_CHECKERS_BUILD_TESTS)
    include(CTest)
    enable_testing()

    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_subdirectory(tests)
endif()
