# telemetry_app Design Notes

## Purpose

`telemetry_app` monitors the active communication path and publishes the current link
state to the cFS Software Bus.

## Planned State Machine

States:

- `ALIVE`
- `DEGRADED`
- `LOST`

Transition inputs:

- `last_update_age_ms`
- `nominal_timeout_ms`
- `degraded_timeout_ms`
- `lost_timeout_ms`

Transition rules implemented in the current skeleton:

- `ALIVE` when `last_update_age_ms < degraded_timeout_ms`
- `DEGRADED` when `degraded_timeout_ms <= last_update_age_ms < lost_timeout_ms`
- `LOST` when `last_update_age_ms >= lost_timeout_ms`

Configuration validity constraint:

- `nominal_timeout_ms <= degraded_timeout_ms <= lost_timeout_ms`

## Planned Housekeeping Fields

- current link state
- active transport identifier
- last update age in ms
- nominal timeout in ms
- degraded timeout in ms
- lost timeout in ms
- degraded transition count
- lost transition count
- recovery count
- command count
- command error count

## Planned Command Support

- NOOP
- Reset counters

## Current Input Interface Boundary

The upstream heartbeat / transport-activity contract is not frozen in the source
specification set. To keep the current implementation testable without redefining the
external spec, this repository defines a local cFS integration message:

- `TELEMETRY_MONITOR_MID`

Current message fields:

- `active_transport_id`
- `valid`
- `update_age_ms`

Current processing rules:

- `valid == 0` SHALL be rejected.
- `active_transport_id` not equal to the configured active transport SHALL be ignored.
- accepted updates SHALL call `TELEMETRY_APP_ProcessGroundUpdate(update_age_ms)`.

Equivalent functional boundary:

- `TELEMETRY_APP_ProcessGroundUpdate(uint32 UpdateAgeMs)`

## Open Implementation Questions

- final owner and source of transport heartbeat
- exact command MID allocation from the system-wide command map
- exact stale timeout values
- whether packet loss and latency are measured locally or received from another path
