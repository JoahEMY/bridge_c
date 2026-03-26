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

target_include_directories(bridge_core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

# Exécutable principal (CLI)
add_executable(bridge
    main.c
    ui/cli/shell.c
    ui/utils/utils.c
    network/server.c
    network/client.c
)

target_include_directories(bridge PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

# On force le linkage de readline (shell.c l'utilise inconditionnellement)
target_link_libraries(bridge
    bridge_core
    ${GTK4_LIBRARIES}
    readline
)
target_compile_definitions(bridge PRIVATE HAVE_READLINE)

if(TENSORFLOW_LIB)
    target_link_libraries(bridge ${TENSORFLOW_LIB})
    add_definitions(-DHAVE_TENSORFLOW)
endif()
