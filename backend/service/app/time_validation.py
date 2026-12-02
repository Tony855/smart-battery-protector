"""Shared timestamp sanity checks for signed device telemetry and events."""

from __future__ import annotations

from datetime import datetime, timedelta, timezone

MAX_DEVICE_TIMESTAMP_FUTURE_SKEW_SECONDS = 300


def validate_device_timestamp(
    value: datetime, *, now: datetime | None = None
) -> datetime:
    """Allow buffered past data but reject device clocks more than 5 minutes ahead."""
    if value.tzinfo is None:
        return value
    current = now or datetime.now(timezone.utc)
    if current.tzinfo is None:
        raise ValueError("validation_clock_must_be_timezone_aware")
    if value.astimezone(timezone.utc) > (
        current.astimezone(timezone.utc)
        + timedelta(seconds=MAX_DEVICE_TIMESTAMP_FUTURE_SKEW_SECONDS)
    ):
        raise ValueError("device_timestamp_too_far_in_future")
    return value
