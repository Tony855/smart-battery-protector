# Daily Engineering Audit — Batch 71

Date: 2026-12-18 (Asia/Phnom_Penh)
Repository: Tony855/smart-battery-protector
Current PR #8 head after remediation: e87b2fcab8dec3c95203fb1655bf46ea3934ec94
Base main: cc309fa69e49dab4ca53a8c71ee8c73524bcb95c

## Repository state

- Default branch: main.
- Repository visibility: public.
- Connected permissions: admin, maintain, push.
- Branches: main; audit/2026-11-20-safety-hardening; feature/independent-ble-module; fix/backend-health-probe-connection-lifecycle.
- Open PRs: #8 (open, non-draft, mergeable); #9 (open, draft, currently not mergeable); #10 (open, draft, currently not mergeable).
- PR #8 base SHA: cc309fa69e49dab4ca53a8c71ee8c73524bcb95c.
- PR #8 initial head observed this run: c9a6d89bb3c6d8308f0c9725928a284a37cfedeb.
- PR #8 final code head after this run's commits: e87b2fcab8dec3c95203fb1655bf46ea3934ec94.
- No merge, main write, or repository settings change was performed.

## Current-head CI evidence before this run's code changes

For PR head c9a6d89bb3c6d8308f0c9725928a284a37cfedeb, GitHub returned:
- Host safety gate tests, run 49950089967: success.
- Firmware portable core tests, run 49950089995: success.
- Backend service tests, run 49950089936: success.

All three jobs and their step summaries were retrieved. Host CMake configure/build/CTest passed. Firmware partition validation, BLE schema/default checks, CMake build/CTest, ESP-IDF 5.4 build, OTA slot size check, safe commissioning defaults and artifact upload passed. Backend PostgreSQL initialization, Python install, pip-audit, pytest, OpenAPI YAML validation and Docker build passed.

Push-event runs for c9a6d89:
- 49950083773 Firmware: cancelled.
- 49950083765 Backend: cancelled.
These are concurrency cancellations, not failed test results.

Combined commit statuses for c9a6d89 were empty. The three PR workflow runs above are the actual CI evidence.

### Firmware artifact for c9a6d89

- Name: sbp-esp32c6-firmware
- Artifact ID: 17069862008
- ZIP size: 426,536 bytes
- GitHub digest: sha256:cb47be4be0fb23bcfd80511c4840b8f2d4f631c6367c0757056ad7c73f991012
- Artifact head: c9a6d89bb3c6d8308f0c9725928a284a37cfedeb
- Created: 2026-12-17 01:25:35 UTC
- Expires: 2027-03-17 01:22:57 UTC

The artifact was not downloaded, flashed, released or deployed. The digest above is GitHub's artifact digest, not an independently recomputed local hash.

## Remediation performed

### BLE telemetry JSON finite-value guard

Inspected firmware/esp-idf/main/ble_service.c and found that sbp_ble_publish() trusted caller-supplied voltage_valid/current_valid flags and formatted the corresponding float directly with %f. If an upstream regression ever supplied NaN or infinity with a true validity flag, the resulting text would be "nan"/"inf", which is not valid JSON, and the validity field would incorrectly remain true.

Changed:
- Include math.h.
- Derive voltage_is_valid = voltage_valid && isfinite(voltage_v).
- Derive current_is_valid = current_valid && isfinite(current_a).
- Serialize null and false for non-finite values even when the caller's validity flag is true.

Added source-contract assertions in scripts/verify_ble_schema_defaults.py so CI fails if the finite checks or corresponding serialized validity flags are removed.

Commits:
- 3ed003caa8cacf89c47678f3d56b64df5fb964d2 — fix(ble): reject non-finite valid telemetry values
- e87b2fcab8dec3c95203fb1655bf46ea3934ec94 — test(ble): guard finite telemetry JSON contract

This is a defensive serialization fix only. It does not authenticate BLE clients and does not resolve the P0 access-control issue.

## New-head verification status

