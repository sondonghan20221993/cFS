add_library(mavlink_bridge_app STATIC
    mavlink_bridge_app.c
)

target_include_directories(mavlink_bridge_app
    PUBLIC
        ${CMAKE_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/config
)

if(CFS_CORE_INCLUDE_DIR)
    target_include_directories(mavlink_bridge_app PUBLIC ${CFS_CORE_INCLUDE_DIR})
endif()
