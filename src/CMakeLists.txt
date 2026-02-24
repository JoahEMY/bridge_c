# Core library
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
