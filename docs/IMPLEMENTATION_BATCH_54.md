# Implementation Batch 54 — backend authorization and telemetry validation

Date: 2026-12-02

## Scope
Full-project audit continuation from audit branch head `05fd6e021dff8e0a9b2b15736075bbbb426f38b7`. Changes are confined to the existing audit branch; main and all open PRs remain unmerged. No production credentials, databases, devices, firmware releases or hardware configuration were accessed.

## Findings and fixes
- **Credential revocation consistency:** device authentication previously trusted `credential_status='active'` without also requiring `revoked_at IS NULL`. A partially updated/inconsistent row could therefore remain usable. The credential lookup now fails closed if a revocation timestamp exists, with a SQL-contract regression test.
- **Membership revocation race:** device read APIs authorized a member, then fetched telemetry/events/status in a later SQL statement without holding a lock. A concurrent membership revoke or account/device update could race between those statements. The shared authorization helper now takes `FOR SHARE OF b, u, d` and holds it through the caller's read transaction, matching the member-list authorization policy. A regression assertion protects the lock.
- **Invalid zero-voltage telemetry:** the INA228 conversion helper rejects 0 V as an invalid battery measurement, but the API accepted zero. API validation now requires `0 < battery_voltage_v <= 60` and tests zero/negative inputs. OpenAPI and API contract documentation now match.
- **Readiness contract drift:** OpenAPI described `/health/ready` as PostgreSQL-only even though the endpoint requires both PostgreSQL and Redis. The summary, response description and contract tests now match runtime behavior.

## Validation
- Resulting audit head `629a5ba56c07086a51b83db2f2fd61a0689d60e4`: Backend run 46792495532 succeeded (98 tests, pip-audit, OpenAPI YAML validation and Docker build); Firmware run 46792495583 succeeded (6/6 portable C tests, ESP-IDF 5.4.5 build, partition and safe-default checks); Host Safety run 46792495718 succeeded (1/1 test).
- The ESP32-C6 engineering artifact 15562975892 is 422,100 bytes (SHA-256 `7e6906f89d4a1cd93ad92d59e2109d3f0281c9e5567054c5bca54f8c3e2d2153`). The application image is 670,752 / 1,900,544 bytes (35.3%); flasher metadata marks all images unencrypted. It was inspected, not flashed or released.
- Backend emits one non-failing Starlette TestClient/httpx deprecation warning. No production database migration was run and no PR was merged.

## Deliberately deferred
- No migration 010 was added: open PR #10 already contains a competing migration 010 for a proposed current-range widening. The database currently still permits direct SQL insertion of 0 V; the API ingestion route rejects it. A database constraint must be added in a later, correctly ordered migration after the competing migration is resolved.
- No change was made to the ±1,000 A backend/database current envelope or ±2,000 A firmware software ceiling. The correct value depends on an unapproved shunt/current/DC interruption rating.
- No changes were made to the BLE Just Works pairing policy, NVS encryption, Secure Boot, Flash Encryption, production OTA or eFuse configuration.

## Remaining engineering risks
- ESP32-C6 remains monitor-only; no physical actuator driver or independent hardware safety chain exists.
- NVS journal has host fault-injection coverage only; physical flash power-cut, brownout and endurance behavior are unverified.
- Independent ESP32-C3 BLE firmware remains a draft reference; C6 UART transmit integration is absent, pairing lacks MITM identity, and bond keys are not encrypted at rest.
- KiCad board remains a mechanical floorplan only; no native electrical schematic, routed PCB, Gerbers, ERC/DRC, current shunt, transient front-end or power stage is released.
- MQTT runtime, mobile, WeChat and admin applications are not implemented.
- Production signing, OTA, anti-rollback provisioning, secure manufacturing key injection and hardware/HIL/vehicle/EMC/thermal/certification evidence remain absent.
