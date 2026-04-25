#ifndef TELEMETRY_MSG_H
#define TELEMETRY_MSG_H

#include "common_types.h"
#include "cfe_msg_hdr.h"

#include "config/msg_ids.h"

/*
 * Traceability:
 * - 03-interface-specification.md Section 3.2B
 * - 07-cfs-integration-requirements.md CFS-APP-05, CFS-APP-06, CFS-SB-07
 */

#define TELEMETRY_APP_CMD_MID_VALUE      0x1803
#define TELEMETRY_APP_SEND_HK_MID_VALUE  0x1804

#define TELEMETRY_APP_NOOP_CC            0
#define TELEMETRY_APP_RESET_COUNTERS_CC  1

typedef enum
{
    TELEMETRY_LINK_ALIVE = 0,
    TELEMETRY_LINK_DEGRADED = 1,
    TELEMETRY_LINK_LOST = 2
} telemetry_link_state_t;

typedef struct
{
    CFE_MSG_CommandHeader_t CommandHeader;
} telemetry_app_noop_cmd_t;

typedef struct
{
    CFE_MSG_CommandHeader_t CommandHeader;
} telemetry_app_reset_counters_cmd_t;

typedef struct
{
    CFE_MSG_TelemetryHeader_t TelemetryHeader;
    uint8                     active_transport_id;
    uint8                     valid;
    uint16                    reserved;
    uint32                    update_age_ms;
} telemetry_monitor_msg_t;

typedef struct
{
    CFE_MSG_TelemetryHeader_t TelemetryHeader;
    uint8                   link_state;
    uint8                   active_transport_id;
    uint16                  reserved;
    uint32                  last_update_age_ms;
    uint32                  degraded_transition_count;
    uint32                  lost_transition_count;
    uint32                  recovery_count;
} telemetry_status_msg_t;

typedef struct
{
    CFE_MSG_TelemetryHeader_t TelemetryHeader;
    uint8                     link_state;
    uint8                     active_transport_id;
    uint16                    command_error_count;
    uint16                    command_count;
    uint16                    reserved;
    uint32                    last_update_age_ms;
    uint32                    nominal_timeout_ms;
    uint32                    degraded_timeout_ms;
    uint32                    lost_timeout_ms;
    uint32                    degraded_transition_count;
    uint32                    lost_transition_count;
    uint32                    recovery_count;
} telemetry_app_hk_tlm_t;

#endif
