cmake_minimum_required(VERSION 3.20)
project(SynthTube LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_SHARED_LIBS "Build shared libs" OFF)

# SDL2 discovery: config first (vcpkg), then pkg-config (Linux), then SDL2_ROOT hint.
find_package(SDL2 CONFIG QUIET)
if(NOT SDL2_FOUND)
  find_package(PkgConfig QUIET)
  if(PKG_CONFIG_FOUND)
    pkg_check_modules(SDL2 REQUIRED sdl2)
    if(SDL2_FOUND)
      message(STATUS "Using SDL2 via pkg-config")
      set(SDL2_INCLUDE_DIRS ${SDL2_INCLUDE_DIRS})
      set(SDL2_LIBRARIES ${SDL2_LIBRARIES})
    endif()
  endif()
endif()

if(NOT SDL2_FOUND)
  if(DEFINED SDL2_ROOT)
    message(STATUS "Trying SDL2_ROOT at ${SDL2_ROOT}")
    find_path(SDL2_INCLUDE_DIR SDL.h PATHS ${SDL2_ROOT}/include ${SDL2_ROOT}/include/SDL2)
    find_library(SDL2_LIBRARY NAMES SDL2 SDL2main PATHS ${SDL2_ROOT}/lib ${SDL2_ROOT}/lib/x64 ${SDL2_ROOT}/lib64)
    if(SDL2_INCLUDE_DIR AND SDL2_LIBRARY)
      set(SDL2_FOUND TRUE)
      set(SDL2_INCLUDE_DIRS ${SDL2_INCLUDE_DIR})
      set(SDL2_LIBRARIES ${SDL2_LIBRARY})
    endif()
  endif()
endif()

if(NOT SDL2_FOUND)
  message(FATAL_ERROR "SDL2 not found. On Linux: sudo apt-get install libsdl2-dev pkg-config. On Windows (MSVC): use vcpkg and pass -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake")
endif()

add_library(kissfft INTERFACE)
target_include_directories(kissfft INTERFACE third_party)

add_library(stb_vorbis STATIC third_party/stb_vorbis.c)
target_include_directories(stb_vorbis PUBLIC third_party)

add_executable(SynthTube
  src/main.cpp
  src/utils.h
  src/audio.h src/audio.cpp
  src/analyzer.h src/analyzer.cpp
  src/chart.h src/chart.cpp
  src/entities.h src/entities.cpp
  src/game.h src/game.cpp
  src/renderer.h src/renderer.cpp
  src/persistence.h src/persistence.cpp
  src/ui.h src/ui.cpp
)

target_include_directories(SynthTube PRIVATE ${SDL2_INCLUDE_DIRS} third_party)
target_link_libraries(SynthTube PRIVATE ${SDL2_LIBRARIES} kissfft stb_vorbis)
if(MSVC)
  target_compile_options(SynthTube PRIVATE /W4 /permissive-)
else()
  target_compile_options(SynthTube PRIVATE -Wall -Wextra -Wpedantic)
endif()
