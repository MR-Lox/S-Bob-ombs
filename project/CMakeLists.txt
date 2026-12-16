# scott_pilgrim - ReXGlue Recompiled Project
#
# The SDK package provides rexglue_project and the rexglue_setup_* functions.

cmake_minimum_required(VERSION 3.25)
project(scott_pilgrim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (REXSDK_DIR)
  add_subdirectory("${REXSDK_DIR}" rexglue-sdk)
else ()
  find_package(rexglue 0.15.0 REQUIRED CONFIG)
endif ()
rexglue_project(scott_pilgrim OUTPUT_DIR generated/default)

# Host sources. src/main.cpp stays on the executable.
set(SCOTTPILGRIM_HOST_SOURCES src/scott_pilgrim_hooks.cpp src/options_menu.cpp)

# OBJECT and never STATIC, an archive drops the REX_EXPORT symbols.
add_library(scott_pilgrim_common OBJECT ${SCOTTPILGRIM_HOST_SOURCES})
rexglue_setup_host_library(scott_pilgrim_common)

if (WIN32)
  add_executable(scott_pilgrim WIN32 src/main.cpp)
else ()
  add_executable(scott_pilgrim src/main.cpp)
endif ()

rexglue_setup_target(scott_pilgrim)
target_link_libraries(scott_pilgrim PRIVATE scott_pilgrim_common)
