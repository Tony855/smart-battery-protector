# BLE Security Requirements and Release Gate

Status: requirements only; no production pairing or key architecture is selected.

This document records the minimum security properties required before the ESP32-C6 or independent ESP32-C3 BLE telemetry service can be used with customer devices. The currently implemented read-only GATT service is development telemetry: nearby BLE clients may read telemetry and diagnostics. Read-only is not equivalent to confidential or authenticated.

## Current exposure

- GATT telemetry is READ/NOTIFY and diagnostics is READ.
- The application payload is not encrypted or authenticated.
- Advertising name and UUIDs are public discovery metadata, not identity or access control.
- CRC, sequence numbers and BLE connection state do not authenticate a peer.
- No customer secrets, claim codes, private identifiers or security credentials may be placed in these characteristics.

## Required security properties before commercial use

1. **Confidentiality:** require an encrypted BLE link before returning telemetry or diagnostics. Notifications must not be enabled or emitted on an unencrypted connection.
2. **Peer authentication:** define an enrollment method that binds an authorized mobile/service identity to one physical device. Pairing success alone must not imply application authorization.
3. **Authorization:** explicitly maintain per-connection authorization state. Every read and subscription must fail closed unless the connection is encrypted and authorized.
4. **MITM resistance:** choose and document an association method appropriate to the physical product and service workflow. Do not treat Just Works as authenticated enrollment.
5. **Bond lifecycle:** specify bond creation, persistence, revocation, replacement, factory reset, lost-phone recovery and service recovery. Avoid a shared fleet-wide bond or static passkey.
6. **Key protection:** define storage protection and provisioning boundaries for bond material. Do not claim NVS encryption until a real encrypted-storage configuration and device validation exist.
7. **Replay and freshness:** if application-level commands are introduced later, require authenticated message integrity, monotonic/freshness controls, expiry and idempotency. BLE link encryption alone is not the command authorization model.
8. **Disconnect safety:** disconnect, bond deletion and radio failure must not alter the local controller safety state or actuator state.
9. **No remote actuation:** current telemetry service remains read-only. Do not add write/control/OTA characteristics as part of this security remediation without a separate safety review.

## Required automated tests

- Unencrypted read is rejected for every protected characteristic.
- Encrypted but un-enrolled peer is rejected.
- Enrolled and authorized peer can read only the permitted characteristics.
- Notification subscription and delivery are rejected before authorization and stop after disconnect/revocation.
- Invalid connection handles and stale authorization state fail closed.
- Bond deletion, reset and re-pairing follow the documented lifecycle.
- Multiple simultaneous peers do not share authorization state.
- BLE disconnect/reconnect cannot request or cause power-stage actuation.
- Host tests cover authorization decisions; target tests verify NimBLE security flags, callbacks and persistent bond behavior.

## Decisions deliberately left open

The following require product/security architecture review and are not selected by this document:

- Whether enrollment uses a physical-presence action, per-device proof, QR/NFC transfer, or a combination.
- Whether the product requires numeric comparison, passkey, out-of-band pairing, or another MITM-resistant association method.
- The identity provider and revocation authority for owners, service technicians and replacement phones.
- Whether BLE bond material is stored in encrypted NVS and the corresponding manufacturing key-injection process.
- Recovery behavior when the owner loses all enrolled devices.

No production key, credential, eFuse, encryption, OTA or hardware setting is changed by recording these requirements.

## Release gate

BLE must remain explicitly marked development-only until the decisions above are approved, implementation and negative tests are complete, target-device evidence is recorded, and a security review signs off. A successful host build or CI run is not evidence of BLE security, RF behavior, or production provisioning.
