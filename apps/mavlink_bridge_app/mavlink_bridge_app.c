#include "apps/mavlink_bridge_app/mavlink_bridge_app.h"

mavlink_bridge_app_data_t MavlinkBridgeAppData;

static int32 MAVLINK_BRIDGE_APP_InitPipe(void);
static int32 MAVLINK_BRIDGE_APP_InitData(void);
static void  MAVLINK_BRIDGE_APP_ProcessCommand(CFE_SB_MsgId_t MsgId, CFE_SB_Buffer_t *SBBufPtr);

/*
 * Placeholder MID values until the app is wired into the repository-wide
 * message map.
 */
#define MAVLINK_BRIDGE_APP_CMD_MID_VALUE     0x18A0
#define MAVLINK_BRIDGE_APP_SEND_HK_MID_VALUE 0x18A1
#define MAVLINK_BRIDGE_APP_HK_TLM_MID_VALUE  0x08A0
#define FC_EKF_LOCAL_STATE_MID_VALUE         0x1905
#define FC_ATTITUDE_STATE_MID_VALUE          0x1906
#define FC_GPS_RAW_STATE_MID_VALUE           0x1907
#define FC_EKF_STATUS_MID_VALUE              0x1908

#define MAVLINK_BRIDGE_APP_NOOP_CC           0
#define MAVLINK_BRIDGE_APP_RESET_COUNTERS_CC 1

#define MAVLINK_BRIDGE_APP_STARTUP_EID       1
#define MAVLINK_BRIDGE_APP_COMMAND_ERR_EID   2
#define MAVLINK_BRIDGE_APP_NOOP_EID          3
#define MAVLINK_BRIDGE_APP_RESET_EID         4
#define MAVLINK_BRIDGE_APP_LINK_EID          5
#define MAVLINK_BRIDGE_APP_PARSE_EID         6

typedef struct
{
    CFE_MSG_CommandHeader_t CommandHeader;
} mavlink_bridge_app_noop_cmd_t;

typedef struct
{
    CFE_MSG_CommandHeader_t CommandHeader;
} mavlink_bridge_app_reset_counters_cmd_t;

void MAVLINK_BRIDGE_APP_Main(void)
{
    int32            Status;
    CFE_SB_Buffer_t *SBBufPtr;

    CFE_ES_PerfLogEntry(0);

    Status = MAVLINK_BRIDGE_APP_Init();
    if (Status != CFE_SUCCESS)
    {
        CFE_ES_WriteToSysLog("MAVLINK_BRIDGE_APP: App init failed, RC = 0x%08lX\n", (unsigned long)Status);
        CFE_ES_ExitApp(CFE_ES_RunStatus_APP_ERROR);
    }

    while (CFE_ES_RunLoop(&MavlinkBridgeAppData.RunStatus))
    {
        Status = CFE_SB_ReceiveBuffer(&SBBufPtr, MavlinkBridgeAppData.CommandPipe, 1000);
        if (Status == CFE_SUCCESS)
        {
            MAVLINK_BRIDGE_APP_ProcessCommandPacket(SBBufPtr);
        }
        else if (Status == CFE_SB_TIME_OUT)
        {
            MAVLINK_BRIDGE_APP_AttemptReconnect(MavlinkBridgeAppData.LastRxTimestampMs + 1000U);
        }
        else
        {
            CFE_EVS_SendEvent(MAVLINK_BRIDGE_APP_COMMAND_ERR_EID, CFE_EVS_EventType_ERROR,
                              "MAVLINK_BRIDGE_APP: SB receive failed, RC = 0x%08lX", (unsigned long)Status);
        }
    }

    CFE_ES_PerfLogExit(0);
    CFE_ES_ExitApp(MavlinkBridgeAppData.RunStatus);
}

int32 MAVLINK_BRIDGE_APP_Init(void)
{
    int32 Status;

    CFE_ES_RegisterApp();

    Status = CFE_EVS_Register(NULL, 0, CFE_EVS_NO_FILTER);
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = MAVLINK_BRIDGE_APP_InitData();
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = MAVLINK_BRIDGE_APP_InitPipe();
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    CFE_EVS_SendEvent(MAVLINK_BRIDGE_APP_STARTUP_EID, CFE_EVS_EventType_INFORMATION,
                      "MAVLINK_BRIDGE_APP: Initialized MAVLink bridge skeleton");

    return CFE_SUCCESS;
}

