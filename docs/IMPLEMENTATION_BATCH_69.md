# Implementation Batch 69 — Daily Engineering Audit

Date: 2026-12-16 (Asia/Phnom_Penh)
Repository: Tony855/smart-battery-protector
Audited branch: audit/2026-11-20-safety-hardening
Audited HEAD: 92745f89d7875fa23d10708307f7e07669b07478
Main HEAD: cc309fa69e49dab4ca53a8c71ee8c73524bcb95c

## Executive result

- The audited branch recursive tree contains 242 entries; GitHub returned truncated=false.
- Three PR-triggered workflows for the audited HEAD completed successfully. Two duplicate push-triggered runs were cancelled by concurrency; these are not test failures.
- Firmware artifact was produced by the successful ESP-IDF workflow.
- BLE unauthenticated GATT reads remain a production blocker. A flag-only patch would not safely implement enrollment, bonding, owner authorization, revocation and recovery, so this batch records the verified defect rather than claiming it fixed.
- No PR was merged; main and production systems were not modified.

## Repository snapshot

Branches:
- main: cc309fa69e49dab4ca53a8c71ee8c73524bcb95c
- audit/2026-11-20-safety-hardening: 92745f89d7875fa23d10708307f7e07669b07478
- feature/independent-ble-module: dd65a52057ca2b5d8e7e53dbb1270df68bacc5ad
- fix/backend-health-probe-connection-lifecycle: e6a7e17411904e94b10982b812b038e0772d9d36

Open PRs:
- #8 Audit hardening: safety interlocks, sensor validity and API safeguards; open, non-draft; head 92745f89; base main.
- #9 Independent BLE module firmware; open, draft; head dd65a520; base audit branch.
- #10 Backend hardening: telemetry range and DB probe lifecycle; open, draft; head e6a7e174; base audit branch.

## CI evidence for audited HEAD

SHA: 92745f89d7875fa23d10708307f7e07669b07478

| Workflow | Run ID | Result |
|---|---:|---|
| Backend service tests | 49439916580 | success |
| Firmware portable core tests | 49439916377 | success |
| Host safety gate tests | 49439916235 | success |
| Push backend | 49439908037 | cancelled by concurrency |
| Push firmware | 49439908144 | cancelled by concurrency |

All steps in the three successful jobs completed successfully.

Backend: PostgreSQL service, checkout, Python setup, install, pip-audit, pytest, OpenAPI YAML validation, Docker build and cleanup.
Firmware: partition validation, BLE schema/default validation, CMake configure/build, CTest, ESP-IDF application build, OTA-slot size check, safe commissioning defaults and artifact upload.
Host: CMake configure/build and CTest.

Firmware artifact:
- Name: sbp-esp32c6-firmware
- Artifact ID: 16832418925
- Size: 422521 bytes
- SHA-256: 01960d5571099e7b8f9dfbd1d5de1d1f7e29dcc304078043d1c02040084eafc7
- Run: 49439916377
- Head SHA: 92745f89d7875fa23d10708307f7e07669b07478
- Created: 2026-12-15T01:40:55Z; expires 2027-03-15T01:37:57Z

This is a CI artifact, not a production release or hardware-validated image.

## Main branch CI state

Main HEAD remains cc309fa69e49dab4ca53a8c71ee8c73524bcb95c. Its combined commit status has no status contexts. The latest main-branch workflow run returned by GitHub is run 44074491646 from 2026-11-17, success, SHA 8cc7513d1c61af4972434fd5700cc45c3ae6021f. No newer main-head CI evidence was returned. An empty status list is not a pass.

## Full-tree audit coverage

The recursive tree at the audited branch HEAD returned 242 entries with truncated=false. All paths were inventoried across GitHub workflows and Dependabot; backend application, migrations, schema, OpenAPI and tests; portable C core, ESP-IDF application, NVS store, host safety gate and tests; hardware documentation, BOM, connector pinout, KiCad PCB/project and schematic files; manufacturing, protocol, OTA, security and threat-model documents; mobile and WeChat scope; scripts and implementation reports.

This is a complete path inventory, not a claim that every source line was formally reviewed or that physical design was validated.

## Findings and release gates

### P0 — BLE telemetry and diagnostics reads are not authenticated

File: firmware/esp-idf/main/ble_service.c

Both telemetry_access() and diagnostics_access() explicitly discard conn_handle and check only READ operation and attribute handle before returning JSON. The GATT characteristics expose READ (and telemetry NOTIFY) without an enforced encrypted/authenticated/authorized access policy in these callbacks. GAP handling logs connection/disconnection and resumes advertising; it does not establish an owner authorization state.

