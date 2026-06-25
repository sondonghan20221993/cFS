if(BUILD_TELEMETRY_APP)
    add_subdirectory(telemetry_app)
endif()

if(BUILD_MAVLINK_BRIDGE_APP)
    add_subdirectory(mavlink_bridge_app)
endif()
