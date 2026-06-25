#include "apps/telemetry_app/telemetry_app.h"

telemetry_app_data_t TelemetryAppData;

static int32 TELEMETRY_APP_InitPipe(void);
static int32 TELEMETRY_APP_InitData(void);
static void  TELEMETRY_APP_ProcessCommand(CFE_SB_MsgId_t MsgId, CFE_SB_Buffer_t *SBBufPtr);
static void  TELEMETRY_APP_ProcessMonitor(CFE_SB_Buffer_t *SBBufPtr);

void TELEMETRY_APP_Main(void)
{
    int32            Status;
    CFE_SB_Buffer_t *SBBufPtr;

    CFE_ES_PerfLogEntry(0);

    Status = TELEMETRY_APP_Init();
    if (Status != CFE_SUCCESS)
    {
        CFE_ES_WriteToSysLog("TELEMETRY_APP: App init failed, RC = 0x%08lX\n", (unsigned long)Status);
        CFE_ES_ExitApp(CFE_ES_RunStatus_APP_ERROR);
    }

    while (CFE_ES_RunLoop(&TelemetryAppData.RunStatus))
    {
        Status = CFE_SB_ReceiveBuffer(&SBBufPtr, TelemetryAppData.CommandPipe, CFE_SB_PEND_FOREVER);
        if (Status == CFE_SUCCESS)
        {
            TELEMETRY_APP_ProcessCommandPacket(SBBufPtr);
        }
        else
        {
            CFE_EVS_SendEvent(TELEMETRY_APP_COMMAND_ERR_EID, CFE_EVS_EventType_ERROR,
                              "TELEMETRY_APP: SB receive failed, RC = 0x%08lX", (unsigned long)Status);
        }
    }

    CFE_ES_PerfLogExit(0);
    CFE_ES_ExitApp(TelemetryAppData.RunStatus);
}

int32 TELEMETRY_APP_Init(void)
{
    int32 Status;

    CFE_ES_RegisterApp();

    Status = CFE_EVS_Register(NULL, 0, CFE_EVS_NO_FILTER);
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = TELEMETRY_APP_InitData();
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = TELEMETRY_APP_ValidateConfig();
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = TELEMETRY_APP_InitPipe();
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    CFE_EVS_SendEvent(TELEMETRY_APP_STARTUP_EID, CFE_EVS_EventType_INFORMATION,
                      "TELEMETRY_APP: Initialized transport monitor skeleton");

    return CFE_SUCCESS;
}

static int32 TELEMETRY_APP_InitData(void)
{
    int32 Status;

    CFE_PSP_MemSet(&TelemetryAppData, 0, sizeof(TelemetryAppData));

    TelemetryAppData.RunStatus         = CFE_ES_RunStatus_APP_RUN;
    TelemetryAppData.CurrentState      = TELEMETRY_LINK_LOST;
    TelemetryAppData.ActiveTransportId = TELEMETRY_ACTIVE_TRANSPORT_ID;
    TelemetryAppData.NominalTimeoutMs  = TELEMETRY_DEFAULT_NOMINAL_TIMEOUT_MS;
    TelemetryAppData.DegradedTimeoutMs = TELEMETRY_DEFAULT_DEGRADED_TIMEOUT_MS;
    TelemetryAppData.LostTimeoutMs     = TELEMETRY_DEFAULT_LOST_TIMEOUT_MS;
    TelemetryAppData.LastStatusPublishAgeMs = 0xFFFFFFFFu;
    TelemetryAppData.StatusPublishPending   = true;

    Status = CFE_MSG_Init(CFE_MSG_PTR(TelemetryAppData.HkTelemetry.TelemetryHeader),
                          CFE_SB_ValueToMsgId(TELEMETRY_APP_SEND_HK_MID_VALUE),
                          sizeof(TelemetryAppData.HkTelemetry));
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = CFE_MSG_Init(CFE_MSG_PTR(TelemetryAppData.StatusTelemetry.TelemetryHeader),
                          CFE_SB_ValueToMsgId(TELEMETRY_STATUS_MID),
                          sizeof(TelemetryAppData.StatusTelemetry));
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    TelemetryAppData.HkTelemetry.link_state          = (uint8)TelemetryAppData.CurrentState;
    TelemetryAppData.HkTelemetry.active_transport_id = TelemetryAppData.ActiveTransportId;
    TelemetryAppData.HkTelemetry.nominal_timeout_ms  = TelemetryAppData.NominalTimeoutMs;
    TelemetryAppData.HkTelemetry.degraded_timeout_ms = TelemetryAppData.DegradedTimeoutMs;
    TelemetryAppData.HkTelemetry.lost_timeout_ms     = TelemetryAppData.LostTimeoutMs;

    return CFE_SUCCESS;
}

