# Core library (moteur de jeu, sans main) — F11 + F7
add_library(bridge_core STATIC
    core/card.c
    core/player.c
    core/random.c
    core/sort.c
    core/game.c
    core/history.c
    core/bidding.c
)

add_library(bridge_ui_utils STATIC
    ui/utils/utils.c
)

add_library(bridge_ui_cli STATIC
    ui/cli/command.c
    ui/cli/shell.c
)

target_include_directories(bridge_core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

target_include_directories(bridge_ui_utils PUBLIC
    ${CMAKE_SOURCE_DIR}/include/cli
)

target_include_directories(bridge_ui_cli PUBLIC
    ${CMAKE_SOURCE_DIR}/include/cli
)

# Exécutable principal (CLI)
add_executable(bridge
    main.c
    ui/cli/shell.c
    ui/cli/command.c
    ui/utils/utils.c
)

target_include_directories(bridge PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

# On force le linkage de readline (shell.c l'utilise inconditionnellement)
target_link_libraries(bridge
    bridge_core
    bridge_ui_cli
    ${GTK4_LIBRARIES}
    readline
)
target_compile_definitions(bridge PRIVATE HAVE_READLINE)

if(TENSORFLOW_LIB)
    target_link_libraries(bridge ${TENSORFLOW_LIB})
    add_definitions(-DHAVE_TENSORFLOW)
endif()
