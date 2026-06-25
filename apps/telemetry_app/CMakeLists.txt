add_library(telemetry_app STATIC
    telemetry_app.c
)

target_include_directories(telemetry_app
    PUBLIC
        ${CMAKE_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/config
        ${CMAKE_SOURCE_DIR}/msg
)

if(CFS_CORE_INCLUDE_DIR)
    target_include_directories(telemetry_app PUBLIC ${CFS_CORE_INCLUDE_DIR})
endif()
