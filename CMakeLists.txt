cmake_minimum_required(VERSION 3.10)
project(BridgeGame C CXX)

# --- Configuration du Standard C11 ---
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# --- Options de compilation ---
add_compile_options(-Wall -Wextra -Werror -g)

# --- Inclusion des répertoires ---
include_directories(Include)

# --- Sous-répertoires ---
add_subdirectory(src)
add_subdirectory(tests)