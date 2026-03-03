# Core library (moteur de jeu, sans main) — F11 + F7
add_library(bridge_core STATIC
    core/card.c
    core/player.c
    core/random.c
    core/sort.c
    core/game.c
    core/history.c
)

target_include_directories(bridge_core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

# Exécutable principal (CLI)
add_executable(bridge
    main.c
    ui/cli/shell.c
    ui/utils/utils.c
)

target_include_directories(bridge PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(bridge
    bridge_core
    ${GTK4_LIBRARIES}
)

if(READLINE_LIB)
    target_link_libraries(bridge ${READLINE_LIB})
    add_definitions(-DHAVE_READLINE)
endif()

if(TENSORFLOW_LIB)
    target_link_libraries(bridge ${TENSORFLOW_LIB})
    add_definitions(-DHAVE_TENSORFLOW)
endif()
