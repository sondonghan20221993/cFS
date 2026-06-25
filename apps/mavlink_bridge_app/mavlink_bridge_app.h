#ifndef MAVLINK_BRIDGE_APP_H
#define MAVLINK_BRIDGE_APP_H

#include "common_types.h"
#include "cfe.h"

#define MAVLINK_BRIDGE_APP_MAIN_TASK_NAME "MAVLINK_BRIDGE_APP"
#define MAVLINK_BRIDGE_APP_PIPE_DEPTH     8
#define MAVLINK_BRIDGE_APP_PIPE_NAME      "MAVLINK_BRIDGE_CMD_PIPE"

typedef enum
{
    MAVLINK_BRIDGE_LINK_DISCONNECTED = 0,
    MAVLINK_BRIDGE_LINK_DEGRADED     = 1,
    MAVLINK_BRIDGE_LINK_CONNECTED    = 2
} mavlink_bridge_link_state_t;

typedef enum
{
    MAVLINK_BRIDGE_ERROR_NONE = 0,
    MAVLINK_BRIDGE_ERROR_LINK_DOWN,
    MAVLINK_BRIDGE_ERROR_READ_TIMEOUT,
    MAVLINK_BRIDGE_ERROR_SERIAL_OPEN_FAIL,
    MAVLINK_BRIDGE_ERROR_PARSE_FAIL,
    MAVLINK_BRIDGE_ERROR_UNSUPPORTED_MSG,
    MAVLINK_BRIDGE_ERROR_STALE_DATA,
    MAVLINK_BRIDGE_ERROR_EKF_UNHEALTHY,
    MAVLINK_BRIDGE_ERROR_GPS_NO_FIX,
    MAVLINK_BRIDGE_ERROR_INVALID_VALUE,
    MAVLINK_BRIDGE_ERROR_TIMESTAMP_INVALID
} mavlink_bridge_error_code_t;

typedef struct
{
    CFE_MSG_TelemetryHeader_t TelemetryHeader;
    uint8                     command_count;
    uint8                     command_error_count;
    uint8                     link_state;
    uint8                     last_error_code;
    uint32                    reconnect_attempt_count;
    uint32                    parse_error_count;
    uint32                    last_rx_timestamp_ms;
} mavlink_bridge_app_hk_tlm_t;

typedef struct
{
    CFE_MSG_TelemetryHeader_t TelemetryHeader;
    uint32                    timestamp_ms;
    uint32                    seq;
    boolean                   valid;
    boolean                   stale;
    uint8                     error_code;
    uint8                     reserved[3];
    float                     x_m;
    float                     y_m;
    float                     z_m;
    float                     vx_mps;
    float                     vy_mps;
    float                     vz_mps;
} mavlink_fc_ekf_local_state_t;

typedef struct
{
    CFE_MSG_TelemetryHeader_t TelemetryHeader;
    uint32                    timestamp_ms;
    uint32                    seq;
    boolean                   valid;
    boolean                   stale;
    uint8                     error_code;
    uint8                     reserved[3];
    float                     roll_rad;
    float                     pitch_rad;
    float                     yaw_rad;
    float                     rollspeed_rps;
    float                     pitchspeed_rps;
    float                     yawspeed_rps;
} mavlink_fc_attitude_state_t;

typedef struct
{
    CFE_MSG_TelemetryHeader_t TelemetryHeader;
    uint32                    timestamp_ms;
    uint32                    seq;
    boolean                   valid;
    boolean                   stale;
    uint8                     error_code;
    uint8                     fix_type;
    uint8                     satellites_visible;
    uint8                     reserved;
    int32                     lat_e7;
    int32                     lon_e7;
    int32                     alt_mm;
} mavlink_fc_gps_raw_state_t;

typedef struct
{
    CFE_MSG_TelemetryHeader_t TelemetryHeader;
    uint32                    timestamp_ms;
    uint32                    seq;
    boolean                   valid;
    boolean                   stale;
    uint8                     error_code;
    uint16                    flags;
    uint16                    reserved;
} mavlink_fc_ekf_status_t;

typedef struct
{
    CFE_SB_PipeId_t               CommandPipe;
    uint32                        RunStatus;
    uint32                        SequenceCounter;
    uint32                        ReconnectIntervalMs;
    uint32                        LastRxTimestampMs;
    uint32                        LastReconnectAttemptMs;
    mavlink_bridge_link_state_t   LinkState;
    mavlink_bridge_error_code_t   LastErrorCode;
    mavlink_bridge_app_hk_tlm_t   HkTelemetry;
    mavlink_fc_ekf_local_state_t  EkfLocalTelemetry;
    mavlink_fc_attitude_state_t   AttitudeTelemetry;
    mavlink_fc_gps_raw_state_t    GpsRawTelemetry;
    mavlink_fc_ekf_status_t       EkfStatusTelemetry;
} mavlink_bridge_app_data_t;

extern mavlink_bridge_app_data_t MavlinkBridgeAppData;

void    MAVLINK_BRIDGE_APP_Main(void);
int32   MAVLINK_BRIDGE_APP_Init(void);
void    MAVLINK_BRIDGE_APP_ProcessCommandPacket(CFE_SB_Buffer_t *SBBufPtr);
boolean MAVLINK_BRIDGE_APP_VerifyCmdLength(const CFE_MSG_Message_t *MsgPtr, size_t ExpectedLength);
void    MAVLINK_BRIDGE_APP_ReportHousekeeping(void);
void    MAVLINK_BRIDGE_APP_ResetCounters(void);
void    MAVLINK_BRIDGE_APP_AttemptReconnect(uint32 NowMs);
void    MAVLINK_BRIDGE_APP_HandleLinkError(mavlink_bridge_error_code_t ErrorCode);
void    MAVLINK_BRIDGE_APP_HandleParseError(mavlink_bridge_error_code_t ErrorCode);
void    MAVLINK_BRIDGE_APP_HandleDataError(mavlink_bridge_error_code_t ErrorCode);
void    MAVLINK_BRIDGE_APP_UpdateLinkState(mavlink_bridge_link_state_t NextState);
void    MAVLINK_BRIDGE_APP_PublishEkfLocal(void);
void    MAVLINK_BRIDGE_APP_PublishAttitude(void);
void    MAVLINK_BRIDGE_APP_PublishGpsRaw(void);
void    MAVLINK_BRIDGE_APP_PublishEkfStatus(void);

#endif
