# Daily Engineering Audit — 2026-12-06 (Batch 59)

## Scope and evidence
Repository: Tony855/smart-battery-protector  
Audit branch head reviewed: 6e844cd284a2126a942dc04f1ee66b24fddfab63  
Default branch: main  
Audit date: 2026-12-06

The recursive Git tree for the audit head was complete (truncated=false): 232 tree entries, 202 blobs. Relevant inventory: firmware 39 files, backend 56 files, docs 78 files, hardware 10 files, and three GitHub Actions workflows. The audit included the entire tree inventory and targeted source/configuration review across firmware, backend, hardware, CI, and documentation; it was not limited to the most recently changed files.

## Repository and PR state
- main: cc309fa69e49dab4ca53a8c71ee8c73524bcb95c (last commit 2026-11-17T11:31:36Z), branch protection disabled.
- main commit check-runs: 0; commit statuses: 0 (combined status reports pending because no contexts exist).
- PR #8: open, non-draft, head 6e844cd284a2126a942dc04f1ee66b24fddfab63, base main at cc309fa69e49dab4ca53a8c71ee8c73524bcb95c, mergeable=true at query time; 158 commits / 118 changed files. Not merged.
- PR #9: open draft, head dd65a52057ca2b5d8e7e53dbb1270df68bacc5ad, base audit branch at stale base 049e5a02075be271dc339f3433f17097d6a98222; mergeable=false. Not merged.
- PR #10: open draft, head e6a7e17411904e94b10982b812b038e0772d9d36, same stale base 049e5a02075be271dc339f3433f17097d6a98222; mergeable=false. Not merged.
- No PR was merged and main was not modified.

## Latest-head CI
For audit head 6e844cd284a2126a942dc04f1ee66b24fddfab63:
- PR-event run 47463080548, Firmware portable core tests: success.
- PR-event run 47463080552, Host safety gate tests: success.
- PR-event run 47463080565, Backend service tests: success.
- Push-event runs 47463074829 (Firmware) and 47463074796 (Backend) were cancelled by concurrency; these are not test failures.
- Combined commit status contexts are empty. Workflow runs above are the actual checks.
- Firmware job steps all succeeded: partition validation, BLE schema/read-only contract check, CMake configure/build/CTest, ESP32-C6 ESP-IDF build, OTA-slot size check, safe commissioning defaults and artifact upload.
- Backend job steps all succeeded: install, pip-audit, tests, OpenAPI YAML validation and Docker image build.
- Host safety configure/build/test steps all succeeded.

Firmware artifact:
- Artifact ID: 15908242072
- Name: sbp-esp32c6-firmware
- ZIP size: 422,091 bytes
- GitHub artifact digest: sha256:2ff8111b8172a82da4132b4e5d8aa410bee17271022eabf1d481fefa580358d5
- Built from 6e844cd284a2126a942dc04f1ee66b24fddfab63; expires 2027-03-05.
- This is an engineering CI artifact only, not a release or production OTA package.

## Confirmed findings

### P0 — C6 BLE read characteristics are unauthenticated and unencrypted
On main and the audit PR head, firmware/esp-idf/main/ble_service.c exposes telemetry and diagnostics with BLE_GATT_CHR_F_READ (and telemetry notify) without a connection security/authorization check. The access callbacks ignore conn_handle. This exposes operational telemetry/diagnostics to nearby BLE clients.
Disposition: do not claim production privacy/security. A safe final fix requires an agreed enrollment and ownership model, MITM-capable pairing or an authenticated application-layer scheme, bond lifecycle/recovery/revocation, and negative tests. Merely switching to Just Works encryption would not establish client identity. No production security policy was invented in this batch.

### P1 — Daily Actions are present only on the audit branch
The audit branch's Backend and Firmware workflows contain schedule triggers, pinned Action SHAs and contents:read permissions. The current main versions do not contain schedule triggers, explicit permissions, or the same pinned action revisions (they use checkout@v4 and setup-python@v5). GitHub scheduled workflows run from the default branch, so the schedules on the unmerged audit branch do not provide effective daily scheduled CI yet. PR #8 contains these changes but remains unmerged by instruction. Main also has no check-runs/status contexts at its current HEAD.
Disposition: retain the proposed changes in PR #8; do not merge or mutate main automatically.

### P1 — Independent BLE module still uses Just Works without MITM
PR #9 enables bonding, Secure Connections and encrypted GATT reads, but sets sm_mitm=0 and BLE_HS_IO_NO_INPUT_OUTPUT. Link encryption is not proof of peer identity. Persistent bonds also do not, by themselves, prove encrypted-at-rest NVS storage. Production enrollment, recovery, revocation and key storage remain unresolved.

