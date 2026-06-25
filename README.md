# cFS

This repository contains the cFS-side implementation workspace for the CanSat project.

## Role Of This Repository

This repository is for implementation artifacts only:

- cFS applications
- message and payload definitions
- configuration headers
- implementation notes

The specification source of truth remains in the `cansat_2` repository.

## Expected Relationship To `cansat_2`

Primary reference documents live in:

- `C:\\Users\\sdh97\\Documents\\GitHub\\cansat_2\\docs\\03-interface-specification.md`
- `C:\\Users\\sdh97\\Documents\\GitHub\\cansat_2\\docs\\modules\\07-cfs-integration-requirements.md`
- `C:\\Users\\sdh97\\Documents\\GitHub\\cansat_2\\docs\\verification\\08-verification-plan.md`

This repository should preserve traceability from implementation files back to those
specifications.

## Initial Scope

The initial implementation focus is:

1. `telemetry_app`
2. `imu_app`
3. `gps_app`
4. `img_app`

`uwb_app` remains optional and legacy-compatible.

## Initial Repository Structure

```text
apps/
  telemetry_app/
  mavlink_bridge_app/
msg/
config/
docs/
```

## Local Build Skeleton

This repository now includes a minimal CMake skeleton that can register and
compile app libraries when pointed at a real cFS include tree.

Example configuration:

```text
cmake -S . -B build -DCFS_CORE_INCLUDE_DIR=/path/to/cfs/includes
cmake --build build
```

The build skeleton currently registers:

- `telemetry_app`
- `mavlink_bridge_app`

If `CFS_CORE_INCLUDE_DIR` is not supplied, the repository falls back to local
shim headers under `include/` for compile-time scaffolding only. Those shims are
intended to validate app structure, not to replace a real cFS runtime.

## First Milestone

Implement `telemetry_app` with:

- app lifecycle skeleton
- housekeeping packet
- command packet
- `TELEMETRY_STATUS_MID`
- `ALIVE` / `DEGRADED` / `LOST` state machine
- event/log integration
