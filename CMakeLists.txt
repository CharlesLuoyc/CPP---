cmake_minimum_required(VERSION 3.20)

project(ai_tetris_tui VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
  ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
  GIT_TAG v6.1.9
)
FetchContent_MakeAvailable(ftxui)

add_library(tetris_core
  src/tetris_game.cpp
)
target_include_directories(tetris_core PUBLIC src)
target_compile_features(tetris_core PUBLIC cxx_std_17)

add_executable(tetris
  src/main.cpp
)

target_link_libraries(tetris PRIVATE
  tetris_core
  ftxui::screen
  ftxui::dom
  ftxui::component
)

if(MSVC)
  target_compile_options(tetris_core PRIVATE /W4)
  target_compile_options(tetris PRIVATE /W4)
else()
  target_compile_options(tetris_core PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(tetris PRIVATE -Wall -Wextra -Wpedantic)
endif()
