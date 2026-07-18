cmake_minimum_required(VERSION 3.10)
project(midi-piano C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2 -Wall -Wextra")

find_package(PkgConfig REQUIRED)
pkg_check_modules(RTMIDI REQUIRED rtmidi)
pkg_check_modules(SMF REQUIRED smf)
pkg_check_modules(FLUIDSYNTH REQUIRED fluidsynth)
pkg_check_modules(SDL2 REQUIRED sdl2)

set(SOURCES
    src/main.c
    src/midi_input.c
    src/midi_file.c
    src/synth.c
    src/game.c
    src/ui.c
    src/config.c
)

add_executable(midi-piano ${SOURCES})

target_include_directories(midi-piano PRIVATE
    src
    ${RTMIDI_INCLUDE_DIRS}
    ${SMF_INCLUDE_DIRS}
    ${FLUIDSYNTH_INCLUDE_DIRS}
    ${SDL2_INCLUDE_DIRS}
)
target_link_libraries(midi-piano
    ${RTMIDI_LIBRARIES}
    ${SMF_LIBRARIES}
    ${FLUIDSYNTH_LIBRARIES}
    ${SDL2_LIBRARIES}
    pthread
    m
)

# Tests
enable_testing()

add_executable(test_game test/test_game.c src/game.c)
target_link_libraries(test_game m)
add_test(NAME game COMMAND test_game)

add_executable(test_midi_file test/test_midi_file.c src/midi_file.c)
target_include_directories(test_midi_file PRIVATE src ${SMF_INCLUDE_DIRS})
target_link_libraries(test_midi_file ${SMF_LIBRARIES} m)
add_test(NAME midi_file COMMAND test_midi_file
         WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
