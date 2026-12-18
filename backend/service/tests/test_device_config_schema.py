"""Safety invariants in the device configuration contract."""
import json
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[3]


def test_device_config_requires_engine_signal_interlock():
    schema = json.loads(
        (REPO_ROOT / "protocol/device-config.schema.json").read_text(encoding="utf-8")
    )
    protection = schema["properties"]["protection"]
    assert "engineSignalRequired" in protection["required"]
    assert protection["properties"]["engineSignalRequired"]["const"] is True
