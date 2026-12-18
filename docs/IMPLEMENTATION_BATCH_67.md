# Implementation Batch 67 — Daily engineering audit

Date: 2026-12-14 (Asia/Phnom_Penh)
Repository: Tony855/smart-battery-protector
Audited branch HEAD: e7a44fb41b70356571246a78d51bc14e0d3a13cf
Main HEAD: cc309fa69e49dab4ca53a8c71ee8c73524bcb95c

## Evidence captured

- Repository default branch is main; repository reports pushed_at 2026-12-13T01:41:50Z.
- Recursive Git tree for audited HEAD returned 240 entries, truncated=false.
- Four branches:
  - audit/2026-11-20-safety-hardening: e7a44fb41b70356571246a78d51bc14e0d3a13cf
  - feature/independent-ble-module: dd65a52057ca2b5d8e7e53dbb1270df68bacc5ad
  - fix/backend-health-probe-connection-lifecycle: e6a7e17411904e94b10982b812b038e0772d9d36
  - main: cc309fa69e49dab4ca53a8c71ee8c73524bcb95c
- Three open PRs:
  - #8 audit hardening, non-draft, head e7a44fb..., base main
  - #9 independent BLE module, draft, head dd65a520...
  - #10 backend hardening / migration 010, draft, head e6a7e174...
- The three PR checks for HEAD e7a44fb all completed successfully:
  - Backend run 49052458151; all job steps success, including pip-audit, pytest, OpenAPI YAML validation and Docker build.
  - Firmware run 49052458188; all job steps success, including partition validation, BLE schema check, CMake/CTest, ESP-IDF build, OTA-slot size check, safe defaults and artifact upload.
  - Host Safety run 49052458192; configure/build/CTest success.
- Two push runs for the same SHA were cancelled by same-branch concurrency:
  - 49052453960 Backend
  - 49052453970 Firmware
  These are cancelled push attempts, not failed PR checks.
- The firmware artifact for this exact HEAD is artifact 16649664946, 422,197 bytes, GitHub digest sha256:a0d9b428a6f4cb3bf432a37d89e6fce44a2e9c98f3e5980841d178bd82451107, created 2026-12-13T01:49:39Z, expires 2027-03-13. This is a CI artifact, not a production release.
- Main HEAD currently has zero Check Runs and zero commit status contexts. The combined status endpoint reports pending with total_count=0; this is absence of evidence, not a failing test.

## Full-repository scope

The recursive tree contains 240 entries and was not truncated. The inventory includes firmware portable C core and tests, ESP-IDF application, backend API and PostgreSQL migrations/tests, protocol/docs, CI workflows, hardware/PCB files and implementation/audit documentation. This run inspected the complete tree inventory and selected high-risk source files; it did not claim line-by-line review of all 240 entries.

## Confirmed high-priority findings

### P0 — BLE data exposure remains unresolved

At this HEAD, firmware/esp-idf/main/ble_service.c implements telemetry_access() and diagnostics_access() as read callbacks. Both discard conn_handle and only check operation/attribute handle before returning JSON. No per-connection encryption, authenticated pairing, or owner authorization check is present in these callbacks. The GATT characteristics are READ (telemetry also NOTIFY). The CI step named “Validate BLE schema defaults and read-only permissions” checks schema/default contracts; it does not prove BLE peer authentication.

Do not attempt a superficial flag-only fix. A correct remediation needs a defined pairing/bonding policy, authenticated MITM-capable association appropriate to device IO capabilities, owner enrollment/binding, revocation, transfer/reset and lost-phone recovery, plus negative tests. Until that lifecycle is implemented and tested, BLE telemetry confidentiality is a production release blocker. No secrets or production credentials were changed.

### P1 — Firmware control remains monitor-only

The project status says physical actuator output is not implemented and ESP32-C6 build guard prevents enabling protection. This is an appropriate engineering boundary. Engine RUN/UNKNOWN physical interlock, reset/brownout behavior, contactor DC interrupt rating and independent hardware fail-safe remain unverified. Do not enable actuator output based on host tests.

### P1 — PCB is not manufacturable

hardware/rev_a/pcb/README.md explicitly identifies the KiCad design as a 100 x 70 mm mechanical floorplan template without electrical footprints, pads, copper nets, tracks, vias or fabrication layers. It is not a manufacturing release.

### P1 — Migration 010 is not in the audited migration set

The recursive tree at this HEAD contains migrations 001–009. PR #10 proposes migration 010 and a ±2,000 A software telemetry envelope. That software range is not a shunt, contactor, fuse, thermal or DC breaking-capacity rating. No production migration was executed.

### Backend positive evidence

The inspected device event ingestion code authenticates signed requests, applies replay/rate controls, and commits event insertion, last_seen update and audit row in one transaction; audit failure rolls back. Telemetry ingestion authenticates signed requests, validates units/ranges/timestamps and commits sample plus last_seen update transactionally. Backend tests pass on the audited HEAD. MQTT runtime broker/client integration remains incomplete per project status.

### CI supply-chain state

The audited branch workflows now declare contents: read, schedule triggers and use full commit SHAs for checkout/setup-python/artifact upload. This is positive evidence for the audited branch only. It has not landed on main. Main has no current checks/status contexts, and default-branch scheduled workflows must be present on main to run on schedule.

## Progress / outstanding work

- Portable C core, sensor conversions, NVS dual-slot software tests and ESP-IDF monitor-mode build have CI evidence.
- Backend API/PostgreSQL tests and dependency audit have CI evidence.
- BLE peer identity/owner authorization remains incomplete.
- UART message authentication/anti-replay remains incomplete.
- Hardware engine interlock, actuator path and physical power interruption validation remain incomplete.
- PCB electrical schematic/layout/BOM manufacturing package remains incomplete.
- MQTT runtime integration and production OTA signing/provisioning lifecycle remain incomplete.
- Mobile applications remain incomplete.
- HIL, real vehicle, sensor calibration, EMC, thermal, certification, production OTA and eFuse validation are NOT verified.

## Actions taken

This batch adds an evidence-based audit record only. No code-level BLE security change was made because a safe fix requires an explicit complete security lifecycle rather than an unauthenticated fallback or an unverified pairing assumption. No main branch update, PR merge, production database migration, production key operation, eFuse programming, OTA enablement, firmware release or physical device operation was performed.

## Next priorities

1. Design and implement BLE authenticated owner enrollment/bonding/revocation/recovery, then negative tests.
2. Add UART authenticated message framing and anti-replay.
3. Expand NVS power-loss fault injection across every write/commit boundary; retain hardware power-cut testing as unverified.
4. Specify and test engine RUN/UNKNOWN hardware interlock and independent fail-safe path before any actuator enablement.
5. Review migration 010 against legacy data and a hardware-rated measurement envelope before any production application.
6. Complete KiCad electrical schematic, footprints, routing, ERC/DRC and manufacturing outputs.
7. Implement MQTT runtime transport with TLS and device authorization.
8. Port the tested workflow hardening to main only through a reviewed PR; establish required checks and confirm default-branch scheduled runs.
