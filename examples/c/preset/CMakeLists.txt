# Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
# Licensed under the MHX SDK License 1.0.
# See LICENSE.md in the SDK root.

cmake_minimum_required(VERSION 3.22)

set(MHX_PROJECT_NAME preset)
set(MHX_PROJECT_UUID 39a591c0-15cf-4bb5-b968-692929aae903)
set(MHX_PROJECT_USB_INPUTS 4)
set(MHX_PROJECT_USB_OUTPUTS 4)
set(MHX_PROJECT_TITLE "Preset")

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_LIST_DIR)
	project(${MHX_PROJECT_NAME} LANGUAGES C)
	find_package(MHX CONFIG REQUIRED)
else()
	set(MHX_PROJECT_USB_INPUTS ${MHX_APP_USB_MIDI_INPUTS})
	set(MHX_PROJECT_USB_OUTPUTS ${MHX_APP_USB_MIDI_OUTPUTS})
endif()

# Both versions share one identity so v2 can migrate data saved by v1.
foreach(version 1 2)
	mhx_add_app(${MHX_PROJECT_NAME}-v${version}
		NAME "${MHX_PROJECT_TITLE}"
		VERSION "0.${version}"
		UUID "${MHX_PROJECT_UUID}"
		USB_MIDI_INPUTS ${MHX_PROJECT_USB_INPUTS}
		USB_MIDI_OUTPUTS ${MHX_PROJECT_USB_OUTPUTS}
		STORAGE_BYTES 32768
		STORAGE_MODE RECORDS
		STORAGE_VERSION ${version}
		CLEAR_STORAGE_ON_INSTALL OFF
		SOURCES "${CMAKE_CURRENT_LIST_DIR}/main.c")
	target_compile_definitions(${MHX_PROJECT_NAME}-v${version} PRIVATE PRESET_VERSION=${version})
endforeach()
