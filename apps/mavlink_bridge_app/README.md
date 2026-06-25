# mavlink_bridge_app

`mavlink_bridge_app` is a cFS application skeleton for receiving MAVLink data
from an ArduPilot-compatible flight controller and converting selected messages
into cFS-consumable state outputs.

## Intended Responsibilities

- own UART/USB MAVLink receipt from the flight controller
- parse selected MAVLink messages
- publish FC EKF local state, attitude state, GPS raw state, and EKF status
- classify failures as link, parse, or data-quality failures
- attempt reconnects without requiring immediate application restart

## Planned Baseline Inputs

- `LOCAL_POSITION_NED`
- `ATTITUDE`
- `GPS_RAW_INT`
- `EKF_STATUS_REPORT`
- optional `ODOMETRY`

## Planned Baseline Outputs

- `FC_EKF_LOCAL_STATE_MID`
- `FC_ATTITUDE_STATE_MID`
- `FC_GPS_RAW_STATE_MID`
- `FC_EKF_STATUS_MID`
- housekeeping packet

## Skeleton Scope Implemented Here

- cFS app lifecycle skeleton
- command pipe with `NOOP` and `Reset counters`
- placeholder telemetry packet types for the four baseline outputs
- link/parse/data error classification enums
- reconnect-attempt placeholder logic
- SB transmit helpers for baseline MAVLink-derived outputs

## Deferred Until Interface Freeze

- exact repository-wide MID allocation
- actual MAVLink parser integration (`pymavlink` prototype vs C parser)
- serial device open/read/write implementation
- full stale-data timing policy
- FC message-to-field conversion details and units validation
