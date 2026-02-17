# GoogleTest setup
find_package(GTest REQUIRED)

# Enable testing
enable_testing()

# Test for card functions (F11)
add_executable(test_card test_card.cpp)
target_link_libraries(test_card 
    bridge_core 
    GTest::gtest 
    GTest::gtest_main
)

# Test for game engine
add_executable(test_game test_game.cpp)
target_link_libraries(test_game
    bridge_core
    GTest::gtest
    GTest::gtest_main
    pthread
)
add_test(NAME CardTests COMMAND test_card)
