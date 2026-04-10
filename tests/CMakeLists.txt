# BINDIR allows CLI tests to find the bridge executable at runtime
add_compile_definitions(BINDIR="${CMAKE_BINARY_DIR}")

# Test for shuffle algorithms (F7)
add_executable(test_shuffle test_shuffle.cpp)
target_link_libraries(test_shuffle
    bridge_core
    GTest::gtest
    GTest::gtest_main
    pthread
)
add_test(NAME ShuffleTests COMMAND test_shuffle)

# Test for card functions (F11)
add_executable(test_card test_card.cpp)
target_link_libraries(test_card
    bridge_core
    GTest::gtest
    GTest::gtest_main
    pthread
)
add_test(NAME test_card COMMAND test_card)

# Test for game engine (F11)
add_executable(test_game test_game.cpp)
target_link_libraries(test_game
    bridge_core
    GTest::gtest_main
)
add_test(NAME test_game COMMAND test_game)

# Tests for history section (F25)
add_executable(test_history test_history.cpp)
target_link_libraries(test_history
    bridge_core
    GTest::gtest_main
)
gtest_discover_tests(test_history)

# Tests for parsing section
add_executable(test_parsing test_parsing.cpp)
target_link_libraries(test_parsing
    bridge_utils
    bridge_ui_cli
    bridge_core
    GTest::gtest_main
)
gtest_discover_tests(test_parsing)

# Tests for save/load functionality
add_executable(test_save test_save.cpp)
target_link_libraries(test_save PRIVATE bridge_core GTest::gtest_main)
gtest_discover_tests(test_save)

# Tests for full save/load integration
add_executable(test_save_load test_save_load.cpp)
target_link_libraries(test_save_load PRIVATE bridge_core GTest::gtest_main)
gtest_discover_tests(test_save_load)

# Tests for command section
add_executable(test_command test_command.cpp)
target_link_libraries(test_command
    bridge_ui_cli
    bridge_utils
    bridge_core
    bridge_ai
    GTest::gtest_main
)
add_test(NAME test_command COMMAND test_command)

# Tests for shell section
add_executable(test_shell test_shell.cpp)
target_link_libraries(test_shell
    bridge_ui_cli
    bridge_utils
    bridge_core
    bridge_network
    bridge_ai
    GTest::gtest_main
    ${GTK4_LIBRARIES}
    readline
)
add_test(NAME test_shell COMMAND test_shell)

# Tests for bidding logic (F37)
add_executable(test_bidding test_bidding.cpp)
target_link_libraries(test_bidding
    bridge_core
    GTest::gtest_main
)
add_test(NAME test_bidding COMMAND test_bidding)

# Tests for undo/redo (F13)
add_executable(test_undo_redo test_undo_redo.cpp)
target_link_libraries(test_undo_redo PRIVATE bridge_core GTest::gtest_main)
add_test(NAME test_undo_redo COMMAND test_undo_redo)

# Tests for network client
add_executable(test_client test_client.cpp)
target_link_libraries(test_client
    bridge_network
    bridge_core
    bridge_ui_cli
    bridge_utils
    bridge_ai
    GTest::gtest_main
    readline
)
add_test(NAME test_client COMMAND test_client)

# Tests for network server
add_executable(test_server test_server.cpp)
target_link_libraries(test_server
    bridge_network
    bridge_core
    bridge_ui_cli
    bridge_ui_gui
    bridge_utils
    bridge_ai
    GTest::gtest_main
    ${GTK4_LIBRARIES}
)
add_test(NAME test_server COMMAND test_server)

# Integration tests for network (real sockets, localhost)
add_executable(test_network_integration test_network_integration.cpp)
target_link_libraries(test_network_integration
    bridge_network
    bridge_core
    bridge_ui_cli
    bridge_ui_gui
    bridge_utils
    bridge_ai
    GTest::gtest_main
    ${GTK4_LIBRARIES}
    pthread
)
add_test(NAME test_network_integration COMMAND test_network_integration)

# Tests for AI module (F29-F37)
add_executable(test_ai test_ai.cpp)
target_link_libraries(test_ai
    bridge_ai
    bridge_utils
    bridge_core
    GTest::gtest_main
)
add_test(NAME test_ai COMMAND test_ai)

# Advanced integration tests for AI coverage
add_executable(test_ai_advanced test_ai_advanced.cpp)
target_link_libraries(test_ai_advanced
    bridge_ai
    bridge_utils
    bridge_core
    GTest::gtest_main
)
add_test(NAME test_ai_advanced COMMAND test_ai_advanced)

add_executable(test_gui test_gui.cpp)
target_link_libraries(test_gui
    bridge_ui_gui # Remplace par le nom exact de ta cible GUI si tu l'as nommée autrement
    bridge_core
    bridge_utils
    GTest::gtest_main
    ${GTK4_LIBRARIES} # Indispensable pour compiler les fonctions GTK
    pthread
)
add_test(NAME test_gui COMMAND test_gui)

add_executable(test_gui_main test_gui_main.cpp)
target_link_libraries(test_gui_main
    bridge_ui_gui # Remplace par le nom exact de ta cible GUI si tu l'as nommée autrement
    bridge_core
    bridge_utils
    GTest::gtest_main
    ${GTK4_LIBRARIES} # Indispensable pour compiler les fonctions GTK
    pthread
)
add_test(NAME test_gui_main COMMAND test_gui_main)

add_executable(test_network_cli test_network_cli.cpp)
target_link_libraries(test_network_cli
    bridge_ui_cli
    bridge_network
    bridge_ai
    bridge_core
    bridge_utils
    GTest::gtest_main
    readline
    PkgConfig::GTK4
    pthread
)
add_test(NAME test_network_cli COMMAND test_network_cli)
