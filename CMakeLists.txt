cmake_minimum_required(VERSION 3.10)
project(BridgeGame C CXX)  # C++ ajouté pour GoogleTest

# --- Configuration du Standard C11 ---
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# --- Options de compilation ---
add_compile_options(-Wall -Wextra -Werror -g)

# --- Inclusion des répertoires ---
include_directories(include)

# --- Sous-répertoires ---
# On sépare la logique (librairie) de l'exécutable pour faciliter les tests
add_subdirectory(src)
add_subdirectory(tests)

# --- Intégration de clang-format ---
file(GLOB_RECURSE ALL_SOURCE_FILES *.c *.h)
add_custom_target(format
    COMMAND clang-format -i ${ALL_SOURCE_FILES}
    COMMENT "Formatting code with clang-format (GNU Style)"
)
