# Project Status — 2026-12-02

## Requirements baseline
- 12V/24V automatic recognition target; operating windows remain preliminary pending vehicle-envelope evidence.
- Separate main-power and auxiliary-power product variants.
- BLE base; BLE + Wi-Fi/4G connected variants remain a product target, not an end-to-end implementation.
- PostgreSQL 15+ is the supported application database.
- Telemetry units: voltage V, current A, temperature integer 0.1°C.

## Implemented in repository
- PostgreSQL schema/migrations 001–009, explicit migration runner, backend service, OIDC user authentication, owner/member-scoped device APIs, Ed25519-signed device event/telemetry ingestion, Redis rate limiting and replay protection.
- Remote OIDC JWKS, PostgreSQL and Redis transports enforce HTTPS / verify-full / rediss with certificate verification; loopback development endpoints remain supported. PostgreSQL TLS policy also checks libpq PGHOST, PGHOSTADDR and PGSERVICE fallbacks when the DSN omits a host.
- GitHub Dependabot configuration and strict pip-audit CI gate.
- Partial unique indexes protect active device/user bindings and the single active owner invariant. Migration 009 does not delete duplicate legacy rows; it stops if duplicates require reconciliation.
- One-time device claim-code provisioning stores only a SHA-256 digest and uses the TLS-enforcing database factory. Device Ed25519 key generation, secure-element injection and public-key enrollment workflow remain unimplemented.
- Portable C controller core with monitor-only defaults, low-voltage qualification, recovery delay, engine interlock, fault lock and configuration validation. Overtemperature/overcurrent faults now latch without emitting an automatic disconnect/restore request until the DC interruption envelope is validated.
- INA228 voltage/shunt conversion and TMP117 temperature conversion to 0.1°C. INA228 signed shunt ADC rail codes are rejected as saturated/invalid; derived non-finite current values are rejected without mutating the caller's output. Zero-volt battery-sense samples are now invalid, and the ESP32-C6 app verifies CONFIG.ADCRANGE=0 plus ADC_CONFIG=0xFB68 before trusting current scaling.
- 12V/24V classification helper: 10-second qualification, locked until restart; classification windows remain preliminary.
- ESP32-C6 application is compile-time guarded as monitor-only: setting CONFIG_SBP_PROTECTION_ENABLE=y fails the build until the actuator hardware and safety release gates are complete.
- Device configuration schema now requires engineSignalRequired=true; a backend contract test protects this invariant.
- ESP32-C6 ESP-IDF monitor-mode application: I2C sensor identity/configuration checks, read-only BLE telemetry and boot diagnostics. Physical actuator output is not implemented; protection remains OFF in engineering defaults.
- 4 MiB ESP32-C6-MINI-1-H4 partition map with two equal 1,856 KiB OTA slots.
- NVS dual-slot journal, generation ordering, CRC validation, commit read-back, legacy read-only fallback and host fault-injection regression tests for write/read/verification failures.
- Rev A BOM, connector pinout, functional schematic description, SVG concept and KiCad mechanical floorplan template.
- Device event insert, device last-seen update and associated audit row commit in one PostgreSQL transaction; audit failure rolls back the event transaction.
- BLE protocol validator checks the voltage-class enum against the C header and both client-facing BLE documents.
- Standalone audit writer preserves validation-before-database-access while supporting cursor-scoped transactional audit inserts.
- Owner/admin member-list GET and device status/event/telemetry reads use read-compatible shared row locks (`FOR SHARE OF b, u, d`) to prevent concurrent revocation races; member mutations retain exclusive row locks.
- Device credential lookup now rejects any row with `revoked_at` set even if `credential_status` is stale; telemetry API rejects zero/negative voltage; event/telemetry timestamps reject values more than 5 minutes ahead of server time.
- Controller configuration now requires a positive maximum-temperature threshold when protection is enabled; Kconfig uses 0 as the disabled default to match persistent-record validation.

