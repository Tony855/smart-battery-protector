# Daily Engineering Audit — 2026-12-07 (Batch 60)

## Repository snapshot

Repository: Tony855/smart-battery-protector
Audit branch: audit/2026-11-20-safety-hardening
Reviewed HEAD: 4b3672fbc34280096a46b07829bfee2cdfcedda7
Default branch: main
main HEAD: cc309fa69e49dab4ca53a8c71ee8c73524bcb95c

The branch search returned four branches: main, audit/2026-11-20-safety-hardening, feature/independent-ble-module, and fix/backend-health-probe-connection-lifecycle. Compare main...audit reports 159 commits ahead and 0 behind. No main mutation or PR merge was performed.

## Open pull requests

- PR #8 is open and non-draft. Its description identifies the audit branch as the head and main as base. GitHub's latest PR-event checks for reviewed HEAD 4b3672f are green. Mergeability was not treated as authorization to merge.
- PR #9 is open draft: independent ESP32-C3 BLE transport. Its own description explicitly records Just Works without MITM and provisional hardware choices.
- PR #10 is open draft: backend telemetry range and PostgreSQL readiness lifecycle; migration 010 remains unapplied to production.

The search endpoint returned the three open PRs. Their PR descriptions are useful summaries, not substitutes for reviewing source code or head checks.

## Latest HEAD CI evidence

For reviewed HEAD 4b3672fbc34280096a46b07829bfee2cdfcedda7, PR-event runs:

- Backend service tests: run 47595278241 — success.
- Firmware portable core tests: run 47595278244 — success.
- Host safety gate tests: run 47595278221 — success.

Job-step inspection confirms:
- Backend: checkout, Python setup, install, pip-audit, tests, OpenAPI YAML validation, Docker build all succeeded.
- Firmware: partition validation, BLE schema/read-only contract validation, CMake configure/build/CTest, ESP32-C6 ESP-IDF build, OTA-slot size check, safe commissioning defaults and artifact upload all succeeded.
- Host safety: configure, build and test all succeeded.

Push-event runs 47595275794 (Firmware) and 47595275792 (Backend) were cancelled by concurrency. These are cancellations, not failed test conclusions. The corresponding PR-event runs above completed successfully.

Firmware artifact from run 47595278244:
- ID: 15965045299
- Name: sbp-esp32c6-firmware
- Size: 422,090 bytes
- Digest: sha256:eb055dc8da5e3507d81d5d9bc6af6631f0f8e3564f02f6e5bb322fed70454419
- Built from HEAD 4b3672fbc34280096a46b07829bfee2cdfcedda7
- Expires: 2027-03-06
This is an engineering CI artifact only. It was not flashed, signed for production, published or used for OTA.

No failing job was reported in the three PR-event runs. Main HEAD remains a separate concern: the previously recorded main snapshot has no check-runs or status contexts and branch protection disabled. Do not infer main validation from PR checks.

## Source-level recheck

Re-read firmware/esp-idf/main/ble_service.c at the audit branch:
- telemetry and diagnostics characteristics are exposed with BLE_GATT_CHR_F_READ;
- telemetry also has NOTIFY;
- both access callbacks explicitly discard conn_handle and do not query link encryption, authentication, bond identity or application authorization;
- advertising is connectable and general discoverable;
- connect handling logs connection success but does not initiate an authentication/encryption state machine.

This confirms the P0 BLE disclosure finding remains present at reviewed HEAD. A blind switch to encrypted GATT permissions or Just Works would not establish device-owner identity and may create an unrecoverable provisioning/maintenance path. A proper remediation requires an explicit enrollment, ownership transfer, recovery, repair and revocation model plus negative tests. No incomplete security toggle was applied.

The hardware README was re-read: Rev A PCB is explicitly a 100 x 70 mm mechanical floorplan with no electrical footprints, pads, copper nets, tracks, vias or fabrication layers. It is not manufacturable. BOM component selection and electrical design remain incomplete.

The previous full-tree audit recorded a complete recursive inventory (not truncated) of the repository. This run revalidated current refs, PRs, current-head CI jobs/artifact and the P0 source evidence; it does not claim a new physical/hardware audit.

## Current risk register

### P0 — BLE information disclosure
C6 telemetry and diagnostics reads are not encrypted or authenticated. Production BLE release blocked.

### P1 — Independent BLE module identity
PR #9 enables bonding/encrypted reads but configures no MITM and no-input/no-output pairing. Link encryption is not peer identity.

### P1 — C6-to-C3 UART authenticity
CRC/sequence/framing protect against accidental corruption and basic replay ordering, not malicious frame forgery. Physical access/tamper boundary and authenticated message/key lifecycle remain unresolved.

### P1 — Main branch quality controls
main is 159 commits behind the audit branch; latest known main HEAD has no check-runs/status contexts and no branch protection. Scheduled workflows in a non-default branch do not activate the default-branch schedule. No automatic main changes or merge were performed.

### P1 — Hardware is not production-ready
No native electrical schematic/routed PCB/manufacturing outputs. High-current shunt, busbar, fuse, contactor, connectors, transient protection, thermal and DC interruption design remain unapproved. The ±2,000 A software envelope is not a hardware rating.

### P1/P2 — Product integration gaps
MQTT has contract-level coverage but no completed broker/client runtime. Production OTA/signing/key provisioning, Secure Boot/Flash Encryption lifecycle and manufacturing provisioning are incomplete.

## Work performed

This batch refreshes the evidence record with the exact current branch comparison, open PR inventory, latest-head PR workflow results, job-step outcomes and current artifact digest. The P0 BLE source was re-read and confirmed. No safe standalone code fix can establish owner authentication without selecting the missing product enrollment/recovery policy; therefore no security theater or unsupported architecture choice was committed.

## Safety boundary

No production database migration, production credential use, secret/key generation, production OTA, firmware release, eFuse operation, device flashing, hardware energization, HIL, vehicle, EMC, thermal or certification test was performed. None is claimed as passed.

## Next actions

1. Define a testable BLE enrollment/identity/ownership-transfer/recovery/revocation model; implement authenticated GATT access and unauthorized-client negative tests.
2. Define C6-C3 UART tamper boundary and decide whether authenticated framing is required; add MAC/replay/tamper tests if required by the threat model.
3. Continue portable C fault-state, sensor-validity and NVS power-loss test review.
4. Reconcile PR #9/#10 base history without force-push or loss of commits.
5. Complete native electrical schematic, rated component selection, transient/power analysis and routed PCB before ERC/DRC/Gerber.
6. Keep software telemetry limits distinct from approved physical current ratings; review migration 010 and legacy data before any production migration.
7. Activate scheduled CI and branch protection only through authorized default-branch changes.

Status: reviewed audit HEAD PR checks green; main remains stale/unprotected with no current check evidence; P0 BLE disclosure and hardware manufacturing blockers remain open.