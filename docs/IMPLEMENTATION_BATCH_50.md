# Implementation Batch 50 — fault-safe outputs and read-only member access

Date: 2026-12-01

## Scope and findings

The full tracked tree was inventoried (188 files across backend, firmware, hardware, protocol, docs, CI and product-scope directories). The critical controller and backend paths were reviewed in addition to the open PRs and current Actions evidence.

Two code-level issues were safe to correct without choosing a power-stage rating or changing account policy:

1. The portable controller emitted `disconnect_request=true` for overtemperature and overcurrent whenever engine state was OFF and actuator feedback was CLOSED. The host safety gate rejects every action while overtemperature/overcurrent/fault is active, and no DC breaking envelope is approved. The portable controller now latches `FAULT_LOCKED` without emitting disconnect or restore requests for either fault. Tests assert both outputs remain false.
2. The owner/admin member-list GET path reused a helper that always executed `SELECT ... FOR UPDATE`. The helper now supports an explicit lock option; GET uses a non-locking authorization read, while mutation paths retain the default row lock. Route-level regression tests cover both behaviors.

## Commit

- Branch: `audit/2026-11-20-safety-hardening`
- Commit: `3a240fe71d33db6d728467039f3827e86c0b38fa`
- PR #8 remains open and unmerged.

## Validation

- Host safety workflow 46566935042: 1/1 passed.
- Backend workflow 46566935183: 85 passed; strict pip-audit passed; OpenAPI validation and Docker build passed. One non-failing Starlette/httpx deprecation warning remains.
- Firmware workflow 46566935095: 6/6 portable C tests passed; ESP-IDF 5.4 build, 4 MiB partition validation, OTA slot-size check and safe-default checks passed.
- Firmware artifact 15448851612: 422,030-byte ZIP; SHA-256 `d0c4627183420c07df2d17014be9a3cae7f5b3c56a910a4779f8ea7971c8aa14`. C6 app binary 670,544 bytes / 1,900,544-byte slot (35.3%).
- Artifact flasher metadata was inspected: engineering images are unencrypted. No flashing or release occurred.

## Remaining blockers and risks

- No actuator driver exists. The state machine still lacks a fully specified actuator command/feedback timeout and a validated DC interruption envelope; do not enable a physical output.
- The ESP32-C6 BLE service remains unencrypted/unauthenticated. The separate C3 BLE bridge is in PR #9 and is not yet wired to a C6 UART transmitter.
- PR #10 contains a separate backend readiness/current-envelope update; it remains unmerged.
- GitHub Actions still use mutable version tags in this branch; immutable action SHA pinning remains a supply-chain hardening task.
- Native electrical schematic, routed PCB, ERC/DRC, Gerbers, power front-end, shunt and protection coordination remain incomplete.
- No physical flash power-cut/endurance, HIL, vehicle, RF, EMC, thermal, certification, production OTA or eFuse verification is claimed.


## Follow-up lock-race correction
- Commit `4430cb0e94da9d273f30b066f58cd320eab671c8` replaced the initial non-locking GET authorization with the shared row lock described above.
- Backend runs 46567749586 and 46567758514 both passed 85 tests, strict pip-audit, OpenAPI validation and Docker build. The duplicate push/PR execution was later removed by Batch 52 concurrency groups.
