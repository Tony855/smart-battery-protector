# Implementation Batch 48 — Firmware CI concurrency and latest-head validation

Date: 2026-11-30

## Scope

This batch follows the Batch 47 firmware workflow upgrade to actions/upload-artifact@v7. It first rechecked the latest audit-branch commit and its GitHub Actions evidence, then removed duplicate firmware builds caused by separate push and pull-request concurrency keys.

## Latest pre-change commit and verification

Pre-change audit-branch HEAD: `41eb17773027371f35e41fdf15b19763bde09c5c`.

The following workflow runs completed successfully for that exact HEAD:

- Host Safety: run 46333835665 — Configure, Build and CTest succeeded.
- Backend: run 46333835662 — PostgreSQL container, dependency installation, pip-audit, Pytest, OpenAPI validation and Docker build succeeded; 83 tests passed with one warning.
- Firmware: run 46333835668 — partition validation, BLE schema validation, CMake, portable C build, CTest, ESP-IDF 5.4 build, OTA slot-size check, safe commissioning defaults and artifact upload succeeded.

The Firmware run produced artifact `sbp-esp32c6-firmware`, artifact ID `15339176834`, ZIP size 419,699 bytes, GitHub digest `sha256:1c9ee6ec3c195fd248606ba07d8aef12bdb519329c2331511e02ea75dbbe8255`. The application binary is 667,120 bytes against a 1,900,544-byte slot (35.1% occupancy). This is a CI build artifact only; it was not flashed or released.

## Change

The firmware workflow previously used:

```yaml
group: firmware-${{ github.ref }}
```

For a push event, `github.ref` is the branch ref; for a pull_request event, it is the pull-request merge ref. Those values differ for the same source branch, so both events could execute duplicate ESP-IDF builds.

The workflow now uses:

```yaml
group: firmware-${{ github.head_ref || github.ref_name }}
cancel-in-progress: true
```

This keys pull-request runs by their source branch and push/schedule runs by the branch name. The existing path filters, build steps, permissions, safe-default checks and artifact upload remain unchanged. The change does not disable validation; it coalesces overlapping validation for the same source branch.

## Validation

- The pre-change HEAD's Host Safety, Backend and Firmware workflows all passed as listed above.
- The workflow YAML was updated on the audit branch using the GitHub contents API with the previous blob SHA as an optimistic concurrency guard.
- A new workflow run for the resulting commit is required to validate the modified concurrency behavior and ensure YAML/workflow execution remains correct. Do not treat the pre-change runs as validation of the new workflow commit.
- No local runner was available in this session; GitHub Actions is the authoritative follow-up validation.

## Remaining risks and boundaries

- Other workflows may have similar event-ref concurrency keys; they require separate review before changing.
- GitHub Actions are still referenced by version tags rather than immutable commit SHAs. Pinning actions requires a deliberate repository-wide supply-chain update and compatibility review.
- Device lifecycle access policy for suspended/retired devices remains unresolved; no permission semantics were changed.
- BLE remains unauthenticated and unencrypted development telemetry.
- MQTT runtime, production OTA signing/rollback, secure boot, flash/NVS encryption and production key enrollment remain unimplemented.
- Native electrical schematic, routed PCB, ERC/DRC and manufacturing outputs remain incomplete.
- No hardware, HIL, vehicle, EMC, thermal, certification, production OTA or eFuse validation is claimed.

## Safety

No merge, production credential use, key provisioning, eFuse operation, production encryption enablement, firmware release, destructive database migration or production-device operation was performed.