int32 TELEMETRY_APP_ValidateConfig(void)
{
    if (TelemetryAppData.NominalTimeoutMs > TelemetryAppData.DegradedTimeoutMs)
    {
        CFE_EVS_SendEvent(TELEMETRY_APP_CONFIG_ERR_EID, CFE_EVS_EventType_ERROR,
                          "TELEMETRY_APP: nominal timeout exceeds degraded timeout");
        return CFE_STATUS_EXTERNAL_RESOURCE_FAIL;
    }

    if (TelemetryAppData.DegradedTimeoutMs > TelemetryAppData.LostTimeoutMs)
    {
        CFE_EVS_SendEvent(TELEMETRY_APP_CONFIG_ERR_EID, CFE_EVS_EventType_ERROR,
                          "TELEMETRY_APP: degraded timeout exceeds lost timeout");
        return CFE_STATUS_EXTERNAL_RESOURCE_FAIL;
    }

    return CFE_SUCCESS;
}

static int32 TELEMETRY_APP_InitPipe(void)
{
    int32 Status;

    Status = CFE_SB_CreatePipe(&TelemetryAppData.CommandPipe, TELEMETRY_APP_PIPE_DEPTH, TELEMETRY_APP_PIPE_NAME);
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = CFE_SB_Subscribe(CFE_SB_ValueToMsgId(TELEMETRY_APP_CMD_MID_VALUE), TelemetryAppData.CommandPipe);
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = CFE_SB_Subscribe(CFE_SB_ValueToMsgId(TELEMETRY_APP_SEND_HK_MID_VALUE), TelemetryAppData.CommandPipe);
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    Status = CFE_SB_Subscribe(CFE_SB_ValueToMsgId(TELEMETRY_MONITOR_MID), TelemetryAppData.CommandPipe);
    if (Status != CFE_SUCCESS)
    {
        return Status;
    }

    return CFE_SUCCESS;
}

void TELEMETRY_APP_ProcessCommandPacket(CFE_SB_Buffer_t *SBBufPtr)
{
    CFE_SB_MsgId_t MsgId;

    MsgId = CFE_SB_GetMsgId(&SBBufPtr->Msg);

    if (CFE_SB_MsgId_Equal(MsgId, CFE_SB_ValueToMsgId(TELEMETRY_MONITOR_MID)))
    {
        TELEMETRY_APP_ProcessMonitor(SBBufPtr);
        return;
    }

    TELEMETRY_APP_ProcessCommand(MsgId, SBBufPtr);
}

boolean TELEMETRY_APP_VerifyCmdLength(const CFE_MSG_Message_t *MsgPtr, size_t ExpectedLength)
{
    size_t ActualLength;

    CFE_MSG_GetSize(MsgPtr, &ActualLength);
    if (ActualLength != ExpectedLength)
    {
        TelemetryAppData.HkTelemetry.command_error_count++;
        CFE_EVS_SendEvent(TELEMETRY_APP_COMMAND_ERR_EID, CFE_EVS_EventType_ERROR,
                          "TELEMETRY_APP: Invalid msg length, expected=%lu actual=%lu",
                          (unsigned long)ExpectedLength, (unsigned long)ActualLength);
        return false;
    }

    return true;
}

