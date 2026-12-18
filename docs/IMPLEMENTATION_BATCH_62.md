# Batch 62 — Daily engineering audit (2026-12-09)

## Snapshot

Repository: Tony855/smart-battery-protector  
Default branch: main  
Main HEAD: `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c`  
PR #8 head (audit branch): `9cf168a81ea59650a6860708488c2a234f0040d0`

Branches returned by GitHub: main, audit/2026-11-20-safety-hardening, feature/independent-ble-module, fix/backend-health-probe-connection-lifecycle.

Open PRs:
- #8 audit hardening — open, non-draft, mergeable=true at query time; 161 commits / 121 changed files.
- #9 independent BLE module — open Draft, mergeable=false; head dd65a52057ca2b5d8e7e53dbb1270df68bacc5ad.
- #10 backend / migration 010 — open Draft, mergeable=false; head e6a7e17411904e94b10982b812b038e0772d9d36.

No PR was merged. Main was not modified.

## Latest-head CI evidence

For PR #8 head `9cf168a81ea59650a6860708488c2a234f0040d0`:

- Backend run 47960510408 — completed / success.
- Firmware run 47960510327 — completed / success.
- Host Safety run 47960510341 — completed / success.
- Combined commit status contexts: none.
- Push runs 47960502097 (Firmware) and 47960502394 (Backend) were cancelled by concurrency; equivalent PR runs for this exact SHA passed.
- No failed job was present on the current PR head; no retry was needed.

Firmware job steps passed: 4 MiB partition validation, BLE schema/read-only contract validation, CMake configure/build, CTest, ESP32-C6 ESP-IDF build, OTA slot fit, commissioning safe-default validation and artifact upload.

Backend job steps passed: PostgreSQL service startup, checkout/setup, install, Python dependency audit, tests, OpenAPI YAML validation and API container build.

Host Safety configure/build/test steps passed.

Firmware artifact:
- ID: 16122374261
- Name: sbp-esp32c6-firmware
- Size: 422,120 bytes
- SHA-256: 8240274547d0ee8f8a3b483e920f323f3e42cce0569c3595f61f1a952991943f
- Built from PR #8 head 9cf168a81ea59650a6860708488c2a234f0040d0
- Expires: 2027-03-08
- CI artifact only; not flashed or released.

## Main-branch CI gap reconfirmed from source

Read all three workflow files on main:
- .github/workflows/backend-service-test.yml
- .github/workflows/firmware-core-test.yml
- .github/workflows/host-safety-test.yml

They still use floating action tags (checkout@v4; backend also setup-python@v5), lack explicit least-privilege `permissions`, and have push / pull_request / workflow_dispatch triggers but no daily schedule. The queried main HEAD has no workflow runs and no combined status contexts. This is a default-branch activation gap, not evidence that PR #8 CI failed.

The audit branch has pinned action SHAs and tighter workflow permissions, but the schedule cannot run until the workflow change is merged into the default branch. No merge was performed.

## Source and engineering findings

### P0 — BLE access control remains a production blocker
At PR #8 head, `firmware/esp-idf/main/ble_service.c` exposes telemetry and diagnostics GATT reads. The read callbacks discard the connection handle and do not enforce an authenticated, authorized peer. The correct remediation must include enrollment, ownership binding, MITM-capable identity, key/bond lifecycle, recovery, transfer/revocation and negative tests. Do not equate Just Works link encryption with owner authentication.

PR #9 still explicitly describes Just Works without MITM. UART CRC/sequence framing detects accidental corruption/replay patterns but is not cryptographic message authentication.

### P1 — Hardware safety and manufacturability
README and hardware documentation state Rev A KiCad is a mechanical floorplan template, not an electrical/routed PCB. No production-ready electrical schematic, routed copper, ERC/DRC or fabrication output is evidenced. High-current DC interrupt rating, fuse coordination, thermal design, transient protection and independent hardwired engine interlock remain unvalidated.

### P1 — NVS / HIL evidence
Host tests and ESP-IDF build do not prove real flash brownout behavior, wear, reset output levels or physical actuator behavior. A repository HIL test plan commit `cf185b7f06574015a6ebde46fce4bbc062b7920d` enumerates HIL-001..HIL-022 and explicitly says HIL/vehicle tests have not been run. Treat it as a plan, not test evidence.

### P1 — Backend and migration
PR #10 migration 010 is source/test work only. Do not apply to production until legacy-data preflight and product current-rating policy are reviewed. A software ±2,000 A envelope is not a hardware rating or DC breaking-capacity approval.

### P2 — Runtime integration and product scope
MQTT contract tests are not a deployed broker/client with TLS provisioning, reconnect, authorization and end-to-end evidence. Mobile/WeChat/admin completion and production OTA/key lifecycle remain incomplete.

## Execution boundary

No code or configuration change was made that would pretend to solve BLE identity without an approved enrollment/key lifecycle. No production credentials, keys, migration, OTA, eFuse, hardware programming, vehicle test or PR merge was performed.

## Next work

1. Implement BLE authorization only after defining the complete owner/enrollment/recovery/revocation state machine; add unauthenticated, unencrypted, wrong-owner and revoked-peer negative tests.
2. Continue C6-C3 UART threat-boundary review and authenticated framing design.
3. Convert engine interlock requirements into independent hardware safety-chain requirements and bench/HIL evidence templates.
4. Extend NVS fault-injection tests and explicitly separate host simulation from target brownout tests.
5. Review migration 010 against real legacy constraints without executing it.
6. Develop native KiCad electrical schematic, component ratings and routed PCB with ERC/DRC.
7. Keep main CI gap visible; PR #8 must be reviewed and merged by authorized maintainers before default-branch scheduled automation becomes active.

Hardware HIL, vehicle, sensor calibration, EMC, thermal, certification, production OTA, Secure Boot/Flash Encryption and eFuse behavior remain unverified.