## Branch / validation state (checked 2026-12-02)
- Main: `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c`; audit branch code head after Batch 55: `8a20d7c239208403cc4dc029853117fa73a9db79`.
- Before Batch 48, audit HEAD `41eb17773027371f35e41fdf15b19763bde09c5c` had three completed successful PR workflow runs: Host Safety 46333835665, Backend 46333835662 and Firmware 46333835668.
- Backend run 46333835662: 83 tests passed, pip-audit passed, OpenAPI validation passed and Docker build passed; one non-failing warning remains.
- Firmware run 46333835668: partition/BLE validation, CMake, portable C build, CTest, ESP-IDF 5.4 build, OTA slot-size check, safe commissioning defaults and artifact upload all succeeded.
- Firmware artifact 15339176834: 419,699-byte ZIP; GitHub digest `sha256:1c9ee6ec3c195fd248606ba07d8aef12bdb519329c2331511e02ea75dbbe8255`; application binary 667,120 bytes against 1,900,544-byte slot (35.1%). Artifact is not flashed or released.
- Combined commit status contexts are empty; the named workflow runs above are the actual CI evidence.
- PR #8 remains open and unmerged. Main was not modified. No merge action was taken.
- Batch 48 updated firmware workflow concurrency to key on `github.head_ref || github.ref_name`, so push and pull_request events for the same source branch share a concurrency group. This should avoid duplicate same-branch firmware builds while retaining CI coverage.
- Batch 48 workflow change commit: `4b2f563ba3b7ceec2258c2cd4bba78f7fd35745d`; batch documentation commit: `a33bda72e42b3350a58f24e454f3c2c1815cb4e4`.
- A new CI run for the Batch 48 workflow change is required. The successful runs above validate the parent commit, not the changed workflow.
- Branch listing reports `protected=false` for all four branches; rulesets API is empty and the branch-protection endpoint returns 403 to this integration. Required-check enforcement is not enabled/confirmed.
- Main's current SHA has no Check Runs or commit status contexts.
- Main workflow files contain no schedule triggers. Daily schedules exist on the audit branch but GitHub executes scheduled workflows only from the default branch, so repository-native daily schedules are inactive on main.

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


## Daily full-project audit — 2026-12-02

### Repository state and source of truth
- Default branch: `main`, latest commit `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c` (2026-11-17). Main has 0 Check Runs and no commit-status contexts; the combined-status endpoint reports `pending` with an empty status list.
- Development branch: `audit/2026-11-20-safety-hardening`, latest head `5545e8babbcc84a030ddcac322d3c8f587f6d24e`. It is 147 commits ahead of main, with 106 changed files (+3,489 / -517). The audit branch contains 190 tracked files.
- Branch inventory: `main`, `audit/2026-11-20-safety-hardening`, `feature/independent-ble-module`, `fix/backend-health-probe-connection-lifecycle`. GitHub branch metadata reports all four as unprotected.
- Open PR #8 is not merged and remains mergeable; its head is the audit branch above. PR #9 and PR #10 remain drafts and are not mergeable because their recorded base SHA is `049e5a02075be271dc339f3433f17097d6a98222`, behind the current audit branch. No PR was merged and no force-push/rebase was performed.
- The three workflows on default `main` do not contain schedule triggers. Schedule definitions present only on the audit branch are not active while `main` remains the default branch.

### Completed implementation batches
- Commit `691ea147ed31dcd1873f109a8b3aa6cfa927d938`: compile-time guard prevents enabling protection decision logic in the monitor-only ESP32-C6 application; Kconfig help, commissioning guide, README and static regression check updated.
- Commit `e05482aa76535baf17ecce8b8b98a27745ffe333`: remote PostgreSQL TLS detection now considers libpq environment fallbacks; zero-volt battery samples are invalid; INA228 CONFIG.ADCRANGE readback is checked before current scaling is trusted; HIL/commissioning docs updated.
- Commit `7b6164c623c43bc86d9622222e798aca87c9d41b`: fixed an ESP-IDF compile failure caused by reusing the existing `ina_config` identifier; renamed the register value to `ina_config_reg` and extended the static guard.
- Commit `5545e8babbcc84a030ddcac322d3c8f587f6d24e`: configuration schema now requires `engineSignalRequired`; added a backend contract regression test; corrected API documentation from per-key to socket-peer plus authenticated-device rate limits.
- The earlier BLE schema checker mismatch in run 46568769714 was corrected in commit `9a6428bf497f84ab58c624c1dec610acd4aecf3c`. The later INA228 identifier compile failure was corrected in `7b6164c`.

### Latest validation — commit 5545e8b
- Firmware workflow run 46789221782: success. Partition layout, BLE schema/defaults, portable C configure/build/test, ESP-IDF build, OTA-slot size check, safe commissioning defaults and artifact upload all passed.
- Host-safety workflow run 46789221818: success (1/1 test).
- Backend workflow run 46789221841: success (88 tests passed); OpenAPI contract validation and API Docker build passed; pip-audit reported no known vulnerabilities. One Starlette TestClient deprecation warning remains non-fatal.
- The commit Check Runs are successful. The legacy combined commit-status endpoint still says pending because there are no status contexts; treat the completed Check Runs as the CI evidence. A duplicate workflow run was cancelled by concurrency and is not a test failure.
- Earlier full validation at commit 7b6164c also passed: 6 portable C tests, 1 host-safety test, 87 backend tests, ESP-IDF build and artifact checks.

