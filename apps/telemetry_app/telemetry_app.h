#ifndef TELEMETRY_APP_H
#define TELEMETRY_APP_H

#include "common_types.h"
#include "cfe.h"

#include "config/event_ids.h"
#include "config/platform_cfg.h"
#include "msg/telemetry_msg.h"

#define TELEMETRY_APP_MAIN_TASK_NAME   "TELEMETRY_APP"
#define TELEMETRY_APP_PIPE_DEPTH       8
#define TELEMETRY_APP_PIPE_NAME        "TELEMETRY_APP_CMD_PIPE"

typedef struct
{
    CFE_SB_PipeId_t          CommandPipe;
    telemetry_app_hk_tlm_t   HkTelemetry;
    telemetry_status_msg_t   StatusTelemetry;
    telemetry_link_state_t   CurrentState;
    uint8                    ActiveTransportId;
    uint32                   RunStatus;
    uint32                   LastUpdateAgeMs;
    uint32                   LastStatusPublishAgeMs;
    uint32                   NominalTimeoutMs;
    uint32                   DegradedTimeoutMs;
    uint32                   LostTimeoutMs;
    boolean                  StatusPublishPending;
} telemetry_app_data_t;

extern telemetry_app_data_t TelemetryAppData;

void   TELEMETRY_APP_Main(void);
int32  TELEMETRY_APP_Init(void);
int32  TELEMETRY_APP_ValidateConfig(void);
void   TELEMETRY_APP_ProcessCommandPacket(CFE_SB_Buffer_t *SBBufPtr);
boolean TELEMETRY_APP_VerifyCmdLength(const CFE_MSG_Message_t *MsgPtr, size_t ExpectedLength);
void   TELEMETRY_APP_ProcessMonitorPacket(const telemetry_monitor_msg_t *MonitorMsg);
void   TELEMETRY_APP_ReportHousekeeping(void);
void   TELEMETRY_APP_ResetCounters(void);
void   TELEMETRY_APP_ProcessGroundUpdate(uint32 UpdateAgeMs);
void   TELEMETRY_APP_EvaluateLinkState(uint32 UpdateAgeMs);
void   TELEMETRY_APP_PublishStatus(void);
void   TELEMETRY_APP_TransitionState(telemetry_link_state_t NextState);

#endif