Impact: nearby clients may read telemetry and diagnostic information without device-owner authorization. Read-only does not mean public. This is a production-release blocker.

Required complete fix: secure first-claim/enrollment and owner binding; authenticated BLE pairing with MITM protection and persistent bonding; encrypted/authenticated access at both GATT and application layers; binding bonded identities to the current owner; revocation, transfer and lost-phone recovery; negative tests for unpaired, unencrypted, unauthenticated, non-owner and revoked peers including reconnect/reboot.

Do not enable a partial flag-only change and call the lifecycle complete. Confirm NimBLE security configuration and SDK behavior with compile-time and target-device tests.

### P1 — Hardware actuation remains deliberately absent

The Rev A BOM marks Q1 actuator driver DNP; schematic documentation describes J5 as logic-only and says firmware does not drive the coil or gate. C controller disconnect/restore outputs are requests, not proof of physical switching. Keep Monitor-only behavior until an independent fail-safe power path, engine RUN/UNKNOWN interlock, actuator feedback, reset/brownout behavior and DC interruption ratings are engineered and validated. No HIL or vehicle evidence was available.

### P1 — NVS dual-slot logic is software-only evidence

The implementation reads both slots plus a legacy record, checks validity/generation, rejects equal-generation conflicting bytes, writes the older/absent slot, commits and reads back. It avoids automatic NVS erase. Remaining verification: exhaustive power-cut injection at every NVS write/commit boundary on target hardware, flash wear/endurance, partition migration and brownout behavior. Host mocks do not prove silicon/flash atomicity.

### P1 — Sensor and current-rating boundaries

Firmware config sets SBP_SHUNT_MICRO_OHM=0, so current conversion must remain invalid until a real shunt is selected and commissioned. BOM states no shunt rating is selected; battery-voltage front-end and automotive transient protection are not designed. ±2,000 A is a software telemetry envelope only, not a shunt, contactor, fuse or DC breaking rating. TMP117 mounting point, probe thermal coupling, cable EMI/ESD and per-SKU calibration remain unverified.

### P1 — PCB is not manufacturable

hardware/rev_a/pcb/README.md explicitly identifies the KiCad board as a 100 mm × 70 mm mechanical floorplan only, with no electrical footprints, pads, copper nets, tracks, vias or fabrication layers. BOM still contains TBD parts and unselected transient protection. Do not send this board for fabrication.

### P1 — OTA and key lifecycle are not production-ready

Two OTA slots and an encrypted NVS-key partition are reserved, but partition entries do not enable secure boot, flash encryption, NVS encryption, image signing, anti-rollback, key provisioning or rollback validation. These remain disabled/unverified. Do not activate them without a reviewed key ceremony and irreversible eFuse plan.

### P1 — Backend/MQTT boundary

Device event path verifies signed requests, uses Redis for replay protection/rate limiting and commits event, last-seen and audit records atomically. Backend tests and dependency audit pass on this SHA. MQTT remains a contract/test surface rather than proven end-to-end broker/client deployment. Validate broker TLS, per-device identity/ACL, topic isolation, reconnect and credential rotation before claiming runtime integration.

### P2 — CI coverage and branch drift

Audit-branch workflows pin checkout/setup actions to full commit SHAs and use least-privilege contents:read permissions. Host workflow has a daily schedule; backend and firmware workflows rely on push/PR triggers. Main remains at the older HEAD and has no current check/status evidence. Do not merge automatically; default-branch CI policy must be reviewed and landed through normal PR review.

## Evidence limits

Not verified: physical ESP32-C6 behavior, BLE pairing on target silicon, sensor calibration, shunt accuracy, automotive transient/EMC, thermal, vibration, relay/contactor interruption, HIL, vehicle, production OTA, secure boot, flash/NVS encryption, eFuse state, certification or manufacturing readiness.

No secrets, production credentials, production database, production device or irreversible hardware setting were accessed. No firmware was flashed or released.

## Next priorities

1. Implement and test complete BLE enrollment/bonding/owner authorization/revocation/recovery.
2. Add BLE security negative tests and target-device verification plan.
3. Authenticate and anti-replay protect C6-to-C3 UART messages.
4. Extend NVS fault-injection tests to every persistence boundary; then schedule physical power-cut testing.
5. Freeze electrical component choices and create native KiCad schematic/netlist and routed PCB.
6. Validate engine RUN/UNKNOWN independent interlock and actuator feedback architecture.
7. Complete MQTT TLS/ACL integration tests.
8. Review migration 010 compatibility and rating policy before any production migration.
9. Build OTA signing/rollback/key lifecycle design; do not enable production crypto/eFuse in this phase.
10. Bring CI policy to main only through a reviewed PR and verify actual main-head runs.