### Build artifact inspection
- Latest ESP32-C6 artifact: workflow run 46789221782, artifact ID 15561851210, ZIP size 422,097 bytes, SHA-256 `f2533c92207d12522ab6b922d9e5b8570849e88b876ef807462d36aed4682098`. App binary is 670,752 bytes; OTA slot is 1,900,544 bytes (about 35.3% used). Flash metadata reports ESP32-C6, 4 MB, DIO/80 MHz; bootloader, app, partition table and initial OTA data are all marked unencrypted.
- Separate ESP32-C3 BLE-module artifact on PR #9: artifact ID 15448679847, ZIP SHA-256 `12c0a3b04d5d7c20c1c0f7dd4c69d70b1f3f3eab0eec1e6d2a80a5c5a8eeb2e0`; app binary 570,112 bytes with a 2 MB flash configuration. It is also an engineering, unencrypted build.
- Artifacts were inspected only. No firmware was flashed, signed, released, or used for production OTA.

### Full-repository audit findings still open
- Hardware remains a concept: the KiCad PCB is a mechanical/floorplan artifact, not a routed electrical board; there is no manufacturing-ready schematic, Gerber set, high-current power stage, selected/calibrated shunt, complete TVS/reverse-polarity/load-dump front end, or validated actuator path. BOM parts and ratings remain provisional. The current BOM lists generic INA228 rather than an automotive-qualified part; temperature, vibration, EMC and AEC-Q qualification evidence is absent.
- Engine interlock is a software sample-level check for OFF/UNKNOWN/RUNNING. There is no stable engine-off dwell/debounce policy, independent hardware interlock, or physical actuator driver. The controller's logical DISCONNECTED state is not proof of physical contact separation. These require hardware/safety design decisions and HIL evidence.
- NVS dual-slot generation/CRC logic has host fault-injection tests, but no physical brownout/power-cut test. Configuration is diagnostic-only and is not applied to the controller; no BLE/MQTT config-write path exists.
- C6 BLE telemetry is read-only but unauthenticated/unencrypted. The separate C3 module requests link encryption but uses Just Works without MITM protection, stores bonds in ordinary NVS, and is not connected end-to-end to a C6 UART telemetry sender.
- Backend telemetry does not yet carry the same explicit voltage/current/temperature validity flags as the BLE telemetry schema. PR #10 contains a draft migration 010 and ±2,000 A API/database range update; it is not integrated into this audit branch. The hardware current rating is not established by that software range.
- MQTT is a contract only; WeChat/Android/iOS/admin applications are scope documents rather than implemented clients. Device key generation, secure-element provisioning and production enrollment remain incomplete.
- OTA slots are reserved, but runtime OTA, image signing, secure boot, flash encryption, key lifecycle and eFuse provisioning are not enabled. No production OTA/security-fuse validation exists.
- CI has no coverage report, C static-analysis/fuzzing gate or SBOM/signature publication. Docker/ESP-IDF image tags remain mutable. All branches are currently unprotected; main has no scheduled workflows. These repository-policy changes were not made because they alter default-branch enforcement/automation.

### Next engineering priorities
1. Continue syncing and validating PR #9/#10 against the current audit head without force-pushing or merging PRs.
2. Resolve the telemetry validity and current-range contract before enabling cloud ingestion from firmware.
3. Freeze the shunt, current envelope, automotive-qualified sensor/power components and electrical protection design before any actuator implementation.
4. Specify and validate engine-off qualification, independent hardware interlock and physical actuator feedback with bench/HIL evidence.
5. Complete C6-to-C3 UART integration and a production-grade BLE identity/pairing/provisioning model.
6. Add coverage, sanitizers/static analysis, SBOM and immutable container-image references; enable main-branch schedules/protection only after explicit repository-policy approval.

No hardware/HIL/vehicle/EMC certification, production OTA, signing, eFuse or production-device validation is claimed.


## Daily full-project audit follow-up — 2026-12-02 (after head 4bea7e989c)

