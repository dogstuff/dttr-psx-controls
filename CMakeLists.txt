cmake_minimum_required(VERSION 3.20)

set(CMAKE_CONFIGURATION_TYPES "debug;release" CACHE STRING "Available build configurations" FORCE)

project(ps1_controls VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(DTTRSDK CONFIG QUIET)
if(NOT DTTRSDK_FOUND)
    message(FATAL_ERROR
        "Could not find the DttR SDK.\n"
        "Run ./scripts/fetch-dttr.sh on Linux/macOS/Nix, "
        "run ./scripts/fetch-dttr.ps1 on Windows, "
        "or configure with -DDTTRSDK_DIR=/path/to/dttr/sdk."
    )
endif()

get_target_property(dttr_include_dir DTTR::sidecar INTERFACE_INCLUDE_DIRECTORIES)
set(dttr_header "${dttr_include_dir}/dttr_sdk.h")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${dttr_header}")
file(STRINGS "${dttr_header}" dttr_abi_define
    REGEX "^#[ \t]*define[ \t]+DTTR_SDK_ABI_VERSION[ \t]+"
    LIMIT_COUNT 1
)
if(NOT dttr_abi_define MATCHES "DTTR_SDK_ABI_VERSION[ \t]+([0-9]+)[uU]?[ \t]*$")
    message(FATAL_ERROR "Could not read DTTR_SDK_ABI_VERSION from ${dttr_header}")
endif()
set(dttr_abi_version "${CMAKE_MATCH_1}")

add_library(ps1_controls SHARED
    src/mod.c
)

set_target_properties(ps1_controls PROPERTIES
    PREFIX ""
    OUTPUT_NAME "psx-controls-v${PROJECT_VERSION}-abiv${dttr_abi_version}"
)

target_compile_definitions(ps1_controls PRIVATE
    DTTR_SDK_ENABLE_UNSTABLE
    PSX_CONTROLS_VERSION="${PROJECT_VERSION}"
)
target_link_libraries(ps1_controls PRIVATE DTTR::sdk)
