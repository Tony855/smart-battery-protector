# Implementation Batch 55 — device timestamp and temperature configuration bounds

Date: 2026-12-02

## Findings and fixes
- Signed device payload timestamps were timezone-checked but not bounded against server time. A device with a clock set far into the future could submit telemetry that becomes the apparent latest sample for a long period. A shared validator now rejects event and telemetry timestamps more than 5 minutes ahead while allowing old timestamps for buffered uploads. The same 300-second constant is reused by request-signature timestamp validation.
- The portable controller accepted a non-positive maximum-temperature threshold while the persistent configuration record rejected it. This mismatch could make an in-memory configuration appear valid when it could never be persisted. The controller now requires a positive threshold, the Kconfig range starts at zero (zero means protection disabled), and boundary tests cover -1, 0 and +1 deci-°C.

## Validation boundary
This batch is committed to the audit branch. Backend, firmware and host-safety workflows on the resulting head determine validation; results will be reported from GitHub Actions, not inferred from the previous batch.

## Remaining risks
- No database migration was added for the positive-voltage constraint because PR #10 still contains a competing migration 010. The API rejects zero but direct SQL can still insert it.
- The backend current envelope remains ±1,000 A while firmware software configuration allows up to ±2,000 A; do not widen without an approved shunt, conductor, fuse and DC interruption rating.
- BLE sensor-validity fields are not yet mapped end-to-end into the cloud API.
- ESP32-C6 remains monitor-only. Physical actuator, independent hardware interlock, HIL, vehicle, EMC/thermal, production OTA, signing, secure manufacturing and eFuse behavior remain unverified or unimplemented.
