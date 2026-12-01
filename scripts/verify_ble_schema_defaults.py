#!/usr/bin/env python3
"""Validate BLE wire defaults, read-only permissions and published v1 contracts."""
from __future__ import annotations

import ast
import json
import re
from pathlib import Path

SOURCE = Path("firmware/esp-idf/main/ble_service.c")
CLASS_HEADER = Path("firmware/core/include/sbp_voltage_class.h")
DOC = Path("protocol/BLE_PROTOCOL.md")
TELEMETRY_DOC = Path("docs/BLE_TELEMETRY.md")
MODULE_SOURCE = Path("firmware/ble-module/main/ble_service.c")
MODULE_FRAME = Path("firmware/ble-module/main/sbp_uart_frame.c")
MODULE_APP = Path("firmware/ble-module/main/app_main.c")
MODULE_DOC = Path("firmware/ble-module/README.md")
MODULE_SDKCONFIG = Path("firmware/ble-module/sdkconfig.defaults")


def extract_initial_json(name: str) -> dict:
    line = next((item for item in SOURCE.read_text(encoding="utf-8").splitlines()
                 if item.startswith(f"static char {name}[")), None)
    if line is None:
        raise SystemExit(f"{name}: initial JSON declaration not found")
    capacity = int(line.split("[", 1)[1].split("]", 1)[0])
    encoded = line.split("= ", 1)[1].rstrip(";")
    payload = json.loads(ast.literal_eval(encoded))
    if len(encoded) - 2 >= capacity:
        raise SystemExit(f"{name}: default JSON exceeds its C buffer")
    return payload


telemetry = extract_initial_json("telemetry_json")
telemetry_keys = {"v", "n", "bv", "vv", "ba", "av", "tc", "tv", "e", "s", "vc", "pe"}
assert set(telemetry) == telemetry_keys
assert telemetry == {
    "v": 1, "n": 0, "bv": None, "vv": False, "ba": None, "av": False,
    "tc": None, "tv": False, "e": 0, "s": 0, "vc": 0, "pe": False,
}

diagnostics = extract_initial_json("diagnostics_json")
diagnostics_keys = {"v", "rr", "nv", "sn", "mo", "rf", "cg"}
assert set(diagnostics) == diagnostics_keys
assert diagnostics == {"v": 1, "rr": 0, "nv": 0, "sn": 0, "mo": 0, "rf": 19, "cg": 0}

source = SOURCE.read_text(encoding="utf-8")
assert ".flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY" in source
assert ".flags = BLE_GATT_CHR_F_READ," in source
assert "BLE_GATT_CHR_F_WRITE" not in source

doc = DOC.read_text(encoding="utf-8")
telemetry_doc = TELEMETRY_DOC.read_text(encoding="utf-8")
for mapping in (
    "bv | battery voltage", "vv | voltage validity",
    "ba | battery current", "av | current validity",
    "tc | temperature", "tv | temperature validity",
    "e | engine state", "s | controller state",
    "vc | system voltage class", "pe | protection enabled",
    "rr | reset reason", "nv | NVS state",
    "sn | sensor state", "mo | mode;",
    "rf | reason bitmask", "cg | stored config generation",
):
    assert mapping in doc, f"BLE contract documentation missing: {mapping}"
for key in telemetry_keys | diagnostics_keys:
    assert key in doc, f"BLE contract documentation missing key: {key}"

# Keep the wire enum values aligned with the C enum and both client-facing documents.
class_header = CLASS_HEADER.read_text(encoding="utf-8")
enum_values = re.search(
    r"SBP_VOLTAGE_UNKNOWN\s*=\s*0,\s*"
    r"SBP_VOLTAGE_12V\s*=\s*12,\s*"
    r"SBP_VOLTAGE_24V\s*=\s*24",
    class_header,
)
assert enum_values is not None, "C voltage-class enum values changed; review BLE contract"
voltage_mapping = "0 UNKNOWN, 12 12V, 24 24V"
assert voltage_mapping in doc, "BLE protocol voltage-class values differ from C enum"
assert voltage_mapping in telemetry_doc, "BLE telemetry guide voltage-class values differ from C enum"
assert '"vc": 12' in telemetry_doc, "BLE telemetry example must use the 12V enum value"

for name in ("service_uuid", "telemetry_uuid", "diagnostics_uuid"):
    match = re.search(rf"{name} =\s*BLE_UUID128_INIT\(([^)]*)\)", source, re.S)
    assert match is not None, f"BLE UUID missing in source: {name}"
    values = re.findall(r"0x[0-9a-fA-F]{2}", match.group(1))
    assert len(values) == 16, f"Invalid UUID byte count: {name}"
    wire_uuid = " ".join(value[2:].upper() for value in values)
    assert wire_uuid in doc, f"UUID not documented: {name}"

assert "not encrypted or authenticated" in doc
assert "READ/NOTIFY only" in doc

# Independent BLE module: encrypted read/notify only, bounded MTU and stale-data clearing.
module_source = MODULE_SOURCE.read_text(encoding="utf-8")
module_app = MODULE_APP.read_text(encoding="utf-8")
module_frame = MODULE_FRAME.read_text(encoding="utf-8")
module_doc = MODULE_DOC.read_text(encoding="utf-8")
module_sdkconfig = MODULE_SDKCONFIG.read_text(encoding="utf-8")
assert "BLE_GATT_CHR_F_READ_ENC" in module_source
assert "BLE_GATT_CHR_F_WRITE" not in module_source
assert "ble_hs_cfg.sm_sc = 1;" in module_source
assert "CONFIG_BT_NIMBLE_SM_SC=y" in module_sdkconfig
assert "CONFIG_BT_NIMBLE_NVS_PERSIST=y" in module_sdkconfig
assert "ble_hs_cfg.sm_mitm = 0;" in module_source
assert "ble_hs_cfg.store_status_cb = ble_store_util_status_rr;" in module_source
assert "ble_store_config_init();" in module_source
assert "ble_att_mtu(conn_handle)" in module_source
assert "value_length + 3U" in module_source
assert "SBP_BLE_TELEMETRY_EMPTY_JSON" in module_source
assert "bool sbp_ble_module_publish" in module_source
assert "sbp_ble_module_clear_telemetry" in module_source
assert "sbp_uart_sequence_is_newer" in module_frame
assert "sbp_uart_sequence_is_newer(sequence, last_sequence)" in module_app
assert "sbp_uart_partial_frame_expired" in module_frame
assert "sbp_uart_partial_frame_expired(" in module_app
assert "uart_rx_seen" in module_app
assert "pdMS_TO_TICKS(2000U)" in module_app
assert "sbp_ble_module_clear_telemetry();" in module_app
assert "negotiated ATT MTU of at least 123 bytes" in module_doc
assert "does not yet transmit this UART protocol" in module_doc
assert "tick zero is still expired correctly" in module_doc
print("BLE telemetry/diagnostics contracts, independent module security, MTU guard and stale-data handling validated")
