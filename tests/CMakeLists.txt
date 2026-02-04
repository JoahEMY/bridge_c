# GoogleTest setup
find_package(GTest REQUIRED)

# Enable testing
enable_testing()

# Test for shuffle algorithms (F7)
add_executable(test_shuffle test_shuffle.cpp)
target_link_libraries(test_shuffle 
    bridge_core 
    GTest::gtest 
    GTest::gtest_main
    pthread
)
add_test(NAME ShuffleTests COMMAND test_shuffle)