For e87b2fcab8dec3c95203fb1655bf46ea3934ec94, immediately after commit:
- PR workflow runs: none returned yet.
- Push workflow runs: none returned yet.
- Combined commit status contexts: empty.
- Therefore this code change is NOT yet CI-verified in this audit snapshot.
- No local toolchain build or runtime unit test was executed in this connector-only run.

The preceding c9a6d89 head had 3/3 PR workflows successful; that result must not be attributed to e87b2fc.

## Remaining critical findings

### P0 — BLE GATT telemetry and diagnostics remain unauthenticated

In firmware/esp-idf/main/ble_service.c, telemetry_access() and diagnostics_access() discard conn_handle and only validate READ operation plus attribute handle before returning the JSON snapshots. Characteristic flags are READ (telemetry also NOTIFY). GAP connection handling logs connection state but does not establish application-level owner authorization in this service.

This remains a production release blocker. Read-only is not access control. Required design includes authenticated MITM-capable enrollment/pairing or equivalent authenticated application protocol, persistent peer/owner binding, revocation, transfer/recovery, and negative tests for unpaired, unencrypted, non-owner and revoked peers. No speculative partial security patch was applied.

### P1 — Monitor-only and physical safety

- ESP32-C6 application remains compile-time monitor-only; no physical actuator output is implemented.
- Engine RUN/UNKNOWN independent inhibit chain is not physically demonstrated.
- Shunt value remains 0 in sdkconfig.defaults, intentionally leaving current validity disabled until actual hardware selection and calibration.
- Sensor calibration, automotive transient immunity and shunt/contactor/fuse ratings remain unverified.
- NVS dual-slot software checks do not prove real flash behavior during brownout, power interruption, erase/program failure or flash wear.

### P1 — Hardware / PCB

hardware/rev_a/pcb/README.md explicitly describes the current KiCad file as a 100 x 70 mm mechanical floorplan template without electrical footprints, pads, copper nets, tracks, vias or fabrication layers. It is not manufacturable. No ERC/DRC or manufacturing release is claimed.

### P1 — Backend / database / MQTT

- PR #10 remains draft and not mergeable; migration 010 is not applied to production.
- The ±2,000 A software envelope is not a component current rating or DC interrupt rating.
- MQTT broker/client runtime, TLS and device/topic ACL integration remain incomplete.
- No production database migration or production credentials were used.

### P1 — OTA / key management

Partition layout and unsigned CI build do not prove signed production OTA, Secure Boot, Flash/NVS Encryption, anti-rollback, key injection, eFuse provisioning or recovery. These remain disabled/unverified.

## main branch status

For main SHA cc309fa69e49dab4ca53a8c71ee8c73524bcb95c:
- Combined commit status contexts: none.
- Push workflow runs returned: none.
This is missing validation evidence, not a pass or a failure. The audit-branch workflows have scheduled triggers, but they do not establish that the current main SHA is protected by equivalent required checks.

## Next priorities

1. Complete BLE authenticated enrollment, ownership, revocation and recovery; add runtime negative GATT tests.
2. Authenticate C6-C3 UART frames with peer binding and replay resistance; CRC alone is not authentication.
3. Add deterministic C runtime tests for non-finite BLE telemetry serialization (the current Python guard is a source-contract assertion, not a runtime test).
4. Expand NVS write-stage fault injection and arrange physical brownout/power-cut HIL.
5. Complete independent engine RUN/UNKNOWN hardware inhibit and safe actuator-state design before enabling switching.
6. Review migration 010 against historical data and actual electrical ratings before any deployment.
7. Implement MQTT TLS, device identity and topic ACL.
8. Complete electrical schematic, component ratings, routed PCB, ERC/DRC and manufacturing files.
9. Design OTA signature verification, rollback and key lifecycle; keep production security/eFuse settings disabled until qualified provisioning is approved.
10. Review main required checks/branch protection through a separately reviewed repository-settings change.

## Verification boundary

The three successful workflows apply only to c9a6d89. The later e87b2fc code head has no CI result yet in the observed API response. No physical hardware, HIL, sensor calibration, brownout, actuator, vehicle, EMC, thermal, certification, production OTA, production key provisioning or eFuse validation was performed.