static void TELEMETRY_APP_ProcessCommand(CFE_SB_MsgId_t MsgId, CFE_SB_Buffer_t *SBBufPtr)
{
    CFE_MSG_FcnCode_t CommandCode;

    if (CFE_SB_MsgId_Equal(MsgId, CFE_SB_ValueToMsgId(TELEMETRY_APP_SEND_HK_MID_VALUE)))
    {
        TELEMETRY_APP_ReportHousekeeping();
        return;
    }

    if (!CFE_SB_MsgId_Equal(MsgId, CFE_SB_ValueToMsgId(TELEMETRY_APP_CMD_MID_VALUE)))
    {
        TelemetryAppData.HkTelemetry.command_error_count++;
        CFE_EVS_SendEvent(TELEMETRY_APP_COMMAND_ERR_EID, CFE_EVS_EventType_ERROR,
                          "TELEMETRY_APP: Invalid command MID");
        return;
    }

    CFE_MSG_GetFcnCode(&SBBufPtr->Msg, &CommandCode);

    switch (CommandCode)
    {
        case TELEMETRY_APP_NOOP_CC:
            if (!TELEMETRY_APP_VerifyCmdLength(&SBBufPtr->Msg, sizeof(telemetry_app_noop_cmd_t)))
            {
                return;
            }
            TelemetryAppData.HkTelemetry.command_count++;
            CFE_EVS_SendEvent(TELEMETRY_APP_NOOP_EID, CFE_EVS_EventType_INFORMATION,
                              "TELEMETRY_APP: NOOP command");
            break;

        case TELEMETRY_APP_RESET_COUNTERS_CC:
            if (!TELEMETRY_APP_VerifyCmdLength(&SBBufPtr->Msg, sizeof(telemetry_app_reset_counters_cmd_t)))
            {
                return;
            }
            TELEMETRY_APP_ResetCounters();
            break;

        default:
            TelemetryAppData.HkTelemetry.command_error_count++;
            CFE_EVS_SendEvent(TELEMETRY_APP_COMMAND_ERR_EID, CFE_EVS_EventType_ERROR,
                              "TELEMETRY_APP: Invalid command code %u", (unsigned int)CommandCode);
            break;
    }
}

static void TELEMETRY_APP_ProcessMonitor(CFE_SB_Buffer_t *SBBufPtr)
{
    const telemetry_monitor_msg_t *MonitorMsg;

    if (!TELEMETRY_APP_VerifyCmdLength(&SBBufPtr->Msg, sizeof(telemetry_monitor_msg_t)))
    {
        return;
    }

    MonitorMsg = (const telemetry_monitor_msg_t *)SBBufPtr;
    TELEMETRY_APP_ProcessMonitorPacket(MonitorMsg);
}

void TELEMETRY_APP_ProcessMonitorPacket(const telemetry_monitor_msg_t *MonitorMsg)
{
    if (MonitorMsg->valid == 0U)
    {
        CFE_EVS_SendEvent(TELEMETRY_APP_MONITOR_ERR_EID, CFE_EVS_EventType_ERROR,
                          "TELEMETRY_APP: Rejected invalid monitor update");
        return;
    }

    if (MonitorMsg->active_transport_id != TelemetryAppData.ActiveTransportId)
    {
        CFE_EVS_SendEvent(TELEMETRY_APP_MONITOR_ERR_EID, CFE_EVS_EventType_INFORMATION,
                          "TELEMETRY_APP: Ignored monitor update for transport %u",
                          (unsigned int)MonitorMsg->active_transport_id);
        return;
    }

    TELEMETRY_APP_ProcessGroundUpdate(MonitorMsg->update_age_ms);
}

void TELEMETRY_APP_ReportHousekeeping(void)
{
    TelemetryAppData.HkTelemetry.link_state          = (uint8)TelemetryAppData.CurrentState;
    TelemetryAppData.HkTelemetry.active_transport_id = TelemetryAppData.ActiveTransportId;
    TelemetryAppData.HkTelemetry.last_update_age_ms  = TelemetryAppData.LastUpdateAgeMs;
    TelemetryAppData.HkTelemetry.nominal_timeout_ms  = TelemetryAppData.NominalTimeoutMs;
    TelemetryAppData.HkTelemetry.degraded_timeout_ms = TelemetryAppData.DegradedTimeoutMs;
    TelemetryAppData.HkTelemetry.lost_timeout_ms     = TelemetryAppData.LostTimeoutMs;

    CFE_SB_TimeStampMsg(CFE_MSG_PTR(TelemetryAppData.HkTelemetry.TelemetryHeader));
    CFE_SB_TransmitMsg(CFE_MSG_PTR(TelemetryAppData.HkTelemetry.TelemetryHeader), true);
}

void TELEMETRY_APP_ResetCounters(void)
{
    TelemetryAppData.HkTelemetry.command_count             = 0;
    TelemetryAppData.HkTelemetry.command_error_count       = 0;
    TelemetryAppData.HkTelemetry.degraded_transition_count = 0;
    TelemetryAppData.HkTelemetry.lost_transition_count     = 0;
    TelemetryAppData.HkTelemetry.recovery_count            = 0;

    CFE_EVS_SendEvent(TELEMETRY_APP_RESET_EID, CFE_EVS_EventType_INFORMATION,
                      "TELEMETRY_APP: Counters reset");
}

