# Implementation Batch 49 — independent BLE module firmware

Date: 2026-12-01

## Scope

Introduce a separate ESP-IDF application for a BLE-only module, provisionally targeting ESP32-C3. Keep the existing ESP32-C6 controller firmware and its protection state machine independent.

## Delivered in this batch

- New `firmware/ble-module/` ESP-IDF project and independent NimBLE GATT service.
- UART v1 telemetry framing with SOF, version, type, sequence, bounded payload and CRC-16/CCITT-FALSE decoder.
- Read/Notify telemetry bridge; encrypted GATT access and bonding are configured.
- No GATT write, relay/contactor command, configuration write or OTA path exists.
- Module has no protection decision logic or physical actuator output.
- Reference build instructions, UART frame contract, UUIDs and security limitations documented.

## CI validation on the exact feature head

- Firmware workflow run 46562086244 passed on `a987994cd41edb9960530b0999f2f7fd27a60c47`.
- Portable UART framing tests: 1/1 passed.
- Portable controller core tests: 6/6 passed.
- ESP-IDF 5.4 builds completed for both ESP32-C6 controller and ESP32-C3 BLE module.
- C6 artifact ID 15445633750: ZIP 421,997 bytes, SHA-256 `f4868f2b0ae9ed65fae9500bdc8d6fdc553011472d75a679edf826a7a0a69049`; application image 670,560 bytes in a 1,900,544-byte OTA slot (35.3%).
- C3 artifact ID 15446471295: ZIP 344,074 bytes, SHA-256 `2bfbacf93f9d9b596a4e32b084114eb95dbdf5bf6cb4f5212281ea0ac3682b8`; application image 570,112 bytes.
- Backend workflow run 46562086266 also completed successfully. Artifacts were inspected; the images are unencrypted engineering builds and were not flashed or released.

## Remaining unverified

- ESP32-C3 module selection, flash capacity, pin mapping, voltage levels, isolation, power supply, antenna and PCB layout are provisional.
- The ESP32-C6 application does not yet transmit the UART v1 protocol; the two firmware images are not an end-to-end working pair.
- Just Works pairing encrypts the BLE link but does not provide MITM authentication. NVS encryption, production device identity, secure enrollment and pairing UX remain open.
- No physical module, RF, HIL, EMC, vehicle, thermal or manufacturing test has been run.

## Safety boundary

The module is a telemetry transport endpoint only. The ESP32-C6 controller remains the sole owner of sensing and protection policy. Loss of the BLE module or phone connection must not change controller behavior. Do not connect an unvalidated prototype to a road vehicle.