static int32 MAVLINK_BRIDGE_APP_InitData(void)
{
    int32 Status;

    CFE_PSP_MemSet(&MavlinkBridgeAppData, 0, sizeof(MavlinkBridgeAppData));

    MavlinkBridgeAppData.RunStatus           = CFE_ES_RunStatus_APP_RUN;
    MavlinkBridgeAppData.LinkState           = MAVLINK_BRIDGE_LINK_DISCONNECTED;
    MavlinkBridgeAppData.LastErrorCode       = MAVLINK_BRIDGE_ERROR_NONE;
    MavlinkBridgeAppData.ReconnectIntervalMs = 1000U;

    Status = CFE_MSG_Init(CFE_MSG_PTR(MavlinkBridgeAppData.HkTelemetry.TelemetryHeader),
                          CFE_SB_ValueToMsgId(MAVLINK_BRIDGE_APP_HK_TLM_MID_VALUE),
                          sizeof(MavlinkBridgeAppData.HkTelemetry));
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = CFE_MSG_Init(CFE_MSG_PTR(MavlinkBridgeAppData.EkfLocalTelemetry.TelemetryHeader),
                          CFE_SB_ValueToMsgId(FC_EKF_LOCAL_STATE_MID_VALUE),
                          sizeof(MavlinkBridgeAppData.EkfLocalTelemetry));
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = CFE_MSG_Init(CFE_MSG_PTR(MavlinkBridgeAppData.AttitudeTelemetry.TelemetryHeader),
                          CFE_SB_ValueToMsgId(FC_ATTITUDE_STATE_MID_VALUE),
                          sizeof(MavlinkBridgeAppData.AttitudeTelemetry));
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = CFE_MSG_Init(CFE_MSG_PTR(MavlinkBridgeAppData.GpsRawTelemetry.TelemetryHeader),
                          CFE_SB_ValueToMsgId(FC_GPS_RAW_STATE_MID_VALUE),
                          sizeof(MavlinkBridgeAppData.GpsRawTelemetry));
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = CFE_MSG_Init(CFE_MSG_PTR(MavlinkBridgeAppData.EkfStatusTelemetry.TelemetryHeader),
                          CFE_SB_ValueToMsgId(FC_EKF_STATUS_MID_VALUE),
                          sizeof(MavlinkBridgeAppData.EkfStatusTelemetry));
    return Status;
}

static int32 MAVLINK_BRIDGE_APP_InitPipe(void)
{
    int32 Status;

    Status = CFE_SB_CreatePipe(&MavlinkBridgeAppData.CommandPipe, MAVLINK_BRIDGE_APP_PIPE_DEPTH,
                               MAVLINK_BRIDGE_APP_PIPE_NAME);
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = CFE_SB_Subscribe(CFE_SB_ValueToMsgId(MAVLINK_BRIDGE_APP_CMD_MID_VALUE),
                              MavlinkBridgeAppData.CommandPipe);
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = CFE_SB_Subscribe(CFE_SB_ValueToMsgId(MAVLINK_BRIDGE_APP_SEND_HK_MID_VALUE),
                              MavlinkBridgeAppData.CommandPipe);
    return Status;
}

void MAVLINK_BRIDGE_APP_ProcessCommandPacket(CFE_SB_Buffer_t *SBBufPtr)
{
    MAVLINK_BRIDGE_APP_ProcessCommand(CFE_SB_GetMsgId(&SBBufPtr->Msg), SBBufPtr);
}

boolean MAVLINK_BRIDGE_APP_VerifyCmdLength(const CFE_MSG_Message_t *MsgPtr, size_t ExpectedLength)
{
    size_t ActualLength;

    CFE_MSG_GetSize(MsgPtr, &ActualLength);
    if (ActualLength != ExpectedLength)
    {
        MavlinkBridgeAppData.HkTelemetry.command_error_count++;
        CFE_EVS_SendEvent(MAVLINK_BRIDGE_APP_COMMAND_ERR_EID, CFE_EVS_EventType_ERROR,
                          "MAVLINK_BRIDGE_APP: Invalid msg length, expected=%lu actual=%lu",
                          (unsigned long)ExpectedLength, (unsigned long)ActualLength);
        return false;
    }

    return true;
}

