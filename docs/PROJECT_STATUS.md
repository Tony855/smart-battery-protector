# Project Status — 2026-11-29

## Requirements baseline
- 12V/24V automatic recognition target; operating windows remain preliminary pending vehicle-envelope evidence.
- Separate main-power and auxiliary-power product variants.
- BLE base; BLE + Wi-Fi/4G connected variants remain a product target, not an end-to-end implementation.
- PostgreSQL 15+ is the supported application database.
- Telemetry units: voltage V, current A, temperature integer 0.1°C.

## Implemented in repository
- PostgreSQL schema/migrations 001–009, explicit migration runner, backend service, OIDC user authentication, owner/member-scoped device APIs, Ed25519-signed device event/telemetry ingestion, Redis rate limiting and replay protection.
- Remote OIDC JWKS, PostgreSQL and Redis transports enforce HTTPS / verify-full / rediss with certificate verification; loopback development endpoints remain supported.
- GitHub Dependabot configuration and strict pip-audit CI gate.
- Partial unique indexes protect active device/user bindings and the single active owner invariant. Migration 009 does not delete duplicate legacy rows; it stops if duplicates require reconciliation.
- One-time device claim-code provisioning stores only a SHA-256 digest and uses the TLS-enforcing database factory. Device Ed25519 key generation, secure-element injection and public-key enrollment workflow remain unimplemented.
- Portable C controller core with monitor-only defaults, low-voltage qualification, recovery delay, engine interlock, fault lock and configuration validation.
- INA228 voltage/shunt conversion and TMP117 temperature conversion to 0.1°C. INA228 signed shunt ADC rail codes are rejected as saturated/invalid; derived non-finite current values are rejected without mutating the caller's output.
- 12V/24V classification helper: 10-second qualification, locked until restart; classification windows remain preliminary.
- ESP32-C6 ESP-IDF monitor-mode application: I2C sensor identity/configuration checks, read-only BLE telemetry and boot diagnostics. Physical actuator output is not implemented; protection remains OFF in engineering defaults.
- 4 MiB ESP32-C6-MINI-1-H4 partition map with two equal 1,856 KiB OTA slots.
- NVS dual-slot journal, generation ordering, CRC validation, commit read-back, legacy read-only fallback and host fault-injection regression tests for write/read/verification failures.
- Rev A BOM, connector pinout, functional schematic description, SVG concept and KiCad mechanical floorplan template.
- Device event insert, device last-seen update and associated audit row commit in one PostgreSQL transaction; audit failure rolls back the event transaction.
- BLE protocol validator checks the voltage-class enum against the C header and both client-facing BLE documents.
- Standalone audit writer preserves validation-before-database-access while supporting cursor-scoped transactional audit inserts.

## Branch / validation state (checked 2026-11-29)
- Main: `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c`; audit branch: `audit/2026-11-20-safety-hardening`.
- PR #8 remains open/unmerged. Its current head SHA is checked live rather than hard-coded here; the code-validation head preceding Batch 46 documentation commits was `f5faa3243a1044bdb8902edc1aebf3b5ec05e42d`.
- PR #8 was reported mergeable; the latest live query showed 128 commits and 92 changed files. No review submissions or review threads were returned.
- Main's current SHA has no Check Runs or commit status contexts.
- Rulesets API returned an empty array. Branch-protection endpoint returned 403 Resource not accessible by integration; branch protection and required-check enforcement therefore cannot be confirmed (not asserted absent).
- Three latest-head PR workflow runs on 2026-11-28 passed: Host Safety 46091087553, Backend 46091087571, Firmware 46091087649. Combined commit status has no contexts; the workflow runs are the actual evidence.
- Latest firmware artifact (run 46091087649, artifact 15241456033) is 419,701 bytes. Downloaded ZIP SHA-256 matched GitHub digest `c0432dfb062e143d2b8b1a86fd4248594bb36b440dad134f09d9e3d909184316`. Application binary is 667,120 bytes; OTA slot is 1,900,544 bytes (35.1% occupied). Artifact was inspected but not flashed or released.
- Main daily schedules are not confirmed active. GitHub scheduled workflows execute from the default branch; PR schedules do not activate them on main.

