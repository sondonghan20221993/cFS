#ifndef CFE_H
#define CFE_H

#include <string.h>

#include "common_types.h"
#include "cfe_msg_hdr.h"

typedef int32  CFE_Status_t;
typedef uint16 CFE_SB_PipeId_t;
typedef uint32 CFE_SB_MsgId_t;

typedef struct
{
    CFE_MSG_Message_t Msg;
} CFE_SB_Buffer_t;

#define CFE_SUCCESS                      ((CFE_Status_t)0)
#define CFE_SB_TIME_OUT                  ((CFE_Status_t)1)
#define CFE_STATUS_EXTERNAL_RESOURCE_FAIL ((CFE_Status_t)-2)

#define CFE_SB_PEND_FOREVER              (-1)

#define CFE_EVS_NO_FILTER                0

#define CFE_ES_RunStatus_APP_RUN         1u
#define CFE_ES_RunStatus_APP_ERROR       2u

#define CFE_EVS_EventType_INFORMATION    1
#define CFE_EVS_EventType_ERROR          2
#define CFE_EVS_EventType_WARNING        3

#define CFE_MSG_PTR(x) ((CFE_MSG_Message_t *)(x))

void        CFE_ES_PerfLogEntry(uint32 Id);
void        CFE_ES_PerfLogExit(uint32 Id);
void        CFE_ES_RegisterApp(void);
void        CFE_ES_WriteToSysLog(const char *Spec, ...);
void        CFE_ES_ExitApp(uint32 RunStatus);
boolean     CFE_ES_RunLoop(uint32 *RunStatus);

CFE_Status_t CFE_EVS_Register(void *Filters, uint16 Count, uint16 FilterScheme);
CFE_Status_t CFE_EVS_SendEvent(uint16 EventID, uint16 EventType, const char *Spec, ...);

void         CFE_PSP_MemSet(void *Ptr, uint8 Value, size_t Size);

CFE_Status_t CFE_SB_CreatePipe(CFE_SB_PipeId_t *PipeId, uint16 Depth, const char *PipeName);
CFE_Status_t CFE_SB_Subscribe(CFE_SB_MsgId_t MsgId, CFE_SB_PipeId_t PipeId);
CFE_Status_t CFE_SB_ReceiveBuffer(CFE_SB_Buffer_t **BufPtr, CFE_SB_PipeId_t PipeId, int32 TimeOut);
CFE_SB_MsgId_t CFE_SB_GetMsgId(const CFE_MSG_Message_t *MsgPtr);
boolean      CFE_SB_MsgId_Equal(CFE_SB_MsgId_t Id1, CFE_SB_MsgId_t Id2);
CFE_SB_MsgId_t CFE_SB_ValueToMsgId(uint32 Value);
void         CFE_SB_TimeStampMsg(CFE_MSG_Message_t *MsgPtr);
void         CFE_SB_TransmitMsg(CFE_MSG_Message_t *MsgPtr, boolean IncrementSequenceCount);

CFE_Status_t CFE_MSG_Init(CFE_MSG_Message_t *MsgPtr, CFE_SB_MsgId_t MsgId, size_t Size);
CFE_Status_t CFE_MSG_GetSize(const CFE_MSG_Message_t *MsgPtr, size_t *Size);
CFE_Status_t CFE_MSG_GetFcnCode(const CFE_MSG_Message_t *MsgPtr, CFE_MSG_FcnCode_t *FcnCode);

#endif
