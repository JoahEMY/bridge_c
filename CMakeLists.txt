cmake_minimum_required(VERSION 3.10)
project(BridgeGame C)

# --- Configuration du Standard C11 ---
set(CMAKE_C_STANDARD 11) # [cite: 15]
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# --- Options de compilation ---
# On active les warnings pour garantir un code sans crash [Besoin 1.1]
add_compile_options(-Wall -Wextra -Werror -g)

# --- Recherche des dépendances ---
find_package(PkgConfig REQUIRED)

# 1. LibGtk 4.x pour l'interface graphique [Besoin 1.13]
# note : pkg_check_module est là parce que gtk4 est un ÉNORME module
pkg_check_modules(GTK4 REQUIRED gtk4)

# 2. GNU Readline pour le shell interactif [Besoin 1.5]
find_library(READLINE_LIB readline)

# 3. Gettext pour l'internationalisation [Besoin 1.14]
find_package(Gettext REQUIRED)

# 4. TensorFlow C API pour l'IA [Besoin 1.15]
find_library(TENSORFLOW_LIB tensorflow)

# --- Inclusion des répertoires ---
include_directories(include)
include_directories(${GTK4_INCLUDE_DIRS})

# --- Sous-répertoires ---
# On sépare la logique (librairie) de l'exécutable pour faciliter les tests [cite: 35]
add_subdirectory(src)
add_subdirectory(tests) # [cite: 50]

# Récupère récursivement tous les .c dans src/
file(GLOB_RECURSE BRIDGE_SOURCES src/*.c)

# On crée l'exécutable avec cette liste
add_executable(bridge ${BRIDGE_SOURCES})

# On ne lie que ce qui est trouvé
target_link_libraries(bridge ${GTK4_LIBRARIES})

if(READLINE_LIB)
    target_link_libraries(bridge ${READLINE_LIB})
    add_definitions(-DHAVE_READLINE)
endif()

if(TENSORFLOW_LIB)
    target_link_libraries(bridge ${TENSORFLOW_LIB})
    add_definitions(-DHAVE_TENSORFLOW)
endif()

# --- Intégration de clang-format ---
file(GLOB_RECURSE ALL_SOURCE_FILES *.c *.h)
add_custom_target(format
    COMMAND clang-format -i ${ALL_SOURCE_FILES}
    COMMENT "Formatting code with clang-format (GNU Style)"
)