## Audit batches
- Batch 27 added NVS size-query, data-read and post-commit readback failure injection. Host mocks are not physical flash power-cut evidence.
- Batch 28 added daily firmware, backend and host-safety schedules at 01:15, 01:20 and 01:25 UTC; they only become active when the workflow files are on the default branch.
- Batch 29 adds MQTT contract drift tests; contract testing only, MQTT runtime is absent.
- Batch 30 corrects BootDiagnostics reason bitmask and aligns BLE JSON keys, UUIDs, permissions and diagnostics documentation.
- Batch 31 adds transactional audit rows to device-claim and member add/revoke operations.
- Batch 32 expands host safety gate negative-case tests for invalid action enum, over-current and invalid actuator feedback.
- Batch 33 expands sensor conversion boundary/invalid-input tests.
- Batch 34 expands NVS mock regression coverage for identical-generation duplicates, truncated slots, corrupt legacy data and recovery behavior; physical flash tests remain unperformed.
- Batch 35 adds NVS mock post-commit CRC corruption injection and recovery tests; host-model evidence only.
- Batch 36 adds controller qualification timer rollover regression coverage across uint32 millisecond wrap.
- Batch 37 adds voltage-classifier stability timer wraparound coverage; classification windows remain preliminary.
- Batch 38 bounds controller and classifier qualification intervals to 1,000–600,000 ms and adds invalid-duration fail-closed tests.
- Batch 39 rejects non-finite INA228 current conversion results without modifying caller output and makes device event, last-seen and audit writes atomic with route-level rollback tests.
- Batch 40 corrects BLE voltage-class numeric values to 0/12/24, adds C-header-to-documentation validation, and updates the PostgreSQL migration guide through migration 009.
- Batch 41 restores standalone audit classification validation before database connection creation after CI exposed a regression.
- Batch 42 enforces active user status in device-list, device-data and member-management authorization queries.
- Batch 43 adds PostgreSQL integration coverage against active, locked and deleted users with active bindings.
- Batch 44 reuses the shared active-user/device-binding gate for telemetry history and adds route-level regression coverage.
- Batch 45 records full-repository audit, preceding-head CI validation and artifact evidence; lifecycle access policy for suspended/retired devices was left unresolved.
- Batch 46 (2026-11-29) reviewed the current full tree and key backend, firmware, hardware, protocol, deployment and CI paths; latest-head PR checks were verified and the firmware artifact downloaded/hash-checked. No new code defect was confirmed safe to fix without a product policy or hardware decision. Status documentation was corrected.

## Current full-repository findings / remaining work
- Native KiCad electrical schematic, real footprints, routed copper, ERC/DRC, Gerbers and drill files are not released.
- Automotive input power supply, reverse-polarity and load-dump protection, exact regulator, shunt/rating, voltage-sense front end, isolation circuits and external actuator driver remain open.
- Secure Boot, Flash Encryption, NVS Encryption, signed OTA runtime, rollback, anti-rollback and eFuse provisioning remain disabled/not implemented. Partition table reservation and CI checks do not establish production OTA readiness.
- MQTT has a contract draft and contract tests only; no broker, ACL, TLS client, offline queue or cloud command implementation is present.
- Mobile, WeChat Mini Program and admin console directories contain scope/README documents only; application code is not implemented.
- BLE telemetry and boot diagnostics are currently unauthenticated and unencrypted; no GATT writes/commands exist. Commercial deployment requires an approved privacy/security design.
- Device Ed25519 key generation, secure-element injection and public-key enrollment remain unimplemented.
- Physical NVS power-loss/endurance, HIL, vehicle, environmental, EMC, thermal, certification and production tests have not been executed.
- CI actions are version-tag referenced rather than pinned to immutable commit SHAs; this is a supply-chain-hardening opportunity, not a confirmed vulnerability.
- Migration 008's temperature check is NOT VALID to avoid scanning legacy rows during migration; existing values require review before validation.

## Critical safety boundaries
- Current firmware is monitor-only; no physical actuator output is implemented.
- Main-power switching must never be requested while engine state is RUNNING or UNKNOWN.
- Engine and actuator validity inputs require isolated conditioning and external fail-low hardware.
- No starter-current or high-current power path is routed through the Rev A controller PCB.
- No current threshold is approved until the shunt and analog measurement chain are selected and calibrated.
- No prototype is approved for installation on a road vehicle.

## Release rule
Do not claim automotive suitability, current rating, safety certification, production readiness, OTA readiness or vehicle compatibility without objective design and verification evidence.
