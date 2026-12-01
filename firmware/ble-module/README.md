# Independent BLE module firmware (reference target: ESP32-C3)

This is a separate ESP-IDF application, independent from the ESP32-C6 protection controller. ESP32-C3 is a provisional reference target for a BLE-only module; the exact module, antenna, UART pins, power supply and PCB must be frozen by the hardware design before production.

## Responsibilities and safety boundary

- Own BLE advertising, encrypted GATT telemetry read/notify and controller-link monitoring.
- Receive telemetry only over UART; this firmware has no relay, contactor, MOSFET-gate or protection-policy output. The ESP32-C6 application does not yet transmit this UART protocol, so the two firmware images are not an end-to-end working pair.
- No BLE write/control/configuration/OTA characteristic is implemented.
- BLE bonding uses LE Secure Connections Just Works for link encryption. It does **not** authenticate the peer against MITM; production deployment requires an approved device-identity and out-of-band provisioning design.
- A disconnected or rebooted BLE module must not affect local controller protection behavior.

## Build

Use the same ESP-IDF 5.4.x toolchain as the controller:

```sh
cd firmware/ble-module
idf.py set-target esp32c3
idf.py build
```

The UART defaults are provisional: 115200 8N1, TX GPIO4, RX GPIO5. Configure them only after the module PCB pinout and controller isolation/voltage levels are reviewed.

## Controller-to-module UART frame v1

All multi-byte integers are little-endian. Frame layout:

| Offset | Size | Field |
|---|---:|---|
| 0 | 2 | Sync: A5 5A |
| 2 | 1 | Version: 1 |
| 3 | 1 | Type: 1 = telemetry JSON |
| 4 | 2 | Sequence |
| 6 | 2 | Payload length, 0–256 |
| 8 | N | UTF-8 JSON payload (existing LiveTelemetry v1 schema) |
| 8+N | 2 | CRC-16/CCITT-FALSE over bytes 2 through 7+N |

The decoder rejects unsupported versions, oversized payloads and CRC failures and scans forward after a malformed length/CRC so a later valid frame is not swallowed. Unknown frame types are ignored. The receiver rejects duplicate and out-of-order 16-bit sequence values (modulo wrap); sequence tracking resets after the 2-second telemetry timeout. Partial UART frames are discarded after 500 ms without additional bytes. The timeout uses an explicit receive-seen flag and wrap-safe unsigned tick arithmetic, so a first byte received at FreeRTOS tick zero is still expired correctly. The framing layer accepts up to 256 bytes, but this GATT JSON implementation accepts only 1–120-byte payloads; larger telemetry frames are rejected. After 2 seconds without a valid telemetry frame, the module replaces the last reading with the v1 invalid sentinel (null sensor values and all validity flags false) and notifies eligible clients. The bridge accepts telemetry only; the BLE module never sends actuator or protection commands to the controller.

## BLE GATT

- Device name: SBP-BLE (not a unique identity)
- Service UUID: 9a701101-629b-4d83-9a2c-112233445566
- Telemetry UUID: 9a701102-629b-4d83-9a2c-112233445566
- Read requires link encryption; notifications are emitted only after the connection is confirmed encrypted. No write property exists.
- Preferred ATT MTU is 128 bytes. A full 120-byte JSON notification requires a negotiated ATT MTU of at least 123 bytes (value length + 3-byte ATT header); smaller MTUs suppress the notification rather than sending truncated JSON. Clients must negotiate the required MTU. NimBLE handles long-read offsets for characteristic reads.

This is an initial firmware implementation, not a production-ready secure pairing system. Pairing is Just Works without MITM identity authentication, and NVS encryption is not enabled, so stored bond keys are not protected at rest. Device identity, secure enrollment and protected key storage are release blockers. No physical board, RF coexistence, antenna, EMC, vehicle transient, HIL or production provisioning test has been performed.
