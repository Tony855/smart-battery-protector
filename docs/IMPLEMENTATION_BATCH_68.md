# Implementation Batch 68 — Daily engineering audit

Date: 2026-12-15 (Asia/Phnom_Penh)
Repository: Tony855/smart-battery-protector
Audit branch HEAD inspected: 55b72b342e71fa75a7283d17d21c20ad7c1ef7de
Main HEAD inspected: cc309fa69e49dab4ca53a8c71ee8c73524bcb95c

## Live repository state
- Branch search returned four branches: main, audit/2026-11-20-safety-hardening, feature/independent-ble-module, fix/backend-health-probe-connection-lifecycle.
- Open PR search returned #8 (open, non-draft), #9 (open, draft), #10 (open, draft). No PR was merged.
- Main HEAD is still cc309fa69e49dab4ca53a8c71ee8c73524bcb95c. Its push workflow query returned no runs and combined commit statuses returned an empty list. This is missing CI evidence, not a failure or pass.
- Audit HEAD 55b72b342e71fa75a7283d17d21c20ad7c1ef7de is the source of truth for this batch.

## Exact-head Actions validation
All three PR-event workflows for audit HEAD 55b72b342e71fa75a7283d17d21c20ad7c1ef7de completed successfully:
- Host safety gate tests: run 49190594380, job 151324555478. Checkout, CMake configure, build and CTest all succeeded.
- Backend service tests: run 49190594392, job 151324565593. PostgreSQL container startup, checkout, pinned setup-python, install, pip dependency audit, test suite, OpenAPI YAML validation and API Docker build all succeeded.
- Firmware portable core tests: run 49190594409, job 151324567282. Partition validation, BLE schema/default validator, CMake configure/build/CTest, ESP32-C6 ESP-IDF build, OTA slot-size check, safe commissioning defaults and artifact upload all succeeded.
- Two push-event runs for the same SHA were cancelled by concurrency: 49190587652 (Backend) and 49190587550 (Firmware). They are cancelled duplicate event runs, not failing PR tests.
- Commit status contexts for the audit HEAD are empty; the named Check Runs above are the CI evidence.

## Build artifact
- Artifact: sbp-esp32c6-firmware
- Artifact ID: 16707998604
- Exact head SHA: 55b72b342e71fa75a7283d17d21c20ad7c1ef7de
- ZIP size: 422,188 bytes
- GitHub digest: sha256:544b2dc3ecac0ea0eddfa80a12a0c1f8dcb9df0b3c803c8211462f7e8b7a358a
- Created: 2026-12-14T01:19:29Z; expires 2027-03-14T01:16:26Z.
- This is a CI engineering artifact, not a signed production release; no flash or device operation was performed.

## Full-repository and high-risk source review
- Repository status documentation and portable C test CMake were reviewed; CMake builds six independent host test executables: controller, sensor units, voltage class, config record, NVS config-store mock and boot diagnostics. CI confirms these targets run, but no coverage percentage is published in the workflow evidence reviewed.
- README explicitly describes the product as an engineering starter, not vehicle-ready; mobile/WeChat/admin directories are planning-only; MQTT runtime is not implemented; OTA slots are reservations and production security features are disabled.
- firmware/esp-idf/main/ble_service.c was read directly at this exact HEAD. telemetry_access() and diagnostics_access() both discard conn_handle and return JSON after checking only read operation and attribute handle. GATT characteristics are READ (telemetry additionally NOTIFY). No connection encryption, authenticated peer, owner binding or revocation check occurs in these callbacks. This remains P0 confidentiality/release blocker.
- Firmware CI step “Validate BLE schema defaults and read-only permissions” is a schema/contract check and does not establish peer authentication.
- .github/workflows/firmware-core-test.yml is pinned to immutable action SHAs, has contents: read, daily schedule and branch-aware concurrency. The actual successful run confirms these steps execute on audit branch. This does not mean the same workflow/schedule is active on default main.
- hardware/rev_a/pcb/README.md explicitly says the KiCad file is a 100 x 70 mm mechanical floorplan only, with no electrical footprints, pads, nets, tracks, vias or fabrication layers. Not manufacturable.
- README and project status state ESP32-C6 remains monitor-only, physical actuator output is absent, NVS persisted settings are not a production commissioning flow, and physical safety chain is not validated.
- PostgreSQL migrations 001–009 are the audit branch baseline; PR #10 proposes migration 010. No production migration was run. ±2,000 A is a software envelope, not a validated sensor/shunt/contactor/fuse/DC interruption rating.
- Backend CI includes PostgreSQL integration tests, dependency audit, OpenAPI validation and Docker build. MQTT broker/client runtime and TLS device ACL integration remain incomplete per repository documentation.
- No recursive tree response was available in this run, so this report does not claim a fresh 100% file-by-file review. The previously recorded 240-entry non-truncated inventory is historical evidence only; high-risk current files were re-fetched at this HEAD.

## Risks and release gates
1. P0 BLE telemetry/diagnostics are readable without authenticated encrypted owner authorization. Do not ship or expose sensitive telemetry until a complete enrollment, authenticated pairing, owner binding, revocation, transfer/reset and recovery lifecycle plus negative tests exist.
2. P1 physical engine RUN/UNKNOWN interlock, reset/brownout behavior, actuator feedback, DC interruption envelope and independent fail-low hardware path remain unverified. Keep monitor-only build guard.
3. P1 PCB is a mechanical template, not an electrical/manufacturing design.
4. P1 UART authenticated framing/anti-replay and end-to-end C6↔C3 integration remain incomplete.
5. P1 NVS fault injection is host-mock evidence only; physical power-cut/brownout/endurance not tested.
6. P1 MQTT runtime, device-key generation/secure-element enrollment, signed production OTA, rollback, Secure Boot/Flash Encryption/NVS Encryption and eFuse lifecycle remain unimplemented/disabled.
7. Main has no current push runs or commit status contexts. Audit-branch schedules are not proof of default-branch daily execution.

## Actions this batch
- No source-level BLE patch was applied: adding a superficial encryption flag without a complete ownership and recovery lifecycle could lock out legitimate owners or preserve an insecure fallback.
- No main update, PR merge, production migration, production key operation, OTA enablement/release, eFuse programming, hardware flashing or production-device operation was performed.
- This audit report records verified run and artifact evidence and exact source-level security findings.

## Next priorities
1. Implement and test a complete BLE authenticated owner enrollment/bonding/revocation/transfer/recovery state machine; add unauthorized, unencrypted, non-owner and revoked-peer tests.
2. Add authenticated UART framing, anti-replay and C6↔C3 end-to-end integration.
3. Expand NVS failure injection across every write/commit/readback boundary; keep physical brownout testing explicitly outstanding.
4. Specify engine RUN/UNKNOWN hardware interlock, fail-low reset behavior and SKU-specific DC interruption ratings before any actuator implementation.
5. Review migration 010 against legacy data and approved hardware measurement envelope; never infer power-stage ratings from API bounds.
6. Complete electrical schematic, selected automotive-rated components, PCB footprints/routing, ERC/DRC and manufacturing outputs.
7. Implement MQTT TLS broker/client/ACL and device credential lifecycle.
8. Port workflow hardening to main through review, then verify default-branch schedule and required-check policy.

No HIL, real-vehicle, sensor calibration, EMC, thermal, certification, production OTA, secure-fuse or eFuse validation is claimed.
