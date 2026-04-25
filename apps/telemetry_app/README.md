# telemetry_app

`telemetry_app` is the first cFS application planned for this repository.

## Intended Responsibilities

- assess active transport path health
- publish `TELEMETRY_STATUS_MID`
- classify link state as `ALIVE`, `DEGRADED`, or `LOST`
- expose housekeeping data for runtime monitoring

## Planned Inputs

- transport heartbeat or equivalent link activity indication
- receive/update timestamps
- optional packet loss and latency indicators

## Planned Outputs

- `TELEMETRY_STATUS_MID`
- housekeeping packet
- cFS event messages for degraded/lost/recovery transitions

## Traceability

Primary spec references:

- `03-interface-specification.md`
- `07-cfs-integration-requirements.md`
- `08-verification-plan.md`

## Implemented Skeleton Scope

- cFS app lifecycle skeleton with init, command pipe, and main loop
- command support for `NOOP` and `Reset counters`
- command packet length validation
- housekeeping telemetry packet
- `TELEMETRY_STATUS_MID` publication helper
- `ALIVE` / `DEGRADED` / `LOST` state machine driven by update age in ms
- `TELEMETRY_MONITOR_MID` subscription for local cFS integration input

## Deferred Until Interface Freeze

- exact command MID allocation from the system-wide message map
- upstream producer ownership for the monitor input path
