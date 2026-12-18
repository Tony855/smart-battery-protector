# Batch 46 — Full-repository audit and latest-head validation

Date: 2026-11-29

## Scope

Reviewed the current repository tree (216 entries) and rechecked the critical paths across firmware core and ESP-IDF/ESP32-C6, sensor conversion and validity, controller interlocks, NVS journal, BLE read-only service, PostgreSQL migrations and authorization, API request authentication/rate limiting/replay protection, deployment configuration, CI, protocol contracts, hardware documentation and PCB files.

The review included the current full tree and selected source/test/configuration files, not just the latest documentation changes. No new code defect was confirmed that could be safely changed without a product-policy decision or physical design evidence. This batch therefore records validation evidence and corrects project-status documentation rather than introducing an unsubstantiated code change.

## Latest branch and PR

- Main: `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c`
- Audit branch: `audit/2026-11-20-safety-hardening`
- Audit HEAD: `f5faa3243a1044bdb8902edc1aebf3b5ec05e42d`
- PR #8: open, unmerged, mergeable
- PR changed files: 91; commits: 126
- Review submissions and review threads: none
- No merge performed.

## CI on the latest head

Three PR workflow runs for the latest HEAD completed successfully on 2026-11-28:

- Host safety gate: run 46091087553 — success
- Backend service tests: run 46091087571 — success
- Firmware portable core tests: run 46091087649 — success

The latest Backend run completed dependency audit, tests, OpenAPI YAML validation and Docker build. The workflow log confirms PostgreSQL integration testing was configured. Earlier backend evidence on the preceding head reported 83 passed; this Batch 46 review does not assert an exact test count for the current head because the current log tail was not used to extract a definitive count.

Firmware run completed partition/BLE schema validation, portable build and tests, ESP-IDF 5.4 build, app-slot sizing, safe-default checks and artifact upload. Host Safety Gate passed its 1/1 test.

Commit status contexts remain empty (combined status API returned no contexts). The workflow runs above are the actual CI evidence. Main's latest commit has no check runs or status contexts. The branch-protection API returned 403; rulesets API returned an empty array. Branch protection and required-check enforcement cannot be confirmed.

## Artifact verification

Artifact: `sbp-esp32c6-firmware`

- Run: 46091087649
- Artifact ID: 15241456033
- ZIP size: 419,701 bytes
- GitHub artifact digest: `sha256:c0432dfb062e143d2b8b1a86fd4248594bb36b440dad134f09d9e3d909184316`
- Downloaded ZIP SHA-256 matched the GitHub digest exactly.
- Application binary: 667,120 bytes
- OTA slot: 1,900,544 bytes
- App-slot occupancy: 35.1%; approximately 65% free

The ZIP contents were inspected. It includes bootloader, partition table, OTA data, flasher arguments, project metadata and the ESP32-C6 application image. Flash arguments show an engineering image with encryption disabled. The artifact was not flashed or released.

## Full-repository findings

- Firmware controller and sensor conversion code has host regression coverage, but no physical switching hardware is implemented; the current ESP32-C6 app remains monitor-only.
- NVS two-slot record logic includes generation/CRC/readback checks and host failure injection. Host mocks do not establish real flash power-cut/endurance behavior.
- BLE is read-only telemetry/diagnostics and is not encrypted or authenticated. No remote command/configuration characteristic is implemented.
- Device API auth and telemetry/event ingestion use Ed25519 authentication, replay protection, body limits, rate limiting and shared account-status authorization helpers. Lifecycle policy for suspended/retired devices remains unresolved and is not changed in this batch.
- PostgreSQL migrations 001–009 and integration coverage are present. Migration 008 uses NOT VALID for the temperature constraint; historical rows require review before constraint validation.
- MQTT remains contract-only. Mobile, WeChat Mini Program and admin directories remain scope/documentation only.
- The KiCad file is a mechanical floorplan template with no electrical footprints, nets or copper. No fabrication release exists.
- Actions are referenced by version tags, not immutable SHA pins. This is recorded as a supply-chain-hardening opportunity, not as a confirmed vulnerability.
- Main branch daily schedules are not yet proven active. Schedules execute from the default branch only.

## Blockers / decisions not taken

- Device lifecycle access policy for suspended/retired devices requires product decision; no permission behavior was changed.
- BLE security, credential injection, MQTT runtime, OTA signing/recovery, Secure Boot, Flash Encryption, NVS Encryption and eFuse procedures are not production-enabled.
- PCB power-front-end, high-current switch, independent interlock and automotive transient/thermal/EMC design require qualified engineering and hardware evidence.
- No HIL, vehicle, EMC, thermal, certification, production OTA or eFuse verification was performed.

## Next priorities

1. Formalize device lifecycle authorization and add PostgreSQL route-level tests once policy is approved.
2. Continue backend auth, transaction, migration and concurrency audit.
3. Extend NVS recovery tests and arrange physical flash/power-cut testing when hardware is available.
4. Complete BLE security design and provisioning workflow.
5. Freeze electrical schematic, component selection, regulator, protection front end, isolation, shunt and external switching safety chain.
6. Implement MQTT runtime and secure OTA only after architecture and key custody approval.
7. Improve CI supply-chain pinning and dependency compatibility warnings without making unsupported claims about security.
