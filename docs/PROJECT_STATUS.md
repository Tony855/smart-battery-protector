# Project Status — 2026-12-01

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
- Portable C controller core with monitor-only defaults, low-voltage qualification, recovery delay, engine interlock, fault lock and configuration validation. Overtemperature/overcurrent faults now latch without emitting an automatic disconnect/restore request until the DC interruption envelope is validated.
- INA228 voltage/shunt conversion and TMP117 temperature conversion to 0.1°C. INA228 signed shunt ADC rail codes are rejected as saturated/invalid; derived non-finite current values are rejected without mutating the caller's output.
- 12V/24V classification helper: 10-second qualification, locked until restart; classification windows remain preliminary.
- ESP32-C6 ESP-IDF monitor-mode application: I2C sensor identity/configuration checks, read-only BLE telemetry and boot diagnostics. Physical actuator output is not implemented; protection remains OFF in engineering defaults.
- 4 MiB ESP32-C6-MINI-1-H4 partition map with two equal 1,856 KiB OTA slots.
- NVS dual-slot journal, generation ordering, CRC validation, commit read-back, legacy read-only fallback and host fault-injection regression tests for write/read/verification failures.
- Rev A BOM, connector pinout, functional schematic description, SVG concept and KiCad mechanical floorplan template.
- Device event insert, device last-seen update and associated audit row commit in one PostgreSQL transaction; audit failure rolls back the event transaction.
- BLE protocol validator checks the voltage-class enum against the C header and both client-facing BLE documents.
- Standalone audit writer preserves validation-before-database-access while supporting cursor-scoped transactional audit inserts.
- Owner/admin member-list GET uses a read-compatible shared row lock (`FOR SHARE OF b, u, d`) to prevent concurrent revocation races; member mutations retain exclusive row locks.

## Branch / validation state (checked 2026-11-30)
- Main: `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c`; audit branch: `audit/2026-11-20-safety-hardening`.
- Before Batch 48, audit HEAD `41eb17773027371f35e41fdf15b19763bde09c5c` had three completed successful PR workflow runs: Host Safety 46333835665, Backend 46333835662 and Firmware 46333835668.
- Backend run 46333835662: 83 tests passed, pip-audit passed, OpenAPI validation passed and Docker build passed; one non-failing warning remains.
- Firmware run 46333835668: partition/BLE validation, CMake, portable C build, CTest, ESP-IDF 5.4 build, OTA slot-size check, safe commissioning defaults and artifact upload all succeeded.
- Firmware artifact 15339176834: 419,699-byte ZIP; GitHub digest `sha256:1c9ee6ec3c195fd248606ba07d8aef12bdb519329c2331511e02ea75dbbe8255`; application binary 667,120 bytes against 1,900,544-byte slot (35.1%). Artifact is not flashed or released.
- Combined commit status contexts are empty; the named workflow runs above are the actual CI evidence.
- PR #8 remains open and unmerged. Main was not modified. No merge action was taken.
- Batch 48 updated firmware workflow concurrency to key on `github.head_ref || github.ref_name`, so push and pull_request events for the same source branch share a concurrency group. This should avoid duplicate same-branch firmware builds while retaining CI coverage.
- Batch 48 workflow change commit: `4b2f563ba3b7ceec2258c2cd4bba78f7fd35745d`; batch documentation commit: `a33bda72e42b3350a58f24e454f3c2c1815cb4e4`.
- A new CI run for the Batch 48 workflow change is required. The successful runs above validate the parent commit, not the changed workflow.
- Rulesets API previously returned an empty array. Branch-protection endpoint returned 403 Resource not accessible by integration; protection/required-check enforcement remains unconfirmed.
- Main's current SHA has no Check Runs or commit status contexts.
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
- Batch 46 (2026-11-29) reviewed the current full tree and key backend, firmware, hardware, protocol, deployment and CI paths; status documentation was corrected.
- Batch 47 upgrades firmware artifact upload to actions/upload-artifact@v7 (Node 24) and records the latest CI evidence.
- Batch 48 (2026-11-30) fixes duplicate Firmware Push/PR runs by sharing a concurrency group keyed on source branch; the changed workflow still requires its own CI validation.