### Live repository state
- `main` remains at `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c` (2026-11-17); it is unchanged and has no check runs/status contexts. Its branch metadata reports protection disabled.
- The audit branch was at `4bea7e989ca1c9777df1cba590a71909827c9dcd` before this batch. PR #8 is open, non-draft and mergeable; no merge was performed.
- Four branches were observed: `main`, `audit/2026-11-20-safety-hardening`, `feature/independent-ble-module`, and `fix/backend-health-probe-connection-lifecycle`. All four report unprotected.
- PR #9 (independent BLE module) and PR #10 (backend hardening) remain draft and report unmergeable against an older recorded base SHA `049e5a02075be271dc339f3433f17097d6a98222`. They were not rebased, force-pushed or merged.

### Batch 53 changes
- PostgreSQL readiness probe now always closes its short-lived connection, including query-error paths. Added explicit regression tests for both paths.
- `/health/ready` now checks both PostgreSQL and Redis. Redis is mandatory for device rate limiting and replay protection, so a database-only readiness response was misleading. Added Redis probe and health-route tests.
- Service README now states that liveness is independent while readiness requires both dependencies.
- Commit and latest-head CI results are recorded in the daily run report; the batch entry does not claim unobserved validation.

### CI and artifact evidence before Batch 53
- PR #8 head `4bea7e989ca1c9777df1cba590a71909827c9dcd`: Backend run 46789785758 succeeded (88 tests, pip-audit found no known vulnerabilities, OpenAPI YAML validation and Docker build passed); Firmware run 46789785823 succeeded (ESP-IDF build, OTA-slot size and safe-default checks); Host Safety run 46789785794 succeeded (1/1 test).
- Duplicate push-event runs 46789778763 and 46789778616 were cancelled by concurrency; these are not failed test runs.
- Firmware artifact 15562025652: ZIP 422,099 bytes, SHA-256 `c0caa6626fb4ed7170c82e69b205f1eec56f2decb27f53b00699c3b0deb6581b`; application image 670,752 / 1,900,544 bytes (35.3%). Artifact was built, not flashed or released. The engineering build uses unencrypted flash images.
- Earlier failures were inspected: firmware run 46788263717 failed ESP-IDF compilation due to an `ina_config` identifier collision, fixed in commit `7b6164c623c43bc86d9622222e798aca87c9d41b`; run 46788706344 and current pre-batch run 46789785823 passed. Earlier BLE documentation-check failure 46568769714 was fixed in `9a6428bf497f84ab58c624c1dec610acd4aecf3c`.

### Full-repository risks confirmed
- KiCad PCB is only a mechanical/floorplan template with no electrical footprints, pads, nets, tracks or vias. The schematic is a functional text description, not a native electrical schematic. BOM components/ratings remain provisional; no Gerber, drill, ERC/DRC, high-current path, selected shunt, automotive input protection or actuator power stage is released.
- Engine OFF qualification is a software sample-level interlock; no independent hardware interlock, debounce/dwell policy or actuator feedback timeout has been HIL-validated. GPIO validity requires the external fail-low conditioning described in the BOM/harness notes.
- NVS dual-slot journal has host fault-injection tests only; physical flash brownout, power-cut and endurance behavior remain unverified. Persisted configuration is diagnostic-only and not applied.
- ESP32-C6 BLE is read-only, unauthenticated and unencrypted. PR #9's separate ESP32-C3 BLE transport is still draft; Just Works does not provide MITM authentication, and end-to-end C6 UART integration and hardware/RF validation remain open.
- Backend current acceptance remains ±1,000 A while firmware configuration's software ceiling is ±2,000 A. PR #10's migration 010/range widening is not adopted here because the software envelope must be reviewed against the unapproved hardware current rating. Telemetry validity flags are also not yet represented end-to-end.
- MQTT is contract/tests only; mobile, WeChat and admin directories are scope documents; device key generation, secure-element provisioning and production enrollment are incomplete.
- OTA partition slots are reserved but there is no production OTA runtime, signing, anti-rollback provisioning, Secure Boot, Flash Encryption or eFuse lifecycle. CI artifact build/size checks are not production OTA verification.
- CI lacks coverage reporting, C static analysis/fuzzing, SBOM publication and immutable container/ESP-IDF base-image references. Schedules exist on the audit branch but are not active on default main. Main branch protection/required checks remain disabled.

### Next priorities
1. Validate Batch 53 CI on the resulting audit-branch head and resolve any new failures.
2. Review PR #9 and #10 against the current audit head without merging; do not widen the ±2,000 A contract until the rating decision is reviewed.
3. Add end-to-end sensor-validity fields to the cloud telemetry contract after defining backward-compatible semantics.
4. Complete the C6↔C3 UART integration and BLE identity/authorization design before pairing/control features.
5. Continue electrical design review, current/shunt/contactor selection and independent safety-chain requirements before any actuator implementation.
6. Add coverage, sanitizers/static analysis, SBOM and immutable image digests; repository-wide branch-protection and default-branch schedule changes remain approval-gated.

