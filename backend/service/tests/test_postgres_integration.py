"""Live PostgreSQL migration/schema integration test (enabled in CI)."""
import os
from datetime import datetime, timezone
from decimal import Decimal
from pathlib import Path
from uuid import uuid4

import psycopg
import pytest
from psycopg import sql
from psycopg.rows import dict_row
from fastapi import HTTPException

from app.account import _require_device_role
from app.device_data import _authorized_device
from app.migrate import apply_migrations


@pytest.mark.skipif(not os.getenv("SBP_TEST_DATABASE_URL"), reason="PostgreSQL integration DSN not configured")
def test_all_postgresql_migrations_apply_and_telemetry_units_are_correct():
    dsn = os.environ["SBP_TEST_DATABASE_URL"]
    schema = "sbp_test_" + uuid4().hex
    migrations = Path(__file__).resolve().parents[2] / "db" / "postgresql" / "migrations"
    with psycopg.connect(dsn) as connection:
        connection.execute(sql.SQL("CREATE SCHEMA {}").format(sql.Identifier(schema)))
        connection.execute(sql.SQL("SET search_path TO {}").format(sql.Identifier(schema)))
        try:
            applied = apply_migrations(connection, migrations)
            assert applied == [
                "001_initial_schema.sql",
                "002_device_credentials.sql",
                "003_device_ed25519_public_keys.sql",
                "004_device_claim_codes.sql",
                "005_device_telemetry.sql",
                "006_device_presence.sql",
                "007_system_voltage_class.sql",
                "008_align_tmp117_temperature_range.sql",
                "009_unique_active_device_bindings.sql",
                "010_expand_battery_current_range.sql",
            ]
            rows = connection.execute(
                """
                SELECT column_name, data_type, numeric_precision, numeric_scale
                  FROM information_schema.columns
                 WHERE table_schema=%s AND table_name='device_telemetry'
                """,
                (schema,),
            ).fetchall()
            columns = {row[0]: row[1:] for row in rows}
            assert columns["battery_voltage_v"] == ("numeric", 6, 3)
            assert columns["battery_current_a"] == ("numeric", 9, 3)
            assert columns["temperature_deci_c"][0] == "smallint"
            assert columns["system_voltage_class"][0] == "smallint"
            current_constraint = connection.execute(
                """
                SELECT pg_get_constraintdef(oid), convalidated
                  FROM pg_constraint
                 WHERE conname='device_telemetry_battery_current_a_check'
                   AND conrelid='device_telemetry'::regclass
                """
            ).fetchone()
            assert current_constraint and "-2000" in current_constraint[0] and "2000" in current_constraint[0]
            assert current_constraint[1] is True
            constraint = connection.execute(
                """
                SELECT pg_get_constraintdef(oid), convalidated
                  FROM pg_constraint
                 WHERE conname='device_telemetry_temperature_deci_c_check'
                   AND conrelid='device_telemetry'::regclass
                """
            ).fetchone()
            assert constraint and "-550" in constraint[0] and "1500" in constraint[0]
            assert constraint[1] is False
            index_names = {
                row[0] for row in connection.execute(
                    """
                    SELECT indexname FROM pg_indexes
                     WHERE schemaname=%s AND tablename='device_bindings'
                    """,
                    (schema,),
                ).fetchall()
            }
            assert "uq_device_bindings_active_device_user" in index_names
            assert "uq_device_bindings_active_owner" in index_names
            assert "last_seen_at" in {
                row[0] for row in connection.execute(
                    "SELECT column_name FROM information_schema.columns WHERE table_schema=%s AND table_name='devices'",
                    (schema,),
                ).fetchall()
            }

            connection.execute(
                "INSERT INTO product_models (model_id, family, connectivity, voltage_capability) "
                "VALUES ('ci-model', 'aux', ARRAY['ble']::varchar(16)[], ARRAY['12v']::varchar(8)[])"
            )
            device_id = connection.execute(
                "INSERT INTO devices (serial_number, model_id) VALUES ('CI-SBP-1', 'ci-model') RETURNING id"
            ).fetchone()[0]
            owner_id = connection.execute(
                "INSERT INTO users (auth_subject) VALUES ('ci-owner') RETURNING id"
            ).fetchone()[0]
            other_id = connection.execute(
                "INSERT INTO users (auth_subject) VALUES ('ci-other') RETURNING id"
            ).fetchone()[0]
            connection.execute(
                "INSERT INTO device_bindings (device_id,user_id,role) VALUES (%s,%s,'owner')",
                (device_id, owner_id),
            )

            locked_id = connection.execute(
                "INSERT INTO users (auth_subject,status) VALUES ('ci-locked','locked') RETURNING id"
            ).fetchone()[0]
            deleted_id = connection.execute(
                "INSERT INTO users (auth_subject,status) VALUES ('ci-deleted','deleted') RETURNING id"
            ).fetchone()[0]
            connection.execute(
                "INSERT INTO device_bindings (device_id,user_id,role) VALUES (%s,%s,'viewer'),(%s,%s,'viewer')",
                (device_id, locked_id, device_id, deleted_id),
            )

            # Exercise the real authorization helpers against the migrated PostgreSQL
            # schema, not only mocked SQL-string assertions.
            with connection.cursor(row_factory=dict_row) as auth_cursor:
                assert _authorized_device(auth_cursor, "ci-owner", "CI-SBP-1") == device_id
                assert _require_device_role(
                    auth_cursor, "ci-owner", "CI-SBP-1", ("owner", "admin")
                ) == (device_id, "owner")
                for inactive_subject in ("ci-locked", "ci-deleted"):
                    with pytest.raises(HTTPException) as inactive_error:
                        _authorized_device(auth_cursor, inactive_subject, "CI-SBP-1")
                    assert inactive_error.value.status_code == 404
                    with pytest.raises(HTTPException) as inactive_role_error:
                        _require_device_role(
                            auth_cursor, inactive_subject, "CI-SBP-1", ("owner", "admin")
                        )
                    assert inactive_role_error.value.status_code == 404

            connection.execute("SAVEPOINT duplicate_member")
            with pytest.raises(psycopg.errors.UniqueViolation):
                connection.execute(
                    "INSERT INTO device_bindings (device_id,user_id,role) VALUES (%s,%s,'viewer')",
                    (device_id, owner_id),
                )
            connection.execute("ROLLBACK TO SAVEPOINT duplicate_member")
            connection.execute("RELEASE SAVEPOINT duplicate_member")

            connection.execute("SAVEPOINT duplicate_owner")
            with pytest.raises(psycopg.errors.UniqueViolation):
                connection.execute(
                    "INSERT INTO device_bindings (device_id,user_id,role) VALUES (%s,%s,'owner')",
                    (device_id, other_id),
                )
            connection.execute("ROLLBACK TO SAVEPOINT duplicate_owner")
            connection.execute("RELEASE SAVEPOINT duplicate_owner")

            connection.execute("SAVEPOINT invalid_current")
            with pytest.raises(psycopg.errors.CheckViolation):
                connection.execute(
                    """
                    INSERT INTO device_telemetry
                      (device_id, sample_uuid, observed_at, battery_voltage_v, battery_current_a, state_code)
                    VALUES (%s,%s,%s,%s,%s,%s)
                    """,
                    (device_id, uuid4(), datetime.now(timezone.utc), Decimal("12.800"), Decimal("2000.001"), "normal"),
                )
            connection.execute("ROLLBACK TO SAVEPOINT invalid_current")
            connection.execute("RELEASE SAVEPOINT invalid_current")

            connection.execute("SAVEPOINT invalid_temperature")
            with pytest.raises(psycopg.errors.CheckViolation):
                connection.execute(
                    """
                    INSERT INTO device_telemetry
                      (device_id, sample_uuid, observed_at, battery_voltage_v, temperature_deci_c, state_code)
                    VALUES (%s,%s,%s,%s,%s,%s)
                    """,
                    (device_id, uuid4(), datetime.now(timezone.utc), Decimal("12.800"), 1501, "normal"),
                )
            connection.execute("ROLLBACK TO SAVEPOINT invalid_temperature")
            connection.execute("RELEASE SAVEPOINT invalid_temperature")

            sample_id = uuid4()
            connection.execute(
                """
                INSERT INTO device_telemetry
                  (device_id, sample_uuid, observed_at, battery_voltage_v,
                   battery_current_a, temperature_deci_c, system_voltage_class,
                   state_code, engine_running)
                VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s)
                """,
                (device_id, sample_id, datetime.now(timezone.utc),
                 Decimal("12.800"), Decimal("2000.000"), 253, 12, "normal", "no"),
            )
            stored = connection.execute(
                """
                SELECT sample_uuid, battery_voltage_v, battery_current_a,
                       temperature_deci_c, system_voltage_class
                  FROM device_telemetry
                 WHERE device_id=%s AND sample_uuid=%s
                """,
                (device_id, sample_id),
            ).fetchone()
            assert stored == (sample_id, Decimal("12.800"), Decimal("2000.000"), 253, 12)
        finally:
            connection.execute(sql.SQL("DROP SCHEMA {} CASCADE").format(sql.Identifier(schema)))
