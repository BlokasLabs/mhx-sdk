# Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
# Licensed under the MHX SDK License 1.0.
# See LICENSE.md in the SDK root.

add_library(mhx-sdk-cpp STATIC
	src/midi_event.cpp
	src/midi_output.cpp
	src/app.cpp
	src/button.cpp
	src/utilities.cpp)
add_library(MHX::SDK_CPP ALIAS mhx-sdk-cpp)
set_target_properties(mhx-sdk-cpp PROPERTIES CXX_EXTENSIONS OFF)
target_compile_features(mhx-sdk-cpp PUBLIC cxx_std_20)
target_compile_options(mhx-sdk-cpp PRIVATE
	-fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-c++-static-destructors)
target_include_directories(mhx-sdk-cpp
	PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
	PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../c/src")
target_link_libraries(mhx-sdk-cpp PUBLIC MHX::SDK_C)
