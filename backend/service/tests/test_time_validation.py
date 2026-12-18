from datetime import datetime, timedelta, timezone

import pytest

from app.time_validation import (
    MAX_DEVICE_TIMESTAMP_FUTURE_SKEW_SECONDS,
    validate_device_timestamp,
)


def test_device_timestamp_allows_past_and_five_minute_clock_skew():
    now = datetime(2026, 12, 2, 1, 0, tzinfo=timezone.utc)
    assert MAX_DEVICE_TIMESTAMP_FUTURE_SKEW_SECONDS == 300
    assert validate_device_timestamp(now - timedelta(days=1), now=now) == now - timedelta(days=1)
    assert validate_device_timestamp(now + timedelta(minutes=5), now=now) == now + timedelta(minutes=5)


def test_device_timestamp_rejects_more_than_five_minutes_in_future():
    now = datetime(2026, 12, 2, 1, 0, tzinfo=timezone.utc)
    with pytest.raises(ValueError, match="device_timestamp_too_far_in_future"):
        validate_device_timestamp(now + timedelta(minutes=5, seconds=1), now=now)


def test_device_timestamp_requires_aware_validation_clock():
    now = datetime(2026, 12, 2, 1, 0)
    with pytest.raises(ValueError, match="validation_clock_must_be_timezone_aware"):
        validate_device_timestamp(now, now=now)
