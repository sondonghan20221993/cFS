cmake_minimum_required(VERSION 3.20)

project(cansat_cfs_apps C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

option(BUILD_TELEMETRY_APP "Build telemetry_app" ON)
option(BUILD_MAVLINK_BRIDGE_APP "Build mavlink_bridge_app" ON)

set(CFS_CORE_INCLUDE_DIR "" CACHE PATH "Path to cFS core include directory containing cfe.h/common_types.h")
set(CFS_LOCAL_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/include")

if(NOT CFS_CORE_INCLUDE_DIR)
    message(WARNING "CFS_CORE_INCLUDE_DIR is not set. Using local shim headers for compile-time scaffolding only.")
endif()

add_subdirectory(apps)
