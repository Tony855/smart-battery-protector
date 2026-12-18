# Engineering audit findings — 2026-12-05

This review is anchored to audit branch HEAD `c4a23f2872371c626188bebbf097ba50c941b892`, PR #8 head. It is a source review, not a hardware or product safety approval.

## Verified current-head CI

Pull-request event runs for this exact SHA:
- Backend service tests: run 47242480071 — success. Dependency audit, tests, OpenAPI validation and API container build all succeeded.
- Firmware portable core tests: run 47242480097 — success. Partition validation, BLE schema/read-only contract validation, CMake build/CTest, ESP32-C6 ESP-IDF build, OTA-slot size gate, safe-default verification and artifact upload all succeeded.
- Host safety gate: run 47242480153 — success. Configure, build and test succeeded.
- Combined commit status contexts: none returned. The three workflow conclusions above are the actual check evidence.
- Push-event runs 47242478441 and 47242478668 were cancelled after PR-event validation started; these are superseded runs, not failing tests.

Firmware artifact:
- ID 15792286239, name `sbp-esp32c6-firmware`, 422,092 bytes.
- SHA-256 `e1feebe84f8be450399c606e8a0309c9831db5709d6f16478b5d8754f3b2de52`.
- CI artifact only; not flashed, signed for production, or released.

## Findings

### F-001 — C6 BLE GATT telemetry and diagnostics are readable without link security (P0 release blocker)

In `firmware/esp-idf/main/ble_service.c`, both characteristics are declared with `BLE_GATT_CHR_F_READ` and their access callbacks do not inspect the connection descriptor or security state. The C6 implementation therefore does not enforce encrypted or authenticated access. The advertisement is general/undirected, so nearby clients can discover the service.

Impact: battery/vehicle telemetry and boot diagnostics can be disclosed to nearby unauthorised BLE clients. This is not a claim that remote actuation is possible; the service is read-only.

Required remediation: define and approve the owner enrollment, MITM-resistant association, recovery and service-access policy; then enforce the resulting security level in GATT permissions and per-connection authorization, with negative tests for unpaired, encrypted-but-untrusted, revoked and concurrent clients. Do not treat Just Works encryption as MITM-resistant identity.

### F-002 — Independent C3 BLE module provides encryption but not MITM identity (P1 release blocker)

PR #9's `firmware/ble-module/main/ble_service.c` enables bonding, Secure Connections and encrypted reads, but explicitly sets `sm_mitm = 0` and `BLE_HS_IO_NO_INPUT_OUTPUT`. This is Just Works. It provides link encryption but does not prove the peer is the device owner's authorised phone/service tool.

The PR correctly documents this limitation. Keep it Draft until authenticated enrollment and recovery are designed and negative-tested. Bond persistence also does not by itself prove at-rest key protection; NVS encryption and manufacturing key custody remain unverified and must not be enabled without an approved provisioning plan.

### F-003 — UART bridge framing has integrity detection, not sender authentication (P1 integration risk)

The C3 UART frame uses CRC-16/CCITT, sequence numbers and bounded lengths. CRC detects accidental corruption but is not a message authentication code. Any party able to inject bytes onto the physical UART can forge telemetry frames and CRC values.

Before hardware integration, define the physical tamper boundary and threat model. If the interconnect is externally accessible or crosses an untrusted boundary, add authenticated framing with provisioned keys and replay protection; otherwise document the protected enclosure/PCB boundary and validate it physically. No key or hardware assumption is invented here.

### F-004 — Main branch workflow policy is materially behind the audit branch (P1 maintenance risk)

The current `main` workflow file uses floating action tags (`checkout@v4`, `upload-artifact@v4`), lacks explicit least-privilege workflow permissions and does not include the daily schedule/path coverage present in the PR #8 version. Main's `docs/PROJECT_STATUS.md` is dated 2026-11-17 and describes older migrations and earlier verification state. PR #8 contains the corresponding hardened workflow and status/documentation updates.

Main HEAD `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c` returned no push workflow runs and no commit status contexts in the current query. This means main has no current evidence from those queried endpoints; it does not prove the workflow never ran under another event or that no external checks exist.

Remediation is already represented in PR #8; do not duplicate the same changes on main or merge without review.

### F-005 — PR #9 and #10 remain stacked on an old base

PR #9 and #10 are Draft and their recorded base SHA is `049e5a02075be271dc339f3433f17097d6a98222`, while PR #8 now points at `c4a23f2872371c626188bebbf097ba50c941b892`. PR #9 currently reports non-mergeable. Rebase/retarget only after reviewing the complete diff and CI on the resulting head; do not force-update either branch or merge automatically.

## Scope not verified by this review

No physical actuator, engine interlock wiring, high-current path, shunt calibration, automotive transient/load-dump, thermal, EMC, HIL, vehicle, manufacturing, certification, production OTA, Secure Boot, Flash Encryption, NVS Encryption or eFuse verification was performed. Software CI does not establish any of those properties.