### P1 — C6-to-C3 UART CRC is not message authentication
The independent module protocol includes framing, bounds, sequence and CRC. CRC detects accidental corruption but is not a cryptographic authenticity/integrity mechanism against an attacker able to inject on the UART. The physical exposure/tamper boundary and whether a MAC/key lifecycle is required must be established before production integration.

### P1 — Rev A PCB is explicitly not manufacturable
The hardware tree contains a functional Markdown netlist and SVG, but no native .kicad_sch. The KiCad PCB README explicitly states the .kicad_pcb is only a 100 x 70 mm mechanical floorplan with no electrical footprints, pads, copper nets, tracks, vias or fabrication layers. BOM has unresolved regulator, connectors, TVS and shunt choices. Rev A is a low-voltage controller/sensor proposal; it does not carry starter-motor current. No Gerber/drill/assembly release exists.

### P1 — Power/current ratings are not frozen
The software/API envelope of ±2,000 A is not a hardware rating. Shunt, busbar, fuse, contactor, connectors, DC breaking capability, short-circuit coordination, transient and thermal limits remain unapproved. Migration 010 is present only on PR #10 branch and has not been applied to production.

### P1 — Main branch has no enforced quality gate
The main branch endpoint reports protected=false and required status checks disabled. Combined with zero main check runs/status contexts, there is no current evidence of CI validation for main HEAD. Do not infer that PR branch CI means main is validated.

### P2 — OTA/security lifecycle incomplete
Partition CSV defines OTA slots and an encrypted nvs_keys partition flag, but the engineering artifact is not encrypted and no production signing/secure boot/flash encryption/key provisioning/anti-rollback/eFuse workflow has been proven. Partition layout validation is not production OTA validation.

## Cross-project audit matrix
- Portable C controller / ESP-IDF / ESP32-C6: CI host tests and target build pass; C6 app remains monitor-only and has no physical actuator output.
- INA228/TMP117: conversion/identity/configuration code exists; software validation is not calibration or electrical fault-injection evidence.
- Engine interlock / power disconnect: software fail-safe logic exists; isolated input circuits, independent hardware inhibit and contactor fail-safe behavior remain unverified.
- NVS dual-slot: software tests exist; no real brownout/power-cut endurance evidence.
- BLE: C6 access security blocker above; C3 transport still lacks MITM enrollment and UART message authentication.
- PostgreSQL/API: PR #8 and #10 contain significant auth, transaction, TLS, health-probe and migration safeguards; #10 remains draft and migration 010 is not deployed.
- MQTT: contract-level work only; broker/client/runtime integration remains incomplete.
- PCB/BOM/schematic: engineering proposal only; no fabrication-ready electrical design.
- Partition/OTA/signing/keys: partition checks pass; production secure boot, encryption, signing and provisioning remain unverified.
- Deployment/dependencies/docs: CI validates backend package, OpenAPI and Docker build; production deployment/rollback and complete lock/SBOM remain follow-up work.
- Tests/CI/supply chain: current audit-head three workflows pass; main is stale, unprotected and lacks active checks. No HIL or hardware coverage is evidenced.

## Work performed in this batch
This batch was an evidence-based audit and release-gate update. No safe code-only change can close the P0 BLE identity gap without choosing a product enrollment/recovery policy; no hardware files can be truthfully marked manufacturable. The report records exact blockers rather than applying an incomplete security toggle or fabricating hardware verification.

## Safety and authorization boundary
No production DB migration, secret/key generation, production credential use, OTA, firmware release, eFuse operation, device flashing, hardware energization, HIL, vehicle, EMC, thermal or certification test was performed. None is claimed as passed.

## Next work, ordered
1. Define and implement a testable BLE enrollment/identity/recovery/revocation policy; then enforce encrypted + authenticated access and negative tests on C6 and C3.
2. Establish UART physical threat boundary and authenticated framing decision; test replay, tamper and malformed streams.
3. Continue C-core sensor validity and engine/actuator fault-state review; add host fault-injection tests where pure software evidence is meaningful.
4. Reconcile PR #9/#10 base history without force-push or loss of commits; keep both drafts until integration and checks pass.
5. Complete native electrical schematic, component selection, power-front-end/transient analysis and routed PCB before ERC/DRC/Gerber.
6. Keep ±2 kA software envelope clearly separate from approved physical current ratings; review migration 010 and legacy-data compatibility before any production migration.
7. Activate scheduled CI only after an authorized merge to default branch; then add required checks/branch protection under an explicit repository policy.

Status: latest audit-head CI green; latest main has no checks and is unprotected; P0 BLE exposure remains open; hardware, HIL, vehicle, certification and production OTA remain unverified.
