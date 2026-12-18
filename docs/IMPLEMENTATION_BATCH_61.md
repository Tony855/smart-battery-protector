# Batch 61 — Daily full-repository audit (2026-12-08)

## Snapshot and scope

Audited the repository default branch, all four branch refs, all open pull requests, the recursive Git tree at the current audit head, workflow runs/checks, commit statuses, firmware artifacts, and representative implementation files across firmware, backend, protocol, hardware, CI and documentation.

- Default branch: `main`
- Main HEAD: `cc309fa69e49dab4ca53a8c71ee8c73524bcb95c`
- Audit branch HEAD before this documentation commit: `d2e14ef81b4d78d9e0d4d123af138da475b164d6`
- Compare main...audit: 160 commits ahead, 0 behind.
- Four branches: main, audit/2026-11-20-safety-hardening, feature/independent-ble-module, fix/backend-health-probe-connection-lifecycle.
- Three open PRs: #8 (ready for review), #9 (Draft), #10 (Draft).
- PR #8 reports 160 commits and 120 changed files; it remains unmerged.

## Latest-head CI evidence

For audit HEAD `d2e14ef81b4d78d9e0d4d123af138da475b164d6`:

- PR Firmware run 47728717004: success. Partition validation, BLE schema/read-only contract validation, CMake configure/build, CTest, ESP32-C6 ESP-IDF build, OTA slot fit, commissioning safe-default check and artifact upload all succeeded.
- PR Backend run 47728716993: success. PostgreSQL service startup, pinned checkout/setup-python actions, install, dependency audit, pytest, OpenAPI YAML validation and Docker build all succeeded.
- PR Host Safety run 47728717020: success. Configure, build and tests succeeded.
- Push runs 47728710514 (Firmware) and 47728710534 (Backend) were cancelled by concurrency. They are not failures; equivalent PR checks for the same HEAD succeeded.
- Combined commit status contexts for the audit HEAD: none. The three PR workflow runs are the verification evidence.
- No failed job was reported on the current HEAD, so no retry was warranted.

Latest retained ESP32-C6 artifact:
- Artifact ID: 16020607088
- ZIP size: 422,089 bytes
- GitHub digest: sha256:af03e62b423a0c3ee3083f4119e9fec3a58ffd3e511c76436ee3080252c39642
- Artifact run HEAD: d2e14ef81b4d78d9e0d4d123af138da475b164d6
- Artifact is a CI build output only; it was not flashed or released.

## Main branch CI gap

The current main HEAD has zero Check Runs and no commit status contexts. The most recent run returned by the main-branch Actions query is run 44074491646 on 2026-11-17 at commit 8cc7513d1c61af4972434fd5700cc45c3ae6021f. No newer main-branch workflow run was present in the queried run list.

The three workflow files on main still use floating action tags (checkout@v4, setup-python@v5) and do not declare explicit least-privilege workflow permissions. They have push, pull_request and workflow_dispatch triggers, but no schedule trigger. The audit branch's workflow improvements do not run on a schedule until they are present on the default branch. No change was made to main and no PR was merged.

## Confirmed source-level safety finding: C6 BLE

At the audited HEAD, `firmware/esp-idf/main/ble_service.c` still exposes telemetry and diagnostics with `BLE_GATT_CHR_F_READ`. Both access callbacks explicitly discard `conn_handle` and do not check encryption, authentication or an authorized peer identity. Advertising is connectable and the GAP event handler logs connection/disconnection but does not establish an authenticated peer authorization state.

This is a production-release blocker for private telemetry/diagnostics. A safe complete remediation requires an approved enrollment/ownership, MITM-capable authentication, bond/key lifecycle, recovery/transfer and service authorization design. Merely enabling Just Works or adding an encryption flag without the matching lifecycle is not a complete identity solution. No partial code change was made that would either leave the flaw intact while claiming a fix or silently lock out legitimate users.

## Cross-project audit conclusions

- Firmware: CI confirms portable C tests and ESP32-C6 build, not electrical behavior, sensor calibration, actuator operation or vehicle safety.
- Measurement: firmware/API unit and range contracts need continued end-to-end consistency review; software ranges are not hardware ratings.
- Engine interlock / disconnect: current ESP32-C6 build remains monitor/commissioning oriented; no physical high-current actuator or independent hardwired safety chain has been validated.
- NVS: host/mock power-failure tests are not equivalent to real flash brownout, wear or power-cut testing on target hardware.
- BLE/UART: C6 access control remains inadequate; C3 Just Works/MITM gap and UART CRC-vs-authentication boundary remain production blockers.
- Backend/PostgreSQL: current PR #10 adds migration 010 to widen the software telemetry current envelope. This is not a hardware rating approval. Migration has not been applied to production; legacy-data preflight and product rating decision remain prerequisites.
- MQTT: contract tests do not prove a deployed broker/client, certificate provisioning, reconnect behavior or end-to-end device authorization.
- PCB: `hardware/rev_a/pcb/README.md` explicitly identifies the board as a mechanical floorplan template with no electrical footprints, pads, nets, tracks, vias or fabrication layers. It is not manufacturable. Functional Markdown/SVG diagrams are not a native electrical schematic.
- OTA/security: a partition layout and unsigned/un-encrypted CI image are not production signed OTA, Secure Boot, Flash/NVS encryption, anti-rollback or eFuse validation.
- Supply chain: main's floating action tags and missing explicit permissions remain weaker than the audit branch's CI hardening. Full SBOM/image signing and dependency reproducibility remain incomplete.

## PR status and blockers

- PR #8: open, non-Draft, GitHub reports mergeable=true at query time. No merge performed.
- PR #9: open Draft, independent BLE module; integration/security work remains.
- PR #10: open Draft, backend current-range/migration work; do not apply migration 010 to production without product-rating policy and legacy-data review.

## Actions taken

- No source change was made because the most significant current code issue (C6 BLE peer authentication) cannot be safely fixed in isolation without settling enrollment, recovery and key lifecycle semantics.
- Added this evidence-based audit record to the existing audit branch.
- No PR merge, main modification, production migration, production credential/key action, device flashing, OTA release, eFuse operation or destructive hardware configuration was performed.

## Next priorities

1. Resolve C6/C3 BLE enrollment, authenticated pairing, peer authorization, recovery and key revocation design; then implement fail-closed authorization and negative tests.
2. Define independent physical disconnect/interlock architecture and validate the complete energy path before enabling any actuator.
3. Complete NVS target brownout/power-cut and endurance test plan.
4. Reconcile software current envelope, sensor/shunt range, busbar, connector, fuse and DC interruption ratings before treating migration 010 as a production-ready schema change.
5. Complete native KiCad schematic, component selection, ERC/DRC, routed PCB and fabrication outputs.
6. Implement and integration-test MQTT broker/client identity, TLS, reconnect, replay and authorization.
7. Bring CI hardening to main only through reviewed PR integration; then verify a real scheduled run from default branch.

Hardware HIL, real-vehicle, calibration, thermal, EMC, certification, production OTA, Secure Boot/eFuse and production key-injection tests remain NOT VERIFIED.
