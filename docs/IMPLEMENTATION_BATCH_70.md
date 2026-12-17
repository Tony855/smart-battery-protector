# Daily Engineering Audit — Batch 70

Date: 2026-12-17 (Asia/Phnom_Penh)
Repository: Tony855/smart-battery-protector
Audited PR head: dbae1e7d2d9bcebbb9b996a263e98b810c757573
Base main: cc309fa69e49dab4ca53a8c71ee8c73524bcb95c

## Repository and review state

- Default branch: main.
- Repository is public; connected GitHub permissions report admin/maintain/push.
- Branches returned by GitHub: main, audit/2026-11-20-safety-hardening, feature/independent-ble-module, fix/backend-health-probe-connection-lifecycle.
- Open PRs: #8 (open, non-draft, mergeable), #9 (open, draft), #10 (open, draft).
- PR #8 head is exactly dbae1e7d2d9bcebbb9b996a263e98b810c757573; base is cc309fa69e49dab4ca53a8c71ee8c73524bcb95c.
- No merge or main-branch write was performed.

## Current-head CI evidence

For PR #8 head dbae1e7d2d9bcebbb9b996a263e98b810c757573, GitHub returned three completed pull_request workflow runs:

| Workflow | Run ID | Result |
|---|---:|---|
| Firmware portable core tests | 49691258497 | success |
| Backend service tests | 49691258465 | success |
| Host safety gate tests | 49691258466 | success |

The job-step summaries were fetched. Firmware passed partition validation, BLE schema/default contract validation, CMake configure/build, CTest, ESP-IDF application build, OTA-slot size check, safe commissioning defaults, and artifact upload. Backend passed PostgreSQL container initialization, dependency audit, pytest, OpenAPI YAML validation, and API container build. Host safety passed CMake configure/build and CTest.

Two push-event runs for the same SHA were cancelled by workflow concurrency:
- 49691249574 (Backend)
- 49691249516 (Firmware)

These are cancellations, not failed test results.

The main SHA cc309fa69e49dab4ca53a8c71ee8c73524bcb95c returned no combined commit-status contexts. This is absence of status evidence, not a pass or a failure.

Firmware artifact:
- Name: sbp-esp32c6-firmware
- Artifact ID: 16950321958
- Size: 422,521 bytes
- GitHub digest: sha256:1563f38cc69c073b81c92659af4638ee29042451cdd2111d6c73c0d96efa8454
- Artifact head: dbae1e7d2d9bcebbb9b996a263e98b810c757573
- Created 2026-12-16; expires 2027-03-16.
The artifact was not downloaded, flashed, released, or deployed in this run. Its digest is GitHub's artifact digest, not a separately recomputed local hash.

## Source-level findings

### P0 — ESP32-C6 GATT telemetry and diagnostics are unauthenticated

Inspected firmware/esp-idf/main/ble_service.c at the audited SHA.

Both telemetry_access() and diagnostics_access():
- explicitly discard conn_handle;
- only check READ operation and the expected attribute handle;
- append the current JSON snapshot without checking encrypted link state, bonded peer identity, owner authorization, or revocation state.

The GATT characteristics are declared READ (telemetry also NOTIFY). GAP connect handling only logs connection success/failure; no application authorization state is established in this file.

This remains a release blocker for sensitive telemetry. Do not treat read-only as access control. A safe implementation needs an agreed enrollment/ownership lifecycle, authenticated MITM-capable pairing or an equivalent authenticated application protocol, persistent bond/owner binding, revocation and recovery semantics, and negative tests for unpaired, unencrypted, non-owner, and revoked peers. A partial flag-only change would be misleading, so no speculative security patch was made.

### P1 — Configuration journal requires physical power-loss evidence

The prior engineering record describes dual-slot NVS journaling, generation/CRC checks and read-back validation. Software tests do not establish flash behavior during real brownout, power interruption, erase/program failure, or flash wear. Hardware fault-injection remains unverified.

### P1 — Electrical and actuator safety remain unqualified

ESP32-C6 remains monitor-only; no physical actuator driver or verified independent engine RUN/UNKNOWN inhibit chain is demonstrated by this CI. PCB documentation and prior repository status identify the KiCad PCB as a mechanical template rather than a routed electrical/manufacturing design. No ERC/DRC, Gerber/drill release, current-shunt rating, contactor DC interrupt rating, transient-front-end qualification, HIL or vehicle test is claimed.

### P1 — Measurement limits are not component ratings

Software telemetry envelopes and unit conversion checks must not be interpreted as shunt continuous/pulse ratings, contactor carrying capacity, fuse rating, or DC breaking capacity. Sensor calibration and automotive transient validation remain unverified.

### P1 — Backend/MQTT and lifecycle policy

PR #10 describes migration 010 and readiness-probe/Redis fail-closed changes as draft work; no production migration was run. MQTT broker/client runtime and TLS/ACL integration remain incomplete according to PR #8's documented scope. Device lifecycle access for suspended/retired devices remains a policy question; do not silently change historical-access semantics without an explicit product rule.

### P1 — OTA and key lifecycle

Partition layout/build checks do not prove production signed OTA, Secure Boot, Flash/NVS Encryption, anti-rollback, key injection, eFuse provisioning, or recovery behavior. These remain disabled/unverified and were not changed.

## Work performed this run

- Re-read repository metadata, branch names, open PR search results, PR #8 metadata/head/base, latest PR-event runs, job steps, main combined status, and current firmware artifact metadata.
- Read the exact BLE service source at the audited PR head and confirmed the unauthenticated-read finding.
- No source-code security behavior was changed because the required ownership/enrollment/recovery design is a security architecture decision and cannot safely be guessed.
- No production credentials, secrets, database migration, OTA, eFuse, hardware programming, or destructive operation was used.

## Remaining priorities

1. Define and implement BLE authenticated enrollment, owner binding, revocation and recovery; add negative GATT access tests.
2. Authenticate C6–C3 UART frames (integrity, replay resistance and peer binding), not CRC alone.
3. Expand NVS failure-injection tests and schedule real brownout/power-cut HIL.
4. Complete independent engine RUN/UNKNOWN hardware inhibit and actuator safe-state design before enabling switching.
5. Review migration 010 against historical production data and actual component measurement limits before any deployment.
6. Implement MQTT TLS, device identity and topic ACL integration.
7. Complete electrical schematic, selected/rated components, PCB routing, ERC/DRC and manufacturing outputs.
8. Design OTA signature verification, rollback and key lifecycle; keep production security/eFuse settings disabled until qualified provisioning is ready.
9. Bring main under required CI/status protection only through an explicitly reviewed repository-settings change.

## Verification boundary

Only the three listed GitHub PR workflow runs passed for the audited PR head. No HIL, real-device sensor calibration, physical brownout, actuator switching, vehicle, EMC, thermal, certification, production OTA, production key provisioning, or eFuse validation was performed.