void TELEMETRY_APP_ProcessGroundUpdate(uint32 UpdateAgeMs)
{
    boolean ShouldPublish;

    TelemetryAppData.LastUpdateAgeMs = UpdateAgeMs;
    TELEMETRY_APP_EvaluateLinkState(UpdateAgeMs);

    /*
    ** Steady-state status downlink is limited to one publication per heartbeat
    ** cycle. A new heartbeat cycle is detected when update_age_ms drops
    ** relative to the last published value. State transitions still request an
    ** immediate status publication.
    */
    ShouldPublish = TelemetryAppData.StatusPublishPending;
    if (!ShouldPublish && UpdateAgeMs < TelemetryAppData.LastStatusPublishAgeMs)
    {
        ShouldPublish = true;
    }

    if (ShouldPublish)
    {
        TELEMETRY_APP_PublishStatus();
        TelemetryAppData.LastStatusPublishAgeMs = UpdateAgeMs;
        TelemetryAppData.StatusPublishPending   = false;
    }
}

void TELEMETRY_APP_EvaluateLinkState(uint32 UpdateAgeMs)
{
    telemetry_link_state_t NextState;

    if (UpdateAgeMs < TelemetryAppData.NominalTimeoutMs)
    {
        NextState = TELEMETRY_LINK_ALIVE;
    }
    else if (UpdateAgeMs >= TelemetryAppData.LostTimeoutMs)
    {
        NextState = TELEMETRY_LINK_LOST;
    }
    else if (UpdateAgeMs >= TelemetryAppData.DegradedTimeoutMs)
    {
        NextState = TELEMETRY_LINK_DEGRADED;
    }
    else
    {
        NextState = TELEMETRY_LINK_ALIVE;
    }

    TELEMETRY_APP_TransitionState(NextState);
}

void TELEMETRY_APP_TransitionState(telemetry_link_state_t NextState)
{
    telemetry_link_state_t PreviousState;

    PreviousState = TelemetryAppData.CurrentState;
    if (PreviousState == NextState)
    {
        return;
    }

    TelemetryAppData.CurrentState = NextState;
    TelemetryAppData.HkTelemetry.link_state = (uint8)NextState;
    TelemetryAppData.StatusPublishPending   = true;

    if (NextState == TELEMETRY_LINK_DEGRADED)
    {
        TelemetryAppData.HkTelemetry.degraded_transition_count++;
        CFE_EVS_SendEvent(TELEMETRY_LINK_DEGRADED_EID, CFE_EVS_EventType_INFORMATION,
                          "TELEMETRY_APP: Link degraded, age=%lu ms", (unsigned long)TelemetryAppData.LastUpdateAgeMs);
    }
    else if (NextState == TELEMETRY_LINK_LOST)
    {
        TelemetryAppData.HkTelemetry.lost_transition_count++;
        CFE_EVS_SendEvent(TELEMETRY_LINK_LOST_EID, CFE_EVS_EventType_ERROR,
                          "TELEMETRY_APP: Link lost, age=%lu ms", (unsigned long)TelemetryAppData.LastUpdateAgeMs);
    }
    else if (PreviousState == TELEMETRY_LINK_LOST || PreviousState == TELEMETRY_LINK_DEGRADED)
    {
        TelemetryAppData.HkTelemetry.recovery_count++;
        CFE_EVS_SendEvent(TELEMETRY_LINK_RECOVERY_EID, CFE_EVS_EventType_INFORMATION,
                          "TELEMETRY_APP: Link recovered, age=%lu ms", (unsigned long)TelemetryAppData.LastUpdateAgeMs);
    }
}

void TELEMETRY_APP_PublishStatus(void)
{
    TelemetryAppData.StatusTelemetry.link_state                = (uint8)TelemetryAppData.CurrentState;
    TelemetryAppData.StatusTelemetry.active_transport_id       = TelemetryAppData.ActiveTransportId;
    TelemetryAppData.StatusTelemetry.last_update_age_ms        = TelemetryAppData.LastUpdateAgeMs;
    TelemetryAppData.StatusTelemetry.degraded_transition_count = TelemetryAppData.HkTelemetry.degraded_transition_count;
    TelemetryAppData.StatusTelemetry.lost_transition_count     = TelemetryAppData.HkTelemetry.lost_transition_count;
    TelemetryAppData.StatusTelemetry.recovery_count            = TelemetryAppData.HkTelemetry.recovery_count;

    CFE_SB_TimeStampMsg(CFE_MSG_PTR(TelemetryAppData.StatusTelemetry.TelemetryHeader));
    CFE_SB_TransmitMsg(CFE_MSG_PTR(TelemetryAppData.StatusTelemetry.TelemetryHeader), true);
}
