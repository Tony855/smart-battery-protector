"""PostgreSQL connectivity probe using the same TLS policy as application queries."""
from __future__ import annotations

import psycopg

from app.runtime import database_connection


def ping_database() -> bool:
    """Probe PostgreSQL and always release the short-lived connection.

    A psycopg connection context manager commits/rolls back but does not close
    the connection. Health probes are frequent, so leaving it open would exhaust
    the server's connection limit over time.
    """
    connection = None
    try:
        connection = database_connection()
        with connection.cursor() as cursor:
            cursor.execute("SELECT 1 AS alive")
            row = cursor.fetchone()
            return bool(row and row["alive"] == 1)
    except (psycopg.Error, RuntimeError, ValueError):
        return False
    finally:
        if connection is not None:
            try:
                connection.close()
            except psycopg.Error:
                # A failed close must not turn a failed readiness probe into a 500.
                pass