static void MAVLINK_BRIDGE_APP_ProcessCommand(CFE_SB_MsgId_t MsgId, CFE_SB_Buffer_t *SBBufPtr)
{
    CFE_MSG_FcnCode_t CommandCode;

    if (CFE_SB_MsgId_Equal(MsgId, CFE_SB_ValueToMsgId(MAVLINK_BRIDGE_APP_SEND_HK_MID_VALUE)))
    {
        MAVLINK_BRIDGE_APP_ReportHousekeeping();
        return;
    }

    if (!CFE_SB_MsgId_Equal(MsgId, CFE_SB_ValueToMsgId(MAVLINK_BRIDGE_APP_CMD_MID_VALUE)))
    {
        MavlinkBridgeAppData.HkTelemetry.command_error_count++;
        CFE_EVS_SendEvent(MAVLINK_BRIDGE_APP_COMMAND_ERR_EID, CFE_EVS_EventType_ERROR,
                          "MAVLINK_BRIDGE_APP: Invalid command MID");
        return;
    }

    CFE_MSG_GetFcnCode(&SBBufPtr->Msg, &CommandCode);

    switch (CommandCode)
    {
        case MAVLINK_BRIDGE_APP_NOOP_CC:
            if (!MAVLINK_BRIDGE_APP_VerifyCmdLength(&SBBufPtr->Msg, sizeof(mavlink_bridge_app_noop_cmd_t)))
            {
                return;
            }
            MavlinkBridgeAppData.HkTelemetry.command_count++;
            CFE_EVS_SendEvent(MAVLINK_BRIDGE_APP_NOOP_EID, CFE_EVS_EventType_INFORMATION,
                              "MAVLINK_BRIDGE_APP: NOOP command");
            break;

        case MAVLINK_BRIDGE_APP_RESET_COUNTERS_CC:
            if (!MAVLINK_BRIDGE_APP_VerifyCmdLength(&SBBufPtr->Msg, sizeof(mavlink_bridge_app_reset_counters_cmd_t)))
            {
                return;
            }
            MAVLINK_BRIDGE_APP_ResetCounters();
            break;

        default:
            MavlinkBridgeAppData.HkTelemetry.command_error_count++;
            CFE_EVS_SendEvent(MAVLINK_BRIDGE_APP_COMMAND_ERR_EID, CFE_EVS_EventType_ERROR,
                              "MAVLINK_BRIDGE_APP: Invalid command code %u", (unsigned int)CommandCode);
            break;
    }
}

void MAVLINK_BRIDGE_APP_ReportHousekeeping(void)
{
    MavlinkBridgeAppData.HkTelemetry.link_state           = (uint8)MavlinkBridgeAppData.LinkState;
    MavlinkBridgeAppData.HkTelemetry.last_error_code      = (uint8)MavlinkBridgeAppData.LastErrorCode;
    MavlinkBridgeAppData.HkTelemetry.last_rx_timestamp_ms = MavlinkBridgeAppData.LastRxTimestampMs;

    CFE_SB_TimeStampMsg(CFE_MSG_PTR(MavlinkBridgeAppData.HkTelemetry.TelemetryHeader));
    CFE_SB_TransmitMsg(CFE_MSG_PTR(MavlinkBridgeAppData.HkTelemetry.TelemetryHeader), true);
}

void MAVLINK_BRIDGE_APP_ResetCounters(void)
{
    MavlinkBridgeAppData.HkTelemetry.command_count         = 0;
    MavlinkBridgeAppData.HkTelemetry.command_error_count   = 0;
    MavlinkBridgeAppData.HkTelemetry.reconnect_attempt_count = 0;
    MavlinkBridgeAppData.HkTelemetry.parse_error_count     = 0;

    CFE_EVS_SendEvent(MAVLINK_BRIDGE_APP_RESET_EID, CFE_EVS_EventType_INFORMATION,
                      "MAVLINK_BRIDGE_APP: Counters reset");
}

