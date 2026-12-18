# Implementation Batch 65 — 2026-12-12

## Audited revision and repository state

- Default branch: `main`.
- Main SHA: `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c` (PR #8 base SHA).
- Audit branch / PR #8 HEAD at inspection: `4820a314a32b6adb09560fd8c5d3d2b8f2459d2e`.
- Branches returned by GitHub: `main`, `audit/2026-11-20-safety-hardening`, `feature/independent-ble-module`, `fix/backend-health-probe-connection-lifecycle`.
- Open PRs: #8, #9, #10. No PR was merged.
- PR #8: open, non-draft, mergeable=true; 164 commits and 124 changed files. Mergeability is not an approval or release decision.
- PR #9: open draft, mergeable=false; ESP32-C3 BLE transport is provisional.
- PR #10: open draft, mergeable=false; migration 010 remains unapproved for production.

## Exact-head Actions evidence

For audit HEAD `4820a314a32b6adb09560fd8c5d3d2b8f2459d2e`:

| Event / workflow | Run ID | Result |
|---|---:|---|
| pull_request — Host safety gate tests | 48690940505 | success |
| pull_request — Backend service tests | 48690940693 | success |
| pull_request — Firmware portable core tests | 48690940547 | success |
| push — Firmware portable core tests | 48690933864 | cancelled |
| push — Backend service tests | 48690933861 | cancelled |
| schedule | — | no run returned |

The three PR runs' jobs and steps were inspected. Host Configure/Build/Test passed. Backend PostgreSQL container, pinned checkout/setup-python, dependency audit, tests, OpenAPI validation and Docker build passed. Firmware partition validation, BLE schema/read-only contract check, CMake, CTest, ESP-IDF build, OTA slot check, commissioning-default check and artifact upload passed.

Combined legacy commit statuses returned an empty list. This does not negate the three successful workflow runs. Push runs were cancelled; the matching PR runs completed successfully. No failed job was found on the exact HEAD, so no failure log was applicable.

Firmware artifact:
- ID: `16476192818`
- Name: `sbp-esp32c6-firmware`
- Size: 422,190 bytes
- SHA-256: `8c1bcc00ac1e277c682a6202954c97d0dbe34f6b52e8822374708d60ca1d55f7`
- Built from the exact audit HEAD above; expires 2027-03-11.
- CI artifact only; not flashed, signed for production, or released.

## Confirmed source finding: C6 BLE authorization

Inspected `firmware/esp-idf/main/ble_service.c` at the exact audit HEAD. Both `telemetry_access` and `diagnostics_access` explicitly discard `conn_handle`, validate only read operation and attribute handle, and append their JSON buffers. GATT characteristics expose READ (telemetry also NOTIFY). These callbacks do not check link encryption, authenticated pairing, or device-owner authorization.

This is a confirmed production-blocking exposure if telemetry/diagnostics are treated as private. The passing CI step named “Validate BLE schema defaults and read-only permissions” verifies the schema/read-only contract only; it does not establish runtime authentication or authorization. Do not represent it as a BLE security test.

No quick permission-flag-only patch was applied: selecting a production enrollment/owner-recovery/MITM and key-revocation model is an architectural security decision. Until that model is implemented and negative-tested, keep the C6 BLE service explicitly development-only and do not expose sensitive data or release it in production.

## Other confirmed engineering limits

- `hardware/rev_a/pcb/README.md` explicitly describes a 100 mm × 70 mm mechanical floorplan template without electrical footprints, pads, copper nets, tracks, vias or fabrication layers. It is not manufacturable.
- PR #9 declares Just Works pairing without MITM; enrollment is still a blocker. ESP32-C3 selection, UART electrical interface, isolation, power, antenna and PCB remain provisional.
- PR #10 proposes migration 010 widening a software telemetry constraint to ±2,000 A. This is not a shunt, connector, contactor, fuse or DC breaking-capacity rating. No production migration was run.
- MQTT runtime broker/client remains unimplemented per PR #8 description; contract tests are not runtime integration.
- ESP32-C6 remains monitor-only. No physical actuator output is implemented.

## Scope and evidence limits

This run rechecked repository metadata, all four branch names, all three open PR metadata, exact-HEAD workflow runs, job steps, combined statuses, firmware artifact metadata, the BLE service source and PCB manufacturing README. It did not obtain a complete current recursive tree or inspect every file body in this run; therefore this record does not claim a fresh line-by-line re-audit of every repository file. Full subsystem audit remains ongoing.

No physical hardware, HIL, vehicle, sensor calibration, power-failure, EMC, thermal, certification, production OTA, Secure Boot/Flash Encryption, eFuse, production credentials or production database evidence was available. These remain unverified/not performed.

## Safety actions

No PR merge, main-branch write, production migration, production key generation, production encryption/OTA enablement, firmware release, eFuse programming, device flashing or production-device operation was performed.

## Next priority

1. Define and implement BLE enrollment, authenticated owner binding, revocation, transfer and recovery; add unauthenticated/unencrypted/revoked-client negative tests.
2. Keep production telemetry exposure blocked until authorization tests pass.
3. Specify UART cryptographic message authentication and replay protection across C6–C3; CRC/sequence alone is not authentication.
4. Complete independent engine interlock and physical DC disconnect safety design with hardware evidence.
5. Validate NVS power-fail recovery on target hardware.
6. Review migration 010 against product electrical ratings and historical data before any production deployment.
7. Complete KiCad electrical schematic, footprints, routing, ERC/DRC and fabrication outputs.
8. Implement and test MQTT runtime with TLS and per-device authorization.
9. Bring CI hardening and scheduled audit into main only through reviewed PR; no main modification was made here.
