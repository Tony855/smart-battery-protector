# Implementation Batch 63 — 2026-12-10

## Scope and evidence

This batch records a fresh GitHub verification of `Tony855/smart-battery-protector`.
The audited branch head used for this verification is
`98848e8007966bc95525e57c6e9ca6393566722f` on
`audit/2026-11-20-safety-hardening`. The default branch remains
`main` at `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c`.

Four branches were returned:
- `main`
- `audit/2026-11-20-safety-hardening`
- `feature/independent-ble-module`
- `fix/backend-health-probe-connection-lifecycle`

Open PRs:
- #8 audit hardening (open, non-draft)
- #9 independent BLE module (open, draft)
- #10 backend hardening / migration 010 (open, draft)

No PR was merged and main was not modified.

## Latest-head CI

Three pull-request workflow runs for `98848e8` completed successfully:

| Workflow | Run ID | Result |
|---|---:|---|
| Firmware portable core tests | 48206670184 | success |
| Host safety gate tests | 48206670182 | success |
| Backend service tests | 48206670281 | success |

Firmware job steps passed: 4 MiB partition validation, BLE schema/read-only contract validation, CMake configure/build/test, ESP32-C6 ESP-IDF build, OTA-slot size check, safe commissioning defaults and artifact upload.

Backend job steps passed: container initialization, dependency installation, pip-audit, tests, OpenAPI YAML validation and API container build.

Host safety configure/build/test passed.

The combined commit-status endpoint returned no status contexts. The three workflow runs above are the actual CI evidence; empty commit statuses are not interpreted as passing checks.

Firmware artifact:
- ID: `16239351382`
- Name: `sbp-esp32c6-firmware`
- Size: 422,120 bytes
- SHA-256: `c40056554946f21bcd87667ee5884294dd1a31da0e64569cfce9e1b75a255f97`
- Built from: `98848e8007966bc95525e57c6e9ca6393566722f`
- Created: 2026-12-09 01:41:56 UTC
- Expires: 2027-03-09 01:39:25 UTC

This is a CI artifact, not a production release. It was not flashed or deployed.

## Confirmed code-level BLE finding

The current audit-branch file
`firmware/esp-idf/main/ble_service.c` was fetched and inspected.

Both telemetry and diagnostics characteristics advertise `BLE_GATT_CHR_F_READ`.
Their access callbacks explicitly discard `conn_handle` and do not check link
encryption, authenticated pairing, or device-owner authorization. The telemetry
characteristic also permits notifications.

This matches the PR's stated development boundary: BLE is read-only,
unauthenticated and unencrypted development telemetry. It remains unsuitable
for production or sensitive field deployment. Do not treat the passing BLE
schema/read-only CI check as an authorization/security test.

Safe remediation is blocked on a product security design covering enrollment,
owner binding, authenticated MITM-capable pairing or an equivalent application
authentication protocol, key storage/rotation/revocation, lost-phone recovery,
device transfer and service access. No ad-hoc Just Works change is made here.

## Hardware and safety boundary

The checked PCB README explicitly identifies the Rev A board as a mechanical
100 mm × 70 mm floorplan only, with no electrical footprints, pads, copper nets,
tracks, vias or fabrication layers. It is not manufacturable.

The current CI evidence does not establish:
- physical actuator or engine-interlock safety;
- sensor calibration or automotive transient immunity;
- NVS behavior under real power interruption;
- HIL, vehicle, EMC or thermal qualification;
- production OTA, Secure Boot/flash-encryption provisioning or eFuse state.

No production credentials, keys, hardware fuses, production databases or devices
were accessed. No migration, firmware release, flash operation or PR merge was
performed.

## Remaining priorities

1. Keep unauthenticated C6 BLE telemetry explicitly development-only; implement
   authorization only after the ownership/enrollment/key lifecycle is specified.
2. Define and test the C6–C3 UART physical trust boundary and message
   authentication/replay model.
3. Complete independent hardware engine interlock and de-energize-safe design.
4. Add target-based power-cut testing for NVS dual-slot recovery.
5. Review migration 010 against actual rated hardware and legacy data before any
   production application.
6. Replace the mechanical PCB floorplan with a reviewed electrical schematic,
   selected parts, routed board and ERC/DRC/manufacturing outputs.
7. Verify default-branch CI configuration separately; successful PR checks do
   not prove scheduled workflows are active on main.

## Result

Batch 63 is an evidence and status update only. The parent code head has three
successful CI workflows, but no new code remediation is claimed in this batch.
The new documentation commit itself must receive its own workflow result before
it can be described as independently CI-verified.
