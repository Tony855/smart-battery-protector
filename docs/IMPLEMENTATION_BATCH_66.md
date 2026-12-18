# Implementation Batch 66 — Daily repository audit

Date: 2026-12-13 (Asia/Phnom_Penh)

Repository: Tony855/smart-battery-protector  
Default branch: main  
Audit branch: audit/2026-11-20-safety-hardening

## Authoritative GitHub state checked

- Repository metadata confirms default branch `main`, public repository, and connected-account permissions include push/admin.
- `main` HEAD: `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c` (commit dated 2026-11-17T11:31:36Z).
- Branch search returned exactly four branches: `main`, `audit/2026-11-20-safety-hardening`, `feature/independent-ble-module`, `fix/backend-health-probe-connection-lifecycle`.
- Open PRs: #8 (open, not draft), #9 (open, draft), #10 (open, draft). No PR was merged.
- PR #8 head workflow records identify tested head `bed0cb84dc02e8439218c2183866d8c8bdd28aa3`. The PR remains open; mergeability metadata alone is not an approval or safety sign-off.

## Exact-head CI evidence

For PR #8 head `bed0cb84dc02e8439218c2183866d8c8bdd28aa3`, GitHub returned these completed pull_request workflow runs:

| Workflow | Run ID | Conclusion |
|---|---:|---|
| Host safety gate tests | 48910321888 | success |
| Backend service tests | 48910321972 | success |
| Firmware portable core tests | 48910322021 | success |

Jobs and individual steps were read:
- Host: Configure, Build, Test all succeeded.
- Backend: PostgreSQL service initialization, pinned checkout/setup-python action revisions, dependency installation, dependency audit, pytest, OpenAPI YAML validation, Docker build all succeeded.
- Firmware: 4 MiB partition validation, BLE schema/read-only contract validation, CMake configure/build/CTest, ESP-IDF application build, OTA-slot size check, safe commissioning defaults check, artifact upload all succeeded.

The corresponding push-event runs 48910315315 (Firmware) and 48910315521 (Backend) were cancelled by concurrency. These are not test failures; PR-event runs for the same SHA completed successfully.

Combined legacy commit statuses for this SHA returned an empty array. Workflow runs above are the available CI evidence; do not infer a green legacy status context.

Firmware artifact:
- Name: sbp-esp32c6-firmware
- Artifact ID: 16588895574
- Size: 422,189 bytes
- SHA-256 digest reported by GitHub: 86560de0c06748afa495046d990c0dc818c51d39e68faf3940b5f029f4d8e6d6
- Head SHA: bed0cb84dc02e8439218c2183866d8c8bdd28aa3
- Created: 2026-12-12T01:07:12Z; expires: 2027-03-12T01:04:26Z
- Artifact was not downloaded/flashed/released in this run.

No failed jobs were present in the three successful latest-head PR runs, so no failure log required remediation. Historical/cancelled runs are not classified as current-head failures.

## Source-level findings reconfirmed

### P0 — BLE access is development-only, not owner-authenticated

Read `firmware/esp-idf/main/ble_service.c` from the audit branch. Both `telemetry_access()` and `diagnostics_access()` explicitly discard `conn_handle` and serve read requests after checking only operation and attribute handle. GATT characteristics expose READ; the code shown does not enforce encrypted-link state, authenticated pairing, or an owner/authorization decision at the read callback.

This is consistent with the PR's explicit development-only, unauthenticated/unencrypted telemetry limitation. It is not a newly introduced regression, but remains a release blocker if telemetry/diagnostics are considered private or device ownership is required. The passing CI step validates schema/read-only contract, not authentication.

Do not bolt on an ad-hoc connection flag. A production fix requires a reviewed enrollment/ownership lifecycle, authenticated pairing (MITM-capable flow), revocation/recovery/transfer, persisted identity lifecycle, and negative tests for unauthenticated, unencrypted, revoked and non-owner peers.

### P1 — main CI is materially weaker than the audit branch

Read all three main workflow files:
- `.github/workflows/host-safety-test.yml`
- `.github/workflows/firmware-core-test.yml`
- `.github/workflows/backend-service-test.yml`

Observed on main:
- Actions are referenced by mutable major tags (`actions/checkout@v4`, `actions/setup-python@v5`) rather than immutable commit SHAs.
- Explicit least-privilege `permissions:` are absent.
- No scheduled trigger is configured.
- Path filters mean unrelated changes do not run these workflows.
- Main HEAD has no workflow runs returned by the commit/event query and no current validation evidence.

These are concrete workflow-hardening gaps. They are not changed here because main is deliberately not modified and the existing PR has broader integration implications. A separate focused PR should pin every action to reviewed full SHAs, set minimum token permissions, add a scheduled full audit/build, and ensure required security-critical workflows cannot be skipped solely by path filtering.

### P1 — PCB is explicitly non-manufacturable

Read `hardware/rev_a/pcb/README.md`. It states the current 100 mm × 70 mm board is a mechanical floorplan only and contains no electrical footprints, pads, copper nets, tracks, vias or fabrication layers. It is not a manufacturing release.

### P1 — backend migration and current envelope

PR #10 is still open and draft. Migration 010 has not been applied to production. The ±2,000 A software telemetry envelope must not be represented as shunt rating, contactor continuous rating, DC interrupt rating, fuse coordination, or a vehicle-approved current limit. No production database was accessed.

## Scope and evidence limits

This run verified repository metadata, all listed branches, all three open PR records, main commit, recent Actions associated with the audit head, detailed job steps, the latest firmware artifact metadata, main workflow source, BLE source, and PCB manufacturing note.

It did not successfully retrieve a recursive Git tree (GitHub returned 404 for the attempted tree endpoint), so this run must not be described as a fresh line-by-line review of every file. The full-repository audit remains an ongoing task; broad categories still require systematic file-by-file evidence, especially sensor conversion/calibration, engine interlock, NVS power-loss boundaries, UART replay/authentication, PostgreSQL migration history, MQTT runtime, OTA signature/rollback, key lifecycle, BOM and electrical design.

## Safety boundary

No merge, main-branch write, production migration, production credential access, key provisioning, production OTA, firmware release, eFuse operation, device modification, hardware flashing, HIL, vehicle test, EMC/thermal test, or certification operation was performed. Hardware, calibration, HIL, vehicle, EMC, thermal, production OTA and irreversible security configuration remain unverified.

## Next work

1. Create an isolated, reviewable BLE enrollment/authentication design and host-testable authorization state machine; do not enable production access until ownership and recovery semantics are approved.
2. Add negative tests proving unauthorized peers cannot read telemetry/diagnostics once the selected policy is implemented.
3. Add UART message authentication and anti-replay design/tests beyond CRC/sequence integrity.
4. Expand NVS power-failure injection across every write/commit/slot-selection boundary.
5. Review engine RUN/UNKNOWN behavior against an independent hardware inhibit and fail-safe actuator output design.
6. Validate migration 010 against historical data and documented software-vs-hardware current limits before any production use.
7. Complete KiCad schematic, footprints, nets, routed board, ERC/DRC, BOM and manufacturing outputs only after component/electrical ratings are frozen.
8. Add MQTT runtime integration tests with TLS identity and authorization.
9. Prepare a separate main CI hardening PR; do not bypass branch protections or merge automatically.
