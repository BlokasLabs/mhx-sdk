# Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
# Licensed under the MHX SDK License 1.0.
# See LICENSE.md in the SDK root.

cmake_minimum_required(VERSION 3.22)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
	project(MHXSDK LANGUAGES NONE)
	message(FATAL_ERROR "Run mhx dev build in examples/ or in a Midihub App project.")
endif()

# Match the application's size optimization even when CMake defaults to -Os.
if(CMAKE_C_COMPILER_ID STREQUAL "Clang")
	add_compile_options("$<$<CONFIG:MinSizeRel>:-Oz>")
endif()

add_subdirectory(c)
if(CMAKE_CXX_COMPILER_LOADED)
	add_subdirectory(cpp)
	add_library(MHX::SDK ALIAS mhx-sdk-cpp)
else()
	add_library(MHX::SDK ALIAS mhx-sdk-c)
endif()

# Allow tooling to build the selected libraries without building an app.
add_custom_target(mhx-sdk)
add_dependencies(mhx-sdk MHX::SDK)
