cmake_minimum_required(VERSION 3.16)
project(film_roll LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(film_roll_core STATIC
    src/image.c
    src/rng.c
    src/file_list.c
    src/filters.c
    src/recipe.c
    src/pipeline.c
)

target_include_directories(film_roll_core
    PUBLIC src
    SYSTEM PRIVATE third_party/stb third_party/jsmn
)

target_compile_definitions(film_roll_core PRIVATE _POSIX_C_SOURCE=200809L)
target_compile_options(film_roll_core PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(film_roll_core PUBLIC m)

add_executable(film_roll src/main.c)
target_link_libraries(film_roll PRIVATE film_roll_core)
target_compile_definitions(film_roll PRIVATE _POSIX_C_SOURCE=200809L)
target_compile_options(film_roll PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()

add_executable(test_core tests/test_core.c)
target_link_libraries(test_core PRIVATE film_roll_core)
target_compile_options(test_core PRIVATE -Wall -Wextra -Wpedantic)

add_test(
    NAME test_core
    COMMAND test_core ${CMAKE_CURRENT_SOURCE_DIR}/recipes/example_recipe.json
)
