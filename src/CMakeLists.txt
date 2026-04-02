# Core library (game engine, without main) — F11 + F7
add_library(bridge_core STATIC
    core/card.c
    core/player.c
    core/random.c
    core/sort.c
    core/game.c
    core/history.c
    core/bidding.c
    core/save.c
    core/format.c
)

add_library(bridge_ui_utils STATIC
    ui/utils/utils.c
)

add_library(bridge_ui_cli STATIC
    ui/cli/command.c
    ui/cli/shell.c
    ui/cli/config.c
)
add_library(bridge_ai STATIC
    ai/ai.c
    ai/ai_view.c

    ai/heuristic.c
    ai/opportunist.c
    ai/defensive.c
    ai/strategist.c

    ai/determinization.c

    ai/search_config.c
    ai/expectiminimax.c
    ai/iterative.c
    ai/pimc.c
    ai/ismcts.c

    ai/bid_eval.c
    ai/bid_strategy.c
    ai/auction.c
)
target_include_directories(bridge_ai PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(bridge_ai
    bridge_core
    m        # math.h pour sqrtf() et logf() dans ismcts.c
)
target_include_directories(bridge_core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

target_include_directories(bridge_ui_utils PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

target_include_directories(bridge_ui_cli PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

# Main executable (CLI)
add_executable(bridge
    main.c
    ui/cli/shell.c
    ui/cli/command.c
    ui/cli/config.c
    ui/utils/utils.c
)

target_include_directories(bridge PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

# Force readline linkage (shell.c uses it unconditionally)
target_link_libraries(bridge
    bridge_core
    bridge_ui_cli
    bridge_ai 
    ${GTK4_LIBRARIES}
    readline
    m
)
target_compile_definitions(bridge PRIVATE HAVE_READLINE)

if(TENSORFLOW_LIB)
    target_link_libraries(bridge ${TENSORFLOW_LIB})
    add_definitions(-DHAVE_TENSORFLOW)
endif()
