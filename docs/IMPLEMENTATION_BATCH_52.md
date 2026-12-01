# Implementation Batch 52 — workflow supply chain and safety-state contract

Date: 2026-12-01

## CI hardening
- Pinned `actions/checkout` to `fbc6f3992d24b796d5a048ff273f7fcc4a7b6c09` (v5), `actions/setup-python` to `ece7cb06caefa5fff74198d8649806c4678c61a1` (v6), and `actions/upload-artifact` to `cf430e030ddbb5b0abf93d22962f4752f3646cd9` (v7). These SHAs were verified from resolved-action logs of successful runs.
- Added source-branch concurrency groups to backend and host-safety workflows so a push and its pull_request event do not run the same checks twice.
- Applied the firmware action pins to the independent BLE feature branch as well. Docker image tags remain mutable because no verified digests were selected.

## Safety contract corrections
- BLE `pe` now means decision-logic enablement, not physical protection or a switched battery path. Checked-in defaults keep it false; engineering builds may evaluate the state machine but still have no actuator driver.
- HIL plan now includes actuator feedback mismatch/timeout (HIL-034) and a SKU-specific DC interruption envelope (HIL-035).
- State-machine specification now states that logical DISCONNECTED is not physical confirmation and that DC breaking capacity is separate from continuous current.

## Validation
- Audit branch commit `71e2ee724816315c6c40d4678e068f86fd4d60f7`: Host Safety 46568219805 success; Backend 46568219834 success (85 passed, strict pip-audit, OpenAPI and Docker build); Firmware 46568219816 success (6/6 portable C tests, ESP-IDF 5.4 build, partition and safe-default checks).
- Firmware artifact 15448094372: ZIP 422,028 bytes, SHA-256 `5a22c5fef68628d1abd1b9a1dac6d7e36ff875f5f859a197a63d52bc8438070d`; C6 app 670,544 / 1,900,544 bytes (35.3%). Flasher metadata reports all image entries unencrypted.
- No artifact was flashed or released. No physical, HIL, vehicle, production OTA, secure-boot/eFuse or certification result is claimed.

## Remaining blockers
- No actuator driver, feedback timeout/mismatch state machine or approved DC breaking envelope.
- No native electrical schematic, routed PCB, ERC/DRC, Gerbers, transient front-end, selected shunt or power-stage rating.
- C6-to-C3 UART transmitter is not implemented; PR #9 remains draft and its branch needs rebase onto the current audit branch.
- PR #10 remains draft and also needs base alignment. No PR was merged.
