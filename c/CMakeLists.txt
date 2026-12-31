# Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
# Licensed under the MHX SDK License 1.0.
# See LICENSE.md in the SDK root.

add_library(mhx-sdk-c STATIC
	src/midi_event.c
	src/midi_codec.c
	src/midi_reader.c
	src/midi_output.c)
add_library(MHX::SDK_C ALIAS mhx-sdk-c)
target_compile_features(mhx-sdk-c PUBLIC c_std_11)
target_include_directories(mhx-sdk-c PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(mhx-sdk-c PUBLIC MHX::Runtime)
