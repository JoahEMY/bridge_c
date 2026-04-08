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
    ui/utils/config.c
)

add_library(bridge_ui_cli STATIC
    ui/cli/command.c
    ui/cli/shell.c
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

target_link_libraries(bridge_ai
    bridge_core
    m        # math.h pour sqrtf() et logf() dans ismcts.c
)

add_library(bridge_ui_gui STATIC
    ui/gui/gui.c
    ui/gui/window.c
    ui/gui/game_area.c
    ui/gui/bidding_table.c
    ui/gui/info_area.c
    ui/gui/network_gui.c
    ui/gui/command.c
)
target_include_directories(bridge_ai PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

target_include_directories(bridge_core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

# 2. Les autres libs héritent de bridge_core, donc elles ont automatiquement accès à include/
target_link_libraries(bridge_ui_utils PRIVATE bridge_core PkgConfig::GTK4)
target_link_libraries(bridge_ui_cli PRIVATE bridge_core)
target_link_libraries(bridge_ui_gui PRIVATE bridge_core PkgConfig::GTK4)

# 3. On crée l'exécutable
add_executable(bridge
    main.c
    ui/cli/shell.c
    ui/cli/command.c
    ui/utils/config.c
    ui/utils/utils.c
    network/server.c
    network/client.c
)

# 4. On le lie. Il hérite automatiquement de include/ via ses dépendances !
target_link_libraries(bridge PRIVATE
    bridge_core
    bridge_ui_cli
    bridge_ai
    bridge_ui_gui
    ${GTK4_LIBRARIES}
    readline
    m
)

target_compile_definitions(bridge PRIVATE HAVE_READLINE)

if(TENSORFLOW_LIB)
    target_link_libraries(bridge ${TENSORFLOW_LIB})
    add_definitions(-DHAVE_TENSORFLOW)
endif()

configure_file(ui/gui/style/style.css style/style.css COPYONLY)