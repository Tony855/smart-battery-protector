# Implementation Batch 55 — device timestamp and temperature configuration bounds

Date: 2026-12-02

## Findings and fixes
- Signed device payload timestamps were timezone-checked but not bounded against server time. A device with a clock set far into the future could submit telemetry that becomes the apparent latest sample for a long period. A shared validator now rejects event and telemetry timestamps more than 5 minutes ahead while allowing old timestamps for buffered uploads. The same 300-second constant is reused by request-signature timestamp validation.
- The portable controller accepted a non-positive maximum-temperature threshold while the persistent configuration record rejected it. This mismatch could make an in-memory configuration appear valid when it could never be persisted. The controller now requires a positive threshold, the Kconfig range starts at zero (zero means protection disabled), and boundary tests cover -1, 0 and +1 deci-°C.

## Validation
- Batch 55 code head `8a20d7c239208403cc4dc029853117fa73a9db79`: Backend run 46793385801 succeeded (103 tests, strict pip-audit, OpenAPI YAML validation and Docker image build); Firmware run 46793385641 succeeded (6/6 portable C tests, ESP-IDF 5.4.5 build, partition and safe-default checks); Host Safety run 46793385717 succeeded (1/1 test).
- ESP32-C6 engineering artifact 15561229598: 422,087-byte ZIP, SHA-256 `51c439e943fbbcb4fd0d8b2642b5dee4a2047fb55c87790ff13f8821807c3956`; application image 670,752 / 1,900,544 bytes (35.3%). Flash metadata marks all images unencrypted. Artifact was inspected, not flashed or released.
- Backend reports one non-failing Starlette TestClient/httpx deprecation warning. No production database migration, firmware release, hardware test or PR merge was performed.

## Remaining risks
- No database migration was added for the positive-voltage constraint because PR #10 still contains a competing migration 010. The API rejects zero but direct SQL can still insert it.
- The backend current envelope remains ±1,000 A while firmware software configuration allows up to ±2,000 A; do not widen without an approved shunt, conductor, fuse and DC interruption rating.
- BLE sensor-validity fields are not yet mapped end-to-end into the cloud API.
- ESP32-C6 remains monitor-only. Physical actuator, independent hardware interlock, HIL, vehicle, EMC/thermal, production OTA, signing, secure manufacturing and eFuse behavior remain unverified or unimplemented.
