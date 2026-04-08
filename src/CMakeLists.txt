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
    ui/cli/network_cli.c
    ui/cli/shell.c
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

add_library(bridge_network STATIC
    network/client.c
    network/server.c
)

# 1. On définit le dossier include UNE SEULE FOIS, sur la lib de base
target_include_directories(bridge_core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

# 2. Les autres libs héritent de bridge_core, donc elles ont automatiquement accès à include/
target_link_libraries(bridge_ui_utils PRIVATE bridge_core PkgConfig::GTK4)
target_link_libraries(bridge_ui_cli PRIVATE bridge_core)
target_link_libraries(bridge_network PRIVATE bridge_core)
target_link_libraries(bridge_ui_gui PRIVATE bridge_core PkgConfig::GTK4)

# 3. On crée l'exécutable
add_executable(bridge
    main.c
)

# 4. On le lie. Il hérite automatiquement de include/ via ses dépendances !
target_link_libraries(bridge PRIVATE
    bridge_ui_cli
    bridge_ui_gui
    bridge_ui_utils
    bridge_network
    bridge_core
    ${GTK4_LIBRARIES}
    readline
)

target_compile_definitions(bridge PRIVATE HAVE_READLINE)

if(TENSORFLOW_LIB)
    target_link_libraries(bridge ${TENSORFLOW_LIB})
    add_definitions(-DHAVE_TENSORFLOW)
endif()

configure_file(ui/gui/style/style.css style/style.css COPYONLY)