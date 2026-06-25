#ifndef CFE_MSG_HDR_H
#define CFE_MSG_HDR_H

#include "common_types.h"

typedef struct
{
    uint8 Reserved[16];
} CFE_MSG_CommandHeader_t;

typedef struct
{
    uint8 Reserved[16];
} CFE_MSG_TelemetryHeader_t;

typedef struct
{
    uint8 Reserved[16];
} CFE_MSG_Message_t;

typedef uint16 CFE_MSG_FcnCode_t;

#endif