## Current full-repository findings / remaining work
- Native KiCad electrical schematic, real footprints, routed copper, ERC/DRC, Gerbers and drill files are not released.
- Automotive input power supply, reverse-polarity and load-dump protection, exact regulator, shunt/rating, voltage-sense front end, isolation circuits and external actuator driver remain open.
- Secure Boot, Flash Encryption, NVS Encryption, signed OTA runtime, rollback, anti-rollback and eFuse provisioning remain disabled/not implemented. Partition table reservation and CI checks do not establish production OTA readiness.
- MQTT has a contract draft and contract tests only; no broker, ACL, TLS client, offline queue or cloud command implementation is present.
- Mobile, WeChat Mini Program and admin console directories contain scope/README documents only; application code is not implemented.
- BLE telemetry and boot diagnostics are currently unauthenticated and unencrypted; no GATT writes/commands exist. Commercial deployment requires an approved privacy/security design.
- Device Ed25519 key generation, secure-element injection and public-key enrollment remain unimplemented.
- Physical NVS power-loss/endurance, HIL, vehicle, environmental, EMC, thermal, certification and production tests have not been executed.
- GitHub Actions checkout/setup-python/upload-artifact are pinned to verified immutable commit SHAs on the audit and BLE feature branches; Dependabot tracks action updates. Docker base/service images still use mutable tags because no registry digests were frozen.
- Migration 008's temperature check is NOT VALID to avoid scanning legacy rows during migration; existing values require review before validation.
- Device lifecycle access policy for suspended/retired devices remains unresolved; no permission semantics were changed in Batch 48.

## Critical safety boundaries
- Current firmware is monitor-only; no physical actuator output is implemented.
- Main-power switching must never be requested while engine state is RUNNING or UNKNOWN.
- Engine and actuator validity inputs require isolated conditioning and external fail-low hardware.
- No starter-current or high-current power path is routed through the Rev A controller PCB.
- No current threshold is approved until the shunt and analog measurement chain are selected and calibrated.
- No prototype is approved for installation on a road vehicle.

## Release rule
Do not claim automotive suitability, current rating, safety certification, production readiness, OTA readiness or vehicle compatibility without objective design and verification evidence.


## Batch 50 — safety fault output and backend read locking (2026-12-01)
- Audit branch HEAD: `3a240fe71d33db6d728467039f3827e86c0b38fa`; PR #8 remains open, non-draft, unmerged and currently mergeable against main.
- Controller change: overtemperature and overcurrent now latch `FAULT_LOCKED` but never emit an automatic disconnect or restore request. This aligns the portable controller with the host safety gate and avoids commanding an unqualified DC power path to interrupt fault current.
- Backend change: member-list GET no longer takes `FOR UPDATE` locks; mutation authorization retains row locking.
- Backend run 46566935183: 85 tests passed, strict pip-audit passed, OpenAPI validation and Docker build passed; one non-failing Starlette/httpx deprecation warning remains.
- Firmware run 46566935095: all 6 portable C tests passed, ESP-IDF 5.4 build passed, partition and safe-default checks passed. Artifact 15448851612 is 422,030 bytes, SHA-256 `d0c4627183420c07df2d17014be9a3cae7f5b3c56a910a4779f8ea7971c8aa14`; C6 application image 670,544 bytes against a 1,900,544-byte OTA slot (35.3%).
- Host safety run 46566935042: 1/1 test passed.
- Artifact was inspected; flasher metadata marks all images unencrypted. It was not flashed or released.
- No physical actuator, HIL, vehicle, power-stage, certification, production OTA or eFuse verification is claimed.


## Batch 52 — workflow supply-chain hardening and actuator safety requirements (2026-12-01)
- Audit branch HEAD at this update: `71e2ee724816315c6c40d4678e068f86fd4d60f7`; PR #8 remains open, unmerged and mergeable against main.
- Actions are pinned to commits verified from successful workflow logs: checkout `fbc6f3992d24b796d5a048ff273f7fcc4a7b6c09`, setup-python `ece7cb06caefa5fff74198d8649806c4678c61a1`, upload-artifact `cf430e030ddbb5b0abf93d22962f4752f3646cd9`. Backend and host-safety workflows now share per-source-branch concurrency groups, avoiding duplicate push/PR runs.
- Audit branch workflow validation: host safety run 46568219805 passed; backend run 46568219834 passed (85 tests, pip-audit, OpenAPI and Docker build); firmware run 46568219816 passed (6 portable C tests, ESP-IDF 5.4 build, partition and safe-default checks). Artifact 15448094372: 422,028-byte ZIP, SHA-256 `5a22c5fef68628d1abd1b9a1dac6d7e36ff875f5f859a197a63d52bc8438070d`; application 670,544 / 1,900,544 bytes (35.3%).
- The BLE feature branch PR #9 has pinned its firmware actions; its workflow run 46568244064 was still building ESP32-C3 at the time of this update.
- PR #9 and PR #10 still reference base SHA `049e5a02075be271dc339f3433f17097d6a98222`, while the audit branch is newer. GitHub reports both drafts unmergeable; no rebase or force-push was performed.
- HIL-034/HIL-035 now explicitly require actuator feedback-mismatch timeout and a SKU-specific DC interruption envelope before any physical switching implementation.
- BLE `pe` documentation now distinguishes decision-logic enablement from physical power-path actuation.
- No physical hardware, HIL, vehicle, production OTA, secure-boot/eFuse or certification validation is claimed.
