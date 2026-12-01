-- Widen the software telemetry current envelope to match the firmware's 2 kA limit.
-- Existing rows are already within the old ±1000 A check, so no data rewrite is required.
ALTER TABLE device_telemetry
  DROP CONSTRAINT IF EXISTS device_telemetry_battery_current_a_check;

ALTER TABLE device_telemetry
  ADD CONSTRAINT device_telemetry_battery_current_a_check
  CHECK (battery_current_a IS NULL OR battery_current_a BETWEEN -2000 AND 2000)
  NOT VALID;

ALTER TABLE device_telemetry
  VALIDATE CONSTRAINT device_telemetry_battery_current_a_check;
