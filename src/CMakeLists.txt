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

add_library(bridge_utils STATIC
    utils/utils.c
    utils/config.c
    utils/i18n.c
)

add_library(bridge_ui_cli STATIC
    ui/cli/command.c
    ui/cli/network_cli.c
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

add_library(bridge_network STATIC
    network/client.c
    network/server.c
)

# 1. On définit le dossier include UNE SEULE FOIS, sur la lib de base
target_include_directories(bridge_core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

# 2. Les autres libs héritent de bridge_core, donc elles ont automatiquement accès à include/
target_link_libraries(bridge_core PUBLIC bridge_utils PkgConfig::GTK4)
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
    bridge_ai
    bridge_ui_gui
    bridge_utils
    bridge_network
    bridge_core
    ${GTK4_LIBRARIES}
    readline
    m
)

target_compile_definitions(bridge PRIVATE HAVE_READLINE)

# --- F3: Internationalisation (i18n) ---
# On Linux with glibc, gettext is part of libc — no extra linking needed.
# find_package(Intl) handles other platforms (macOS, etc.) automatically.
find_package(Intl)
if(Intl_FOUND)
    target_link_libraries(bridge PRIVATE Intl::Intl)
    target_link_libraries(bridge_utils PRIVATE Intl::Intl)
endif()

# Path where compiled .mo files will be placed at build time
set(LOCALEDIR "${CMAKE_BINARY_DIR}/locale")
target_compile_definitions(bridge PRIVATE LOCALEDIR="${LOCALEDIR}")

# Compile .po → .mo for each supported language
find_program(MSGFMT_EXECUTABLE msgfmt)
if(MSGFMT_EXECUTABLE)
    set(SUPPORTED_LOCALES fr)
    foreach(LOCALE ${SUPPORTED_LOCALES})
        set(PO_FILE  "${CMAKE_SOURCE_DIR}/locale/${LOCALE}/LC_MESSAGES/bridge.po")
        set(MO_DIR   "${LOCALEDIR}/${LOCALE}/LC_MESSAGES")
        set(MO_FILE  "${MO_DIR}/bridge.mo")

        file(MAKE_DIRECTORY "${MO_DIR}")
        add_custom_command(
            OUTPUT  "${MO_FILE}"
            COMMAND ${MSGFMT_EXECUTABLE} -o "${MO_FILE}" "${PO_FILE}"
            DEPENDS "${PO_FILE}"
            COMMENT "Compiling translation: ${LOCALE}"
            VERBATIM
        )
        list(APPEND MO_FILES "${MO_FILE}")
    endforeach()

    add_custom_target(translations ALL DEPENDS ${MO_FILES})
    add_dependencies(bridge translations)
else()
    message(WARNING "msgfmt not found — translations will not be compiled. "
                    "Install gettext to enable i18n support.")
endif()

if(TENSORFLOW_LIB)
    target_link_libraries(bridge ${TENSORFLOW_LIB})
    add_definitions(-DHAVE_TENSORFLOW)
endif()

configure_file(ui/gui/style/style.css style/style.css COPYONLY)