void MAVLINK_BRIDGE_APP_AttemptReconnect(uint32 NowMs)
{
    if ((NowMs - MavlinkBridgeAppData.LastReconnectAttemptMs) < MavlinkBridgeAppData.ReconnectIntervalMs)
    {
        return;
    }

    MavlinkBridgeAppData.LastReconnectAttemptMs = NowMs;
    MavlinkBridgeAppData.HkTelemetry.reconnect_attempt_count++;
    MAVLINK_BRIDGE_APP_HandleLinkError(MAVLINK_BRIDGE_ERROR_READ_TIMEOUT);
}

void MAVLINK_BRIDGE_APP_HandleLinkError(mavlink_bridge_error_code_t ErrorCode)
{
    MavlinkBridgeAppData.LastErrorCode = ErrorCode;
    MAVLINK_BRIDGE_APP_UpdateLinkState(MAVLINK_BRIDGE_LINK_DISCONNECTED);

    CFE_EVS_SendEvent(MAVLINK_BRIDGE_APP_LINK_EID, CFE_EVS_EventType_WARNING,
                      "MAVLINK_BRIDGE_APP: Link error code=%u", (unsigned int)ErrorCode);
}

void MAVLINK_BRIDGE_APP_HandleParseError(mavlink_bridge_error_code_t ErrorCode)
{
    MavlinkBridgeAppData.LastErrorCode = ErrorCode;
    MavlinkBridgeAppData.HkTelemetry.parse_error_count++;

    if (MavlinkBridgeAppData.LinkState == MAVLINK_BRIDGE_LINK_CONNECTED)
    {
        MAVLINK_BRIDGE_APP_UpdateLinkState(MAVLINK_BRIDGE_LINK_DEGRADED);
    }

    CFE_EVS_SendEvent(MAVLINK_BRIDGE_APP_PARSE_EID, CFE_EVS_EventType_INFORMATION,
                      "MAVLINK_BRIDGE_APP: Parse error code=%u", (unsigned int)ErrorCode);
}

void MAVLINK_BRIDGE_APP_HandleDataError(mavlink_bridge_error_code_t ErrorCode)
{
    MavlinkBridgeAppData.LastErrorCode = ErrorCode;
    MAVLINK_BRIDGE_APP_UpdateLinkState(MAVLINK_BRIDGE_LINK_DEGRADED);
}

void MAVLINK_BRIDGE_APP_UpdateLinkState(mavlink_bridge_link_state_t NextState)
{
    MavlinkBridgeAppData.LinkState = NextState;
    MavlinkBridgeAppData.HkTelemetry.link_state = (uint8)NextState;
}

void MAVLINK_BRIDGE_APP_PublishEkfLocal(void)
{
    CFE_SB_TimeStampMsg(CFE_MSG_PTR(MavlinkBridgeAppData.EkfLocalTelemetry.TelemetryHeader));
    CFE_SB_TransmitMsg(CFE_MSG_PTR(MavlinkBridgeAppData.EkfLocalTelemetry.TelemetryHeader), true);
}

void MAVLINK_BRIDGE_APP_PublishAttitude(void)
{
    CFE_SB_TimeStampMsg(CFE_MSG_PTR(MavlinkBridgeAppData.AttitudeTelemetry.TelemetryHeader));
    CFE_SB_TransmitMsg(CFE_MSG_PTR(MavlinkBridgeAppData.AttitudeTelemetry.TelemetryHeader), true);
}

void MAVLINK_BRIDGE_APP_PublishGpsRaw(void)
{
    CFE_SB_TimeStampMsg(CFE_MSG_PTR(MavlinkBridgeAppData.GpsRawTelemetry.TelemetryHeader));
    CFE_SB_TransmitMsg(CFE_MSG_PTR(MavlinkBridgeAppData.GpsRawTelemetry.TelemetryHeader), true);
}

void MAVLINK_BRIDGE_APP_PublishEkfStatus(void)
{
    CFE_SB_TimeStampMsg(CFE_MSG_PTR(MavlinkBridgeAppData.EkfStatusTelemetry.TelemetryHeader));
    CFE_SB_TransmitMsg(CFE_MSG_PTR(MavlinkBridgeAppData.EkfStatusTelemetry.TelemetryHeader), true);
}
