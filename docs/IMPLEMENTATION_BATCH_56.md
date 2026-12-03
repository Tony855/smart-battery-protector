# Implementation Batch 56 — Daily repository audit (2026-12-03)

## Snapshot

- Audited branch: `audit/2026-11-20-safety-hardening`
- Audited HEAD before this record: `29ed001f389cd99da0ef8dd48217f508869bdc49`
- Main HEAD: `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c`
- Open PRs: #8 (ready for review, mergeable), #9 (draft, not mergeable), #10 (draft, not mergeable).
- No PR was merged and main was not modified.

## Latest-head CI

All three workflows on audited HEAD completed successfully on 2026-12-02:

- Backend service tests: run 46794254665 — success; dependency audit, pytest, OpenAPI parse and Docker build all passed.
- Firmware portable core tests: run 46794254709 — success; partition validator, BLE schema validator, CMake build, CTest, ESP-IDF build, OTA-slot size check, safe-default verifier and artifact upload all passed.
- Host safety gate tests: run 46794254735 — success.

Two earlier runs for the same SHA were cancelled by concurrency replacement; these are not test failures. Firmware artifact `sbp-esp32c6-firmware` (artifact 15563506061) exists and is not expired. It is a CI engineering artifact only.

## Full-tree review

Reviewed the recursive repository tree (227 Git objects/entries, not truncated) and re-inspected the safety-critical firmware, NVS store, BLE service, backend telemetry/auth/audit code, migration 009 and workflow definitions.

### Findings retained as blockers

1. **BLE GATT confidentiality and authorization are not implemented.** On the audited C6 firmware, telemetry and diagnostics characteristics are declared READ/NOTIFY without encrypted-read or authenticated-read requirements. The access callbacks accept reads without checking connection security or an application authorization state. This is not suitable for exposing customer/device diagnostics in a deployed product. Do not claim pairing or access control based on advertising visibility or UUID secrecy.
2. **Main has no current CI evidence.** Main HEAD is unchanged at `cc309fa6`; its commit status has no contexts and its check-runs collection is empty. The successful checks are for the audit branch, not main. All branch refs currently report unprotected.
3. **Commit signing is absent.** Main HEAD commit metadata reports `verification.verified=false`, reason `unsigned`. This is a provenance gap; it is not evidence of malicious modification.
4. **Hardware and production safety remain unverified.** The repository still lacks a manufacturable electrical design and physical actuator/safety-chain evidence. No HIL, vehicle, EMC, thermal, load-dump, current-interruption, certification, production OTA, Secure Boot/eFuse or production-key validation was performed.

### Why no BLE code change was made

Adding NimBLE security flags alone would not constitute a safe fix: the product has not yet defined a verified pairing/bonding and identity lifecycle, recovery/reset behavior, authorized-client policy, and key storage/provisioning contract. A partial flag-only change risks locking out legitimate service clients while still leaving identity and bond storage insecure. This requires a coherent security design and test vectors; no production keys were accessed or generated.

## PR state

- PR #8: open, non-draft, mergeable; head `29ed001f`, base main `cc309fa6`. No merge performed.
- PR #9: open draft, non-mergeable; independent BLE module branch remains behind the audit base.
- PR #10: open draft, non-mergeable; current telemetry range and DB probe lifecycle changes remain separate from PR #8.

## Next safe work

- Define BLE trust model and client authorization lifecycle before implementing pairing/bond security.
- Rebase/reconcile PR #9 and #10 only on their own branches after reviewing their full diffs; do not merge.
- Add a main-branch validation baseline and repository branch/ruleset protections only after confirming required-check policy and ownership; no branch-protection mutation was made in this run.
- Continue database-level telemetry constraints and immutable audit-log design after migration ordering and compatibility review.
- Obtain hardware evidence before changing protection-enable defaults or actuator behavior.

## Explicit non-claims

CI success validates host tests and the configured ESP-IDF build pipeline only. It does not validate physical sensor accuracy, NVS behavior under real power interruption, BLE security certification, PCB electrical safety, engine interlock, actuator interruption capability, HIL/vehicle behavior, production signing, eFuse configuration, or OTA rollout.
