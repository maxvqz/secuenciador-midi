cmake_minimum_required(VERSION 3.20)

project(secuenciador_midi LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "El prototipo de audio requiere Windows y WASAPI.")
endif()

find_package(Threads REQUIRED)

add_executable(prototipo_audio
    src/main.cpp
    src/app/standalone_player.cpp
    src/audio/wasapi_output.cpp
    src/core/phrase_generator.cpp
    src/ui/win32_sequencer_window.cpp
)

target_compile_features(prototipo_audio PRIVATE cxx_std_17)
target_include_directories(prototipo_audio PRIVATE src)
target_compile_definitions(prototipo_audio PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _WIN32_WINNT=0x0601
)
if(MSVC)
    target_compile_options(prototipo_audio PRIVATE /W4 /permissive-)
else()
    target_compile_options(prototipo_audio PRIVATE -Wall -Wextra -Wpedantic)
endif()
target_link_libraries(prototipo_audio PRIVATE ole32 uuid user32 gdi32 Threads::Threads)
