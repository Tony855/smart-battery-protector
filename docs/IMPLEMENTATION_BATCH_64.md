# Daily engineering audit — Batch 64

Date: 2026-12-11

## Repository state (live GitHub API)

- Default branch `main`: `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c` (commit dated 2026-11-17).
- Audit branch `audit/2026-11-20-safety-hardening`: `eb380ed14bb8c40cc2ab54e8a741964f2e5dff5c`.
- Other branches: `feature/independent-ble-module` at `dd65a52057ca2b5d8e7e53dbb1270df68bacc5ad`; `fix/backend-health-probe-connection-lifecycle` at `e6a7e17411904e94b10982b812b038e0772d9d36`.
- Open PRs: #8, #9, #10. PR #8 head is the audit branch SHA above; base is main. GitHub reports `mergeable=true`, `mergeable_state=unstable`, 163 commits and 123 changed files. This is not approval to merge.
- PR #9 and #10 remain Draft and target the audit branch as base. No PR was merged.

## Exact-head CI evidence

For PR #8 head `eb380ed14bb8c40cc2ab54e8a741964f2e5dff5c`, GitHub reports three completed PR-event workflow runs, all successful:

| Workflow | Run ID | Result |
|---|---:|---|
| Host safety gate tests | 48445910493 | success |
| Firmware portable core tests | 48445910289 | success |
| Backend service tests | 48445910267 | success |

Job-step inspection:
- Host: checkout, configure, build and test all succeeded.
- Firmware: 4 MiB partition validation, BLE schema/read-only validation, CMake configure/build, CTest, ESP-IDF 5.4 application build, OTA-slot size check, safe commissioning defaults and artifact upload all succeeded.
- Backend: checkout, Python setup, install, pip-audit, tests, OpenAPI YAML validation, Docker build and container shutdown all succeeded.

The same SHA also has two push-event runs cancelled by concurrency (48445901966 firmware; 48445902031 backend). These are cancellations, not test failures. The successful PR-event runs above are the completed validation for this exact SHA.

Commit status endpoint returns zero legacy status contexts. Check Runs are the authoritative CI evidence here.

Firmware artifact from run 48445910289:
- ID: 16354925670
- Name: `sbp-esp32c6-firmware`
- Size: 422,186 bytes
- GitHub artifact digest: `sha256:12ba9aec31b6e2e3a350e9abe597c0d921eec97878e6f332489ff36b56f311a8`
- Created: 2026-12-10 01:11:37 UTC
- Expires: 2027-03-10 01:08:52 UTC

This is a CI artifact, not a released or hardware-validated production image.

## Main branch CI drift and historical failure

The latest main commit still has zero Check Runs and zero legacy status contexts. The latest main-branch workflow run returned by GitHub is from 2026-11-17 (run 44074491646, success, SHA 8cc7513d...), not the current main SHA. The immediately older failing run 44073280227 failed at `Verify safe commissioning defaults`; it is historical and is not a failure of the current audit-branch HEAD.

The audit-branch firmware workflow contains a daily schedule and pinned action SHAs, but scheduled workflows only execute from the default branch. Therefore daily automation is not yet active on main. Do not infer otherwise from successful PR checks.

## Full-tree review scope

The recursive Git tree for the exact audit HEAD returned `truncated=false` and 207 blob entries. The review included repository workflow/configuration, README and status documentation, backend runtime/event ingestion, PostgreSQL migration inventory, ESP32-C6 BLE implementation, OTA partition configuration, and hardware PCB disclosure.

Confirmed source-level observations:
1. `firmware/esp-idf/main/ble_service.c` exposes telemetry and diagnostics with GATT READ flags. Both read callbacks discard `conn_handle` and do not perform per-connection encryption, authentication or owner-authorization checks. This is a production privacy/security blocker while those characteristics are reachable.
2. Firmware CI's “read-only permissions” check validates the BLE contract/schema, not identity authorization. Its success must not be interpreted as BLE security approval.
3. The ESP32-C6 application remains monitor-only and has no physical actuator output; protection is compile-time gated off pending hardware safety release.
4. `hardware/rev_a/pcb/README.md` explicitly describes a 100 mm × 70 mm mechanical floorplan only, with no electrical footprints, pads, copper nets, tracks, vias or fabrication layers. It is not manufacturable.
5. `backend/service/app/runtime.py` enforces verify-full for remote PostgreSQL and rediss with certificate/hostname verification for remote Redis; `device_events.py` bounds request bodies and groups event, last-seen and audit insertion in a transaction. These controls have passing CI evidence on the current PR head, but do not establish production deployment security.
6. `docs/PROJECT_STATUS.md` is dated 2026-12-02 and lists migrations 001–009; PR #10 separately proposes migration 010. Migration 010 remains unmerged and must not be applied to production without current-rating policy and legacy-data review.

## Risks and release gates

- P0: BLE telemetry/diagnostic reads lack per-connection identity and authorization checks.
- P0: no validated physical engine interlock / high-current disconnect safety chain; MCU monitor-only behavior is not an actuator safety validation.
- P1: C3 Just Works pairing (MITM disabled) does not establish device-owner identity.
- P1: UART CRC/sequence framing detects accidental corruption but is not cryptographic message authentication or anti-replay.
- P1: NVS power-loss behavior has host fault-injection evidence only; target-board brownout/power-cut validation is outstanding.
- P1: PCB is a mechanical template, not a routed electrical design.
- P1: migration 010 is proposal-only; ±2,000 A is a software envelope, not a hardware current rating or DC interrupt capability.
- P2: MQTT runtime broker/client and production device authorization are not implemented; contract tests are not runtime integration.
- P2: main branch has not received the audit-branch CI hardening; current main checks/statuses are empty.

## Next work

1. Convert BLE security requirements into an explicit owner enrollment/authentication/revocation state machine; add negative tests for unauthenticated, unencrypted, unbonded and revoked clients before changing production behavior.
2. Establish the physical trust boundary for C6–C3 UART, then define authenticated framing and replay protection; do not inject production keys in CI.
3. Expand NVS fault-injection to every write/commit/read-back boundary and retain hardware brownout tests as unverified until real logs exist.
4. Complete the physical safety architecture and electrical component selection before enabling actuator output.
5. Reconcile PR #9/#10 stacked bases without force-pushing or losing commits; keep migration 010 unapplied.
6. Review and land CI changes through normal PR review before expecting scheduled runs on main.

## Explicitly not verified

No physical HIL, real vehicle, sensor calibration, high-current switching, thermal/EMC, certification, production OTA, Secure Boot/Flash Encryption provisioning, eFuse operation, or production database migration was performed. No production secrets were created or changed.
