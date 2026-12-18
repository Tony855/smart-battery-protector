import psycopg

import app.db as db


class FakeCursor:
    def __init__(self, row=None, error=None):
        self.row = row
        self.error = error
        self.closed = False

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc, traceback):
        self.closed = True
        return False

    def execute(self, query):
        assert query == "SELECT 1 AS alive"
        if self.error:
            raise self.error

    def fetchone(self):
        return self.row


class FakeConnection:
    def __init__(self, cursor):
        self.fake_cursor = cursor
        self.closed = False

    def cursor(self):
        return self.fake_cursor

    def close(self):
        self.closed = True


def test_ping_database_closes_connection_after_success(monkeypatch):
    cursor = FakeCursor(row={"alive": 1})
    connection = FakeConnection(cursor)
    monkeypatch.setattr(db, "database_connection", lambda: connection)

    assert db.ping_database() is True
    assert cursor.closed is True
    assert connection.closed is True


def test_ping_database_closes_connection_after_query_failure(monkeypatch):
    cursor = FakeCursor(error=psycopg.OperationalError("connection lost"))
    connection = FakeConnection(cursor)
    monkeypatch.setattr(db, "database_connection", lambda: connection)

    assert db.ping_database() is False
    assert cursor.closed is True
    assert connection.closed is True


def test_ping_database_fails_closed_when_connection_factory_fails(monkeypatch):
    def fail_connection():
        raise RuntimeError("database_configuration_missing")

    monkeypatch.setattr(db, "database_connection", fail_connection)
    assert db.ping_database() is False
