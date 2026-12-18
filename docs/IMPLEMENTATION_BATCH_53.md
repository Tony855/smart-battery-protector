# Implementation Batch 53 — backend readiness and connection lifecycle

Date: 2026-12-02

## Scope
Continue the full-repository audit from audit branch head `4bea7e989ca1c9777df1cba590a71909827c9dcd`. No production credentials, databases, devices, firmware releases or hardware configuration were accessed.

## Findings and fixes
- Fixed a PostgreSQL readiness-probe connection leak. Psycopg's connection context manager does not close the connection; the probe now closes it in a `finally` block after success or query failure.
- Readiness previously checked PostgreSQL only, although device event/telemetry endpoints also require Redis for rate limiting and nonce replay protection. Added a Redis ping and made `/health/ready` fail closed when Redis is unavailable.
- Added regression tests for PostgreSQL connection cleanup on success/failure, Redis probe success/failure and readiness behavior when Redis is down.
- Updated the service deployment guide to distinguish liveness from readiness dependencies.

## Validation
- This commit is the validation target. Backend, firmware and host-safety workflows are expected to run from the open PR after the branch update. Do not treat this entry as a claim that those new runs have passed; record their actual results from GitHub Actions.
- The pre-change head `4bea7e989ca1c9777df1cba590a71909827c9dcd` had successful PR checks: Backend run 46789785758 (88 tests, pip-audit clean, OpenAPI validation and Docker build), Firmware run 46789785823 (ESP-IDF build and partition/default checks), and Host Safety run 46789785794 (1/1 test).
- No production database migration was run. No PR was merged.

## Remaining risks
- Device telemetry API/database current range remains ±1,000 A while firmware configuration accepts up to ±2,000 A. PR #10 proposes migration 010 and matching contract changes but is draft, based on an older audit head, and requires explicit review of the software envelope against the not-yet-approved hardware current rating. This batch does not import that policy change.
- Telemetry ingestion still does not carry the BLE schema's separate sensor-validity flags.
- Hardware, physical actuator, HIL, vehicle, EMC/thermal, production OTA, signing, Secure Boot/Flash Encryption and eFuse behavior remain unverified or unimplemented.

## Safety boundary
The ESP32-C6 remains monitor-only. No production OTA, eFuse, hardware programming, production database migration, PR merge or release operation was performed.
