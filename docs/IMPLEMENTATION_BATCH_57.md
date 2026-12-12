# Implementation Batch 57 — BLE security requirements (2026-12-04)

## Snapshot

- Branch: `audit/2026-11-20-safety-hardening`
- Starting HEAD: `5ffa3b6571792e99aaab73bf9b6cb8403f27ad5d`
- Requirements commit: `4eb53469994472f87e0713e74cd57c192d84ed47`
- Main remains unchanged at `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c`.
- Open PRs remain #8, #9 and #10. No PR was merged.

## Work completed

Added `docs/BLE_SECURITY_REQUIREMENTS.md` to make the existing BLE exposure explicit and establish a testable release gate covering confidentiality, authenticated enrollment, per-connection authorization, MITM resistance, bond lifecycle, key storage, notification gating, disconnect safety and future command replay protection.

The document intentionally does not choose a product enrollment or recovery architecture. Those choices affect physical access, service workflow, owner recovery and manufacturing key custody and require product/security approval.

## Latest-head CI observed before this documentation-only batch

For starting HEAD `5ffa3b6571792e99aaab73bf9b6cb8403f27ad5d`, the three pull_request workflows completed successfully:

- Backend run 47012904925 — success. Job steps: dependency audit, tests, OpenAPI validation and Docker build all succeeded.
- Firmware run 47012904936 — success. Workflow conclusion success; job-detail retrieval timed out, so individual step conclusions were not independently re-read in this run.
- Host safety run 47012904859 — success. Workflow conclusion success; job-detail retrieval timed out.

The corresponding firmware artifact is available: artifact 15676012011, 422,091 bytes, SHA-256 `5ce09c2b42a19403eec5543672b6eb33556e97d8846f8fecc41c90af7cb147fc`. It is a CI artifact only; it was not flashed or released.

Push-event runs for this SHA included cancelled runs 47012897342 and 47012897268, superseded by PR-event runs. They are not test failures. Combined commit status contexts are empty; workflow run conclusions are the available check evidence.

## Current blockers retained

1. Existing BLE GATT telemetry/diagnostic access is development-only and lacks encrypted/authenticated access enforcement.
2. Product enrollment, MITM-resistant association, owner/service authorization, recovery and bond revocation policy are not decided.
3. Main HEAD has no workflow runs or commit status contexts in the queried GitHub records.
4. Main commit signature metadata is unsigned; no signing key was generated or configured.
5. PR #9 and #10 remain draft/non-mergeable; their base/head histories need deliberate reconciliation.
6. PCB/electrical design, physical actuator chain, HIL, vehicle, EMC, thermal, current-interruption and manufacturing validation remain absent.

## Safety boundary

This batch changes documentation only. It does not enable BLE security flags, change pairing behavior, provision keys, alter NVS encryption, change actuator logic, run migrations, configure branch protection, merge PRs, flash hardware, enable production OTA or touch eFuse.

The new documentation is not a security implementation or a claim of certification. The release gate requires implementation, negative tests and target-device evidence.
