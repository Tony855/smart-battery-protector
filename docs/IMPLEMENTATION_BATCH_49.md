# Implementation Batch 49 — independent BLE module firmware

Date: 2026-11-30

## Scope

Introduce a separate ESP-IDF application for a BLE-only module, provisionally targeting ESP32-C3. Keep the existing ESP32-C6 controller firmware and its protection state machine independent.

## Delivered in this batch

- New `firmware/ble-module/` ESP-IDF project and independent NimBLE GATT service.
- UART v1 telemetry framing with SOF, version, type, sequence, bounded payload and CRC-16/CCITT-FALSE decoder.
- Read/Notify telemetry bridge; encrypted GATT access and bonding are configured.
- No GATT write, relay/contactor command, configuration write or OTA path exists.
- Module has no protection decision logic or physical actuator output.
- Reference build instructions, UART frame contract, UUIDs and security limitations documented.

## Not yet verified

- This batch still requires CI build and host tests on the exact commit.
- ESP32-C3 selection, pin mapping, voltage levels, isolation, power supply, antenna and PCB layout are provisional.
- Just Works pairing encrypts the BLE link but does not provide MITM authentication. Production device identity, secure enrollment and pairing UX remain open.
- No physical module, RF, HIL, EMC, vehicle, thermal or manufacturing test has been run.

## Safety boundary

The module is a telemetry transport endpoint only. The ESP32-C6 controller remains the sole owner of sensing and protection policy. Loss of the BLE module or phone connection must not change controller behavior. Do not connect an unvalidated prototype to a road vehicle.