No hardware, HIL, vehicle, EMC, thermal, certification, production OTA, signing, eFuse or production-device verification is claimed.


## Daily full-project audit update — 2026-12-02 (Batch 54 baseline)

- `main` remains at `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c`; the audit branch baseline before Batch 54 is `05fd6e021dff8e0a9b2b15736075bbbb426f38b7`. PR #8 remains open and unmerged.
- At baseline head `05fd6e021dff8e0a9b2b15736075bbbb426f38b7`, PR #8 Backend run 46790744768 passed 94 tests, dependency audit, OpenAPI validation and container build; Firmware run 46790744976 passed all 6 portable C tests, ESP-IDF 5.4 build, partition/default checks and uploaded the engineering artifact; Host Safety run 46790744801 passed 1/1 test.
- Main has no check-run/status evidence for this audit head; branch protection is not enabled. PR #9 and #10 remain draft and are not merged.
- Batch 54 addresses three fail-closed backend gaps: revoked credentials with a stale `active` status are now rejected when `revoked_at` is set; read APIs hold shared row locks across authorization and data retrieval to serialize concurrent membership/user/device revocation; API telemetry rejects zero/negative voltage values because the INA228 conversion treats 0 V as invalid.
- OpenAPI and API contract text now describe positive voltage validation and PostgreSQL+Redis readiness. A database-level positive-voltage constraint is still pending a separately numbered migration; PR #10 already contains a competing migration 010, so this batch deliberately does not introduce a conflicting migration or alter the unapproved current-range proposal.
- The BLE-to-cloud sensor-validity mapping, current-range decision (API/database ±1,000 A vs firmware software ceiling ±2,000 A), end-to-end C6↔C3 UART integration, BLE MITM/device identity, and production credential lifecycle remain open.
- Hardware/electrical design, physical actuator path, NVS power-cut/endurance, HIL/vehicle/EMC/thermal tests, signed production OTA, Secure Boot/Flash Encryption/NVS Encryption and eFuse behavior remain unverified or unimplemented.


### Batch 54 resulting-head validation — 2026-12-02
- Resulting audit head: `629a5ba56c07086a51b83db2f2fd61a0689d60e4`.
- Backend run 46792495532: success; 98 tests passed, pip-audit passed, OpenAPI YAML validation passed and Docker image build completed. One non-failing Starlette TestClient/httpx deprecation warning remains.
- Firmware run 46792495583: success; all 6 portable C tests passed, ESP-IDF 5.4.5 build passed, partition/safe-default checks passed. App image 670,752 / 1,900,544 bytes (35.3%).
- Host Safety run 46792495718: success; 1/1 test passed.
- Engineering artifact 15562975892: 422,100-byte ZIP, SHA-256 `7e6906f89d4a1cd93ad92d59e2109d3f0281c9e5567054c5bca54f8c3e2d2153`; ESP32-C6 image 670,752 bytes. Flash arguments mark bootloader, app, partition table and OTA data as unencrypted. Artifact was inspected, not flashed or released.


## Daily full-project audit update — 2026-12-02 (Batch 55 validation)

- Batch 55 code head: `8a20d7c239208403cc4dc029853117fa73a9db79`. The follow-up documentation commit records these results without changing runtime code.
- Backend run 46793385801: success; 103 tests passed, strict pip-audit passed, OpenAPI YAML validation passed, and API Docker build passed. One non-failing Starlette TestClient/httpx deprecation warning remains.
- Firmware run 46793385641: success; 6/6 portable C tests passed, ESP-IDF 5.4.5 build passed, 4 MiB/two-slot partition validation and commissioning-safe-default checks passed.
- Host Safety run 46793385717: success; 1/1 test passed.
- Firmware artifact 15561229598: 422,087-byte ZIP; SHA-256 `51c439e943fbbcb4fd0d8b2642b5dee4a2047fb55c87790ff13f8821807c3956`; ESP32-C6 app image 670,752 / 1,900,544 bytes (35.3%). Flash metadata marks all images unencrypted. Artifact inspected only; not flashed or released.
- Latest audit-branch check runs are all successful; combined commit status contexts remain empty. PR #8 is open, non-draft and mergeable-clean; no merge was performed. PR #9 and #10 remain draft/dirty and unmerged.
- Main remains at `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c` with no check runs or commit statuses for that head. All four branches report unprotected. No production DB, credentials, devices, eFuse or OTA operations were used.
