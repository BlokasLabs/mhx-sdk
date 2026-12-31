# Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
# Licensed under the MHX SDK License 1.0.
# See LICENSE.md in the SDK root.

cmake_minimum_required(VERSION 3.22)

set(MHX_PROJECT_NAME midi-interface)
set(MHX_PROJECT_UUID ecdaad78-7094-4490-881d-6e775c57c29b)
set(MHX_PROJECT_USB_INPUTS 4)
set(MHX_PROJECT_USB_OUTPUTS 4)

project(${MHX_PROJECT_NAME} LANGUAGES C CXX)
find_package(MHX CONFIG REQUIRED)

mhx_add_app(${MHX_PROJECT_NAME}
	NAME "${MHX_PROJECT_NAME}"
	VERSION "0.1"
	UUID "${MHX_PROJECT_UUID}"
	USB_MIDI_INPUTS ${MHX_PROJECT_USB_INPUTS}
	USB_MIDI_OUTPUTS ${MHX_PROJECT_USB_OUTPUTS}
	SOURCES main.cpp)
