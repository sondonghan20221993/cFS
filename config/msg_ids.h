#ifndef CANSAT_MSG_IDS_H
#define CANSAT_MSG_IDS_H

#define IMU_STATE_MID           0x1901
#define GPS_STATE_MID           0x1902
#define TELEMETRY_STATUS_MID    0x1903
#define IMAGE_META_MID          0x1904
#define TELEMETRY_MONITOR_MID   0x1905

/*
 * Optional legacy-compatible path.
 * Final UWB MID value must be assigned without colliding with baseline inputs.
 */
#define UWB_POSITION_MID        0x0000

#endif
