# ESP-IDF application — ESP32-C6

This is the ESP-IDF application shell for the SBP controller. Target: ESP32-C6. Tested build environment is intended to be ESP-IDF v5.4.x; hardware bring-up is not yet complete.

## Build
```sh
cd firmware/esp-idf
idf.py set-target esp32c6
idf.py build
```

## Current behavior
- I2C master on GPIO6 (SDA) and GPIO7 (SCL), shared with the remote J8 TMP117 probe.
- INA228 at 0x40 for bus voltage and external shunt voltage.
- Remote TMP117 probe on J8 at 0x48 for temperature; mount it at the battery case or selected thermal point.
- Engine-state interface uses two isolated logic inputs: ENGINE_VALID (GPIO21) and ENGINE_RUNNING (GPIO20). If VALID is low, engine state is UNKNOWN.
- Actuator feedback uses GPIO18 for state and GPIO19 for validity; validity low/open-wire means UNKNOWN.
- GPIO14 is reserved for a future external actuator interface and is never driven by this firmware build.
- `CONFIG_SBP_PROTECTION_ENABLE=y` is rejected at compile time; this application cannot leave monitor-only mode until the actuator hardware and independent safety chain pass the release gates.
- BLE GATT exposes versioned compact JSON telemetry (protocol v1) with per-sensor validity flags, a sample sequence, engine/controller state and 12V/24V classification.
- A separate boot-diagnostics characteristic exposes reset reason, NVS load state, detailed I2C/INA228/TMP117 initialization failure categories, monitor-only reason flags and configuration generation. It is READ only; see `docs/BLE_TELEMETRY.md`.
- BLE advertises as SBP-CTRL; telemetry is READ/NOTIFY and boot diagnostics is READ only. No remote command, configuration-write or OTA characteristic exists.
- NVS configuration persistence uses two alternating slots (`record_a` / `record_b`) with CRC validation, generation ordering, commit read-back, and a read-only fallback to legacy `record_v1`; see `COMMISSIONING.md`.
- See `docs/BLE_TELEMETRY.md` for UUIDs, field mappings, enum values and client behavior.

## Critical commissioning requirements
1. Select and characterize the external Kelvin shunt; leave CONFIG_SBP_SHUNT_MICRO_OHM=0 until the exact part and layout are approved. Current is considered invalid while this is zero.
2. Implement and validate the automotive protected power supply and isolated IGN/feedback input circuits before connecting vehicle signals.
3. Configure calibrated protection thresholds only after battery chemistry, capacity, vehicle envelope and thermal testing are known.
4. Keep actuator output disabled. No contactor/MOSFET gate driver or high-current path is implemented by this board.
5. INA228 CONFIG.ADCRANGE must read back as 0 (±163.84 mV; 312.5 nV/LSB); ADC_CONFIG must read back as 0xFB68 before current data is accepted.

This app is an engineering bring-up shell, not road-vehicle firmware.
