# Core library - F6/F7 only
add_library(bridge_core STATIC
    core/random.c
    core/sort.c
    core/card.c
)

target_include_directories(bridge_core PUBLIC
    ${CMAKE_SOURCE_DIR}/Include
)
