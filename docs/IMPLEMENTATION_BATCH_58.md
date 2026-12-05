# Implementation Batch 58 — full repository audit (2026-12-05)

## Snapshot
- Audited branch: `audit/2026-11-20-safety-hardening`
- Starting HEAD: `c4a23f2872371c626188bebbf097ba50c941b892`
- Audit findings commit: `2d0d2d83dbe9e560f5bb553c89b437b9f4a619a5`
- Main remains unchanged at `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c`.
- PR #8 remains open; PR #9 and #10 remain Draft. No PR was merged.

## Work completed
- Re-read the current main README and project status, the audit PR head and changed-file inventory, and all three open PR metadata/diffs.
- Re-queried branch names, exact PR-head workflow runs, combined statuses, job steps and firmware artifact metadata.
- Reviewed the C6 GATT service, backend audit writer, PR #9 C3 BLE GATT/UART bridge, PR #10 migration 010, and main-vs-audit workflow differences.
- Added `docs/ENGINEERING_AUDIT_2026-12-05.md` with reproducible findings F-001 through F-005 and explicit verification boundaries.

## Exact-head CI
For starting HEAD `c4a23f2872371c626188bebbf097ba50c941b892`:
- Backend run 47242480071: success — dependency audit, tests, OpenAPI validation and API container build.
- Firmware run 47242480097: success — partition check, BLE schema check, CMake build/CTest, ESP32-C6 ESP-IDF build, OTA-slot size gate, safe commissioning defaults and artifact upload.
- Host Safety run 47242480153: success — configure, build and tests.
- Combined commit status contexts: none returned; workflow runs are the available check evidence.
- Push runs 47242478441 and 47242478668 were cancelled as superseded by PR validation, not test failures.
- Firmware artifact 15792286239: 422,092 bytes; SHA-256 `e1feebe84f8be450399c606e8a0309c9831db5709d6f16478b5d8754f3b2de52`. Not flashed or released.

## Findings and disposition
1. P0 release blocker: C6 BLE telemetry and diagnostics GATT characteristics permit unauthenticated, unencrypted reads. Fix requires approved enrollment/identity/recovery policy and per-connection negative tests; merely enabling Just Works encryption is insufficient.
2. P1: PR #9 C3 BLE module uses bonding/Secure Connections but `sm_mitm=0` and no-I/O Just Works. It does not authenticate the owner's client.
3. P1: C3 UART framing has CRC/sequence/length checks but no sender authentication. CRC is not a MAC; physical injection threat boundary must be decided and documented before integration.
4. P1: main's workflow still has floating action tags, no explicit least-privilege workflow permissions and older path/schedule coverage; main project status is stale. PR #8 already carries corresponding hardening, so no duplicate change was made.
5. P1: PR #9 and #10 remain stacked on old base SHA `049e5a02075be271dc339f3433f17097d6a98222`; PR #9 reports non-mergeable. No forced rebase/retarget was attempted.

## Why no runtime BLE change was made
A production-safe fix needs product decisions for initial ownership proof, MITM-resistant association, lost-phone recovery, service access, revocation and manufacturing key custody. Implementing a pairing flag without those controls would create a misleading security claim. The safe action in this batch is to document the concrete exposure and keep release blocked pending the security design.

## Next batch
- Define testable BLE enrollment and recovery options with explicit trust boundaries, without generating keys or enabling production NVS encryption.
- Add host-testable authorization state-machine tests once the policy is approved.
- Review C3 UART physical boundary and authenticated-frame requirement.
- Continue full review of actuator/engine interlock, NVS power-fail cases, sensor validity propagation, database audit immutability and migration ordering.
- Reconcile PR #9/#10 bases only after complete diff and resulting CI review.

## Safety boundary
No production credentials or keys were accessed/generated. No database migration, branch protection change, PR merge, firmware release/flash, OTA enablement, Secure Boot/Flash/NVS Encryption enablement, eFuse, HIL, vehicle, EMC, thermal or certification operation was performed. Hardware and production behavior remain unverified.
