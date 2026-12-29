add_executable(royal_checkers_tests
    ai_tests.cpp
    ai_worker_tests.cpp
    board_layout_tests.cpp
    board_tests.cpp
    game_setup_tests.cpp
    game_tests.cpp
    game_text_tests.cpp
    move_selector_tests.cpp
    persistence_tests.cpp
    rules_tests.cpp
    settings_tests.cpp
    slide_timing_tests.cpp
    sound_tests.cpp
    statistics_tests.cpp
)

target_link_libraries(royal_checkers_tests PRIVATE royal_checkers_storage royal_checkers_ui_logic GTest::gtest_main)
target_compile_features(royal_checkers_tests PRIVATE cxx_std_17)
target_compile_options(royal_checkers_tests PRIVATE ${ROYAL_CHECKERS_WARNING_OPTIONS})

include(GoogleTest)
gtest_discover_tests(royal_checkers_tests)

target_compile_definitions(royal_checkers_tests PRIVATE ROYAL_CHECKERS_ASSET_DIR="${CMAKE_SOURCE_DIR}/assets")
target_compile_definitions(royal_checkers_tests PRIVATE ROYAL_CHECKERS_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
