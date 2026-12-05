cmake_minimum_required(VERSION 3.16)

project(TableTopWarriors
    VERSION 0.1.0
    LANGUAGES C
)
find_package(Threads REQUIRED)
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(game_core STATIC
    src/room.c
    src/game_state.c
    src/pathfinding.c
    src/combat.c
    src/session.c
    src/protocol.c
)

target_include_directories(game_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(game_core PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

add_executable(game_server
    src/main.c
    src/command_handler.c
)

# CS:APP networking library
add_library(csapp STATIC
    src/csapp.c
)

target_compile_definitions(csapp PUBLIC
    _POSIX_C_SOURCE=200809L
    _DEFAULT_SOURCE
)

target_include_directories(csapp PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(csapp PUBLIC
    Threads::Threads
)

target_link_libraries(game_server PRIVATE 
    game_core
    csapp
    Threads::Threads
)

enable_testing()

add_executable(test_room
    tests/test_room.c
)

target_link_libraries(test_room PRIVATE game_core)

add_test(
    NAME room_manager_tests
    COMMAND test_room
)

add_executable(test_game_state
    tests/test_game_state.c
)

target_link_libraries(test_game_state PRIVATE game_core)

add_test(
    NAME game_state_tests
    COMMAND test_game_state
)

add_executable(test_combat
    tests/test_combat.c
)

target_link_libraries(test_combat PRIVATE game_core)

add_test(
    NAME combat_tests
    COMMAND test_combat
)

add_executable(test_session
    tests/test_session.c
)

target_link_libraries(test_session PRIVATE game_core)

add_test(
    NAME session_tests
    COMMAND test_session
)

add_executable(test_protocol
    tests/test_protocol.c
)

target_link_libraries(test_protocol PRIVATE game_core)

add_test(
    NAME protocol_tests
    COMMAND test_protocol
)