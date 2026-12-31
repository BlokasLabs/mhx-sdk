# Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
# Licensed under the MHX SDK License 1.0.
# See LICENSE.md in the SDK root.

cmake_minimum_required(VERSION 3.22)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_LIST_DIR)
	project(MHXExamples LANGUAGES C CXX)
	# Test this SDK checkout when building its examples in place.
	if(NOT MHX_SDK_SOURCE_DIR AND EXISTS "${CMAKE_CURRENT_LIST_DIR}/../sdk.json")
		get_filename_component(MHX_SDK_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
	endif()
	find_package(MHX CONFIG REQUIRED)
endif()

# Include each project in its own scope, keeping a single build directory and target list.
function(mhx_example folder)
	include("${CMAKE_CURRENT_LIST_DIR}/${folder}/CMakeLists.txt")
endfunction()

if(CMAKE_CXX_COMPILER_LOADED)
	mhx_example(cpp/button-gestures)
	mhx_example(cpp/serial-midi-thru)
	mhx_example(cpp/midi-route)
	mhx_example(cpp/velocity-limit)
	mhx_example(cpp/transpose)
	mhx_example(cpp/cpp-self-test)
endif()

mhx_example(c/button-gestures)
mhx_example(c/velocity-limit)
mhx_example(c/hello)
mhx_example(c/logging)
mhx_example(c/scheduled-output)
mhx_example(c/midi-route)
mhx_example(c/midi-self-test)
mhx_example(c/running-status)
mhx_example(c/serial-midi-thru)
mhx_example(c/led-demo)
mhx_example(c/event-loop)
mhx_example(c/preset)
mhx_example(c/clear-on-install)
