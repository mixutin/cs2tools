cmake_minimum_required(VERSION 3.26)
project(cs2tools LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

if(MSVC)
  add_compile_options(/W4 /permissive- /GR- /EHs-c- /GS- /Oi /Ob2 /Ot /sdl-)
  add_link_options(/DEBUG:NONE /OPT:REF /OPT:ICF)
endif()

include(FetchContent)
FetchContent_Declare(
  imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG        v1.91.4
  GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(imgui)
set(IMGUI_DIR ${imgui_SOURCE_DIR} CACHE INTERNAL "imgui source dir")

add_subdirectory(loader)
add_subdirectory(core)
