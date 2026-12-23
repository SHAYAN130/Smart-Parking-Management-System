"""Flask entry point for the local Smart Parking Management System."""

from __future__ import annotations

import os
import sqlite3
from contextlib import contextmanager
from datetime import datetime, timedelta
from pathlib import Path
from typing import Any, Generator

from flask import Flask, jsonify, render_template, request

from parking_dsa import HistoryRecord, ParkingLot, Vehicle

PROJECT_ROOT = Path(__file__).resolve().parent
DEFAULT_DATABASE = (
    Path("/tmp/smart-parking.db")
    if os.environ.get("VERCEL")
    else PROJECT_ROOT / "parking.db"
)DEFAULT_CAPACITY = 12
FIRST_HOUR_RATE = 50
ADDITIONAL_HOUR_RATE = 30


def connect_database(database_path: Path) -> sqlite3.Connection:
    connection = sqlite3.connect(database_path, timeout=5)
    connection.row_factory = sqlite3.Row
    connection.execute("PRAGMA foreign_keys = ON")
    return connection


@contextmanager
def database_session(
    database_path: Path,
) -> Generator[sqlite3.Connection, None, None]:
    connection = connect_database(database_path)
    try:
        with connection:
            yield connection
    finally:
        connection.close()


def initialize_database(database_path: Path) -> None:
    database_path.parent.mkdir(parents=True, exist_ok=True)
    with database_session(database_path) as connection:
        existing = connection.execute(
            "SELECT name FROM sqlite_master WHERE type = 'table' AND name = 'vehicles'"
        ).fetchone()
        if existing:
            columns = {
                row["name"] for row in connection.execute("PRAGMA table_info(vehicles)")
            }
            if "registration" not in columns:
                legacy = connection.execute(
                    "SELECT name FROM sqlite_master "
                    "WHERE type = 'table' AND name = 'vehicles_legacy'"
                ).fetchone()
                if legacy:
                    raise RuntimeError(
                        "Both an old vehicles table and vehicles_legacy exist. "
                        "Back up parking.db and resolve the previous migration first."
                    )
                connection.execute("ALTER TABLE vehicles RENAME TO vehicles_legacy")

        connection.executescript(
            """
            CREATE TABLE IF NOT EXISTS settings (
                id INTEGER PRIMARY KEY CHECK (id = 1),
                capacity INTEGER NOT NULL CHECK (capacity BETWEEN 1 AND 20),
                first_hour_rate INTEGER NOT NULL CHECK (first_hour_rate >= 0),
                additional_hour_rate INTEGER NOT NULL CHECK (additional_hour_rate >= 0)
            );
            CREATE TABLE IF NOT EXISTS vehicles (
                registration TEXT PRIMARY KEY COLLATE NOCASE,
                owner_name TEXT NOT NULL,
                vehicle_type TEXT NOT NULL,
                slot_number INTEGER NOT NULL UNIQUE,
                entry_time TEXT NOT NULL
            );
            CREATE TABLE IF NOT EXISTS waiting_queue (
                position INTEGER PRIMARY KEY,
                registration TEXT NOT NULL UNIQUE COLLATE NOCASE,
                owner_name TEXT NOT NULL,
                vehicle_type TEXT NOT NULL,
                queued_at TEXT NOT NULL
            );
            CREATE TABLE IF NOT EXISTS parking_slots (
                slot_number INTEGER PRIMARY KEY,
                occupied INTEGER NOT NULL CHECK (occupied IN (0, 1)),
                registration TEXT
            );
            CREATE TABLE IF NOT EXISTS parking_history (
                id INTEGER PRIMARY KEY,
                registration TEXT NOT NULL,
                owner_name TEXT NOT NULL,
                vehicle_type TEXT NOT NULL,
                slot_number INTEGER NOT NULL,
                entry_time TEXT NOT NULL,
                exit_time TEXT NOT NULL,
                duration_minutes INTEGER NOT NULL,
                fee INTEGER NOT NULL
            );
            """
        )
        connection.execute(
            "INSERT OR IGNORE INTO settings "
            "(id, capacity, first_hour_rate, additional_hour_rate) VALUES (1, ?, ?, ?)",
            (DEFAULT_CAPACITY, FIRST_HOUR_RATE, ADDITIONAL_HOUR_RATE),
        )

        legacy_table = connection.execute(
            "SELECT name FROM sqlite_master "
            "WHERE type = 'table' AND name = 'vehicles_legacy'"
        ).fetchone()
        if legacy_table:
            legacy_columns = {
                row["name"]
                for row in connection.execute("PRAGMA table_info(vehicles_legacy)")
            }
            if {"reg", "vehicle_type", "slot"}.issubset(legacy_columns):
                legacy_rows = connection.execute(
                    "SELECT reg, vehicle_type, slot FROM vehicles_legacy"
                ).fetchall()
                now = datetime.now().replace(microsecond=0)
                for row in legacy_rows:
                    try:
                        slot_number = int(str(row["slot"]).lstrip("Pp"))
                    except (TypeError, ValueError):
                        continue
                    if not 1 <= slot_number <= 20 or not row["reg"]:
                        continue
                    connection.execute(
                        "INSERT OR IGNORE INTO vehicles "
                        "(registration, owner_name, vehicle_type, slot_number, entry_time) "
                        "VALUES (?, ?, ?, ?, ?)",
                        (
                            str(row["reg"]).strip().upper(),
                            "Migrated owner",
                            str(row["vehicle_type"] or "Car"),
                            slot_number,
                            (now - timedelta(minutes=45)).isoformat(timespec="seconds"),
                        ),
                    )

        settings = connection.execute(
            "SELECT capacity FROM settings WHERE id = 1"
        ).fetchone()
        migrated_highest_slot = connection.execute(
            "SELECT COALESCE(MAX(slot_number), 0) AS highest FROM vehicles"
        ).fetchone()["highest"]
        if migrated_highest_slot > settings["capacity"]:
            connection.execute(
                "UPDATE settings SET capacity = ? WHERE id = 1",
                (min(20, migrated_highest_slot),),
            )

        connection.execute("DELETE FROM parking_slots")
        active = {
            row["slot_number"]: row["registration"]
            for row in connection.execute(
                "SELECT slot_number, registration FROM vehicles"
            )
        }
        capacity = connection.execute(
            "SELECT capacity FROM settings WHERE id = 1"
        ).fetchone()["capacity"]
        connection.executemany(
            "INSERT INTO parking_slots(slot_number, occupied, registration) "
            "VALUES (?, ?, ?)",
            [
                (number, int(number in active), active.get(number))
                for number in range(1, capacity + 1)
            ],
        )


def seed_sample_data(database_path: Path) -> None:
    now = datetime.now().replace(microsecond=0)
    samples = [
        ("SP-4821", "Aarav Sharma", "Car", 1, now - timedelta(minutes=38)),
        ("SP-7310", "Maya Patel", "Motorcycle", 2, now - timedelta(minutes=75)),
        ("DL-9084", "Kabir Mehta", "Car", 3, now - timedelta(minutes=155)),
        ("MH-2468", "Anaya Rao", "Motorcycle", 4, now - timedelta(minutes=24)),
    ]
    history = [
        ("KA-1162", "Ishaan Das", "Car", 5, now - timedelta(hours=5, minutes=10),
         now - timedelta(hours=3, minutes=45), 80),
        ("GJ-6509", "Diya Sen", "Motorcycle", 6, now - timedelta(days=1, hours=2),
         now - timedelta(days=1, minutes=25), 80),
        ("TN-3771", "Reyansh Shah", "Car", 7, now - timedelta(days=2, hours=4),
         now - timedelta(days=2, hours=1, minutes=30), 110),
    ]
    with database_session(database_path) as connection:
        active_count = connection.execute("SELECT COUNT(*) FROM vehicles").fetchone()[0]
        history_count = connection.execute(
            "SELECT COUNT(*) FROM parking_history"
        ).fetchone()[0]
        queue_count = connection.execute("SELECT COUNT(*) FROM waiting_queue").fetchone()[0]
        if active_count or history_count or queue_count:
            return

        connection.executemany(
            "INSERT INTO vehicles "
            "(registration, owner_name, vehicle_type, slot_number, entry_time) "
            "VALUES (?, ?, ?, ?, ?)",
            [
                (reg, owner, kind, slot, entered.isoformat(timespec="seconds"))
                for reg, owner, kind, slot, entered in samples
            ],
        )
        connection.executemany(
            "INSERT INTO parking_history "
            "(id, registration, owner_name, vehicle_type, slot_number, entry_time, "
            "exit_time, duration_minutes, fee) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
            [
                (
                    index,
                    reg,
                    owner,
                    kind,
                    slot,
                    entered.isoformat(timespec="seconds"),
                    exited.isoformat(timespec="seconds"),
                    int((exited - entered).total_seconds() // 60),
                    fee,
                )
                for index, (reg, owner, kind, slot, entered, exited, fee) in enumerate(
                    history, start=1
                )
            ],
        )
        capacity = connection.execute(
            "SELECT capacity FROM settings WHERE id = 1"
        ).fetchone()[0]
        active_by_slot = {sample[3]: sample[0] for sample in samples}
        connection.execute("DELETE FROM parking_slots")
        connection.executemany(
            "INSERT INTO parking_slots(slot_number, occupied, registration) "
            "VALUES (?, ?, ?)",
            [
                (number, int(number in active_by_slot), active_by_slot.get(number))
                for number in range(1, capacity + 1)
            ],
        )


def load_parking_lot(database_path: Path) -> ParkingLot:
    with database_session(database_path) as connection:
        settings = connection.execute(
            "SELECT capacity, first_hour_rate, additional_hour_rate "
            "FROM settings WHERE id = 1"
        ).fetchone()
        lot = ParkingLot(
            capacity=settings["capacity"],
            first_hour_rate=settings["first_hour_rate"],
            additional_hour_rate=settings["additional_hour_rate"],
        )
        for row in connection.execute(
            "SELECT registration, owner_name, vehicle_type, slot_number, entry_time "
            "FROM vehicles ORDER BY slot_number"
        ):
            vehicle = Vehicle(
                row["registration"],
                row["owner_name"],
                row["vehicle_type"],
                datetime.fromisoformat(row["entry_time"]),
            )
            if not lot.restore_vehicle(vehicle, row["slot_number"]):
                raise RuntimeError(
                    f"Could not restore parked vehicle {row['registration']}."
                )

        for row in connection.execute(
            "SELECT registration, owner_name, vehicle_type, queued_at "
            "FROM waiting_queue ORDER BY position"
        ):
            vehicle = Vehicle(
                row["registration"],
                row["owner_name"],
                row["vehicle_type"],
                queued_at=datetime.fromisoformat(row["queued_at"]),
            )
            if not lot.restore_waiting_vehicle(vehicle):
                raise RuntimeError(
                    f"Could not restore waiting vehicle {row['registration']}."
                )

        for row in connection.execute(
            "SELECT id, registration, owner_name, vehicle_type, slot_number, entry_time, "
            "exit_time, duration_minutes, fee FROM parking_history ORDER BY id"
        ):
            record = HistoryRecord(
                row["id"],
                row["registration"],
                row["owner_name"],
                row["vehicle_type"],
                row["slot_number"],
                datetime.fromisoformat(row["entry_time"]),
                datetime.fromisoformat(row["exit_time"]),
                row["duration_minutes"],
                row["fee"],
            )
            lot.restore_history(record)
    return lot


def save_parking_lot(database_path: Path, lot: ParkingLot) -> None:
    with database_session(database_path) as connection:
        connection.execute("BEGIN")
        connection.execute("DELETE FROM vehicles")
        connection.execute("DELETE FROM waiting_queue")
        connection.execute("DELETE FROM parking_slots")
        connection.executemany(
            "INSERT INTO vehicles "
            "(registration, owner_name, vehicle_type, slot_number, entry_time) "
            "VALUES (?, ?, ?, ?, ?)",
            [
                (
                    vehicle.registration,
                    vehicle.owner_name,
                    vehicle.vehicle_type,
                    vehicle.slot_number,
                    vehicle.entry_time.isoformat(timespec="seconds"),
                )
                for vehicle in lot.parked_vehicles()
            ],
        )
        connection.executemany(
            "INSERT INTO waiting_queue "
            "(position, registration, owner_name, vehicle_type, queued_at) "
            "VALUES (?, ?, ?, ?, ?)",
            [
                (
                    index,
                    vehicle.registration,
                    vehicle.owner_name,
                    vehicle.vehicle_type,
                    vehicle.queued_at.isoformat(timespec="seconds"),
                )
                for index, vehicle in enumerate(lot.waiting_vehicles(), start=1)
            ],
        )
        connection.executemany(
            "INSERT INTO parking_slots(slot_number, occupied, registration) "
            "VALUES (?, ?, ?)",
            [
                (slot_number, int(registration is not None), registration)
                for slot_number, registration in lot.slot_states()
            ],
        )
        connection.execute("DELETE FROM parking_history")
        connection.executemany(
            "INSERT INTO parking_history "
            "(id, registration, owner_name, vehicle_type, slot_number, entry_time, "
            "exit_time, duration_minutes, fee) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
            [
                (
                    record.record_id,
                    record.registration,
                    record.owner_name,
                    record.vehicle_type,
                    record.slot_number,
                    record.entry_time.isoformat(timespec="seconds"),
                    record.exit_time.isoformat(timespec="seconds"),
                    record.duration_minutes,
                    record.fee,
                )
                for record in reversed(lot.history_records())
            ],
        )
        connection.execute(
            "UPDATE settings SET capacity = ?, first_hour_rate = ?, "
            "additional_hour_rate = ? WHERE id = 1",
            (lot.capacity, lot.first_hour_rate, lot.additional_hour_rate),
        )


def make_state(lot: ParkingLot) -> dict[str, Any]:
    vehicles = lot.parked_vehicles()
    waiting = lot.waiting_vehicles()
    history = lot.history_records()
    return {
        "capacity": lot.capacity,
        "occupied": len(vehicles),
        "available": lot.capacity - len(vehicles),
        "waiting_count": len(waiting),
        "revenue": sum(record.fee for record in history),
        "first_hour_rate": lot.first_hour_rate,
        "additional_hour_rate": lot.additional_hour_rate,
        "slots": [
            {
                "number": slot_number,
                "occupied": registration is not None,
                "registration": registration,
            }
            for slot_number, registration in lot.slot_states()
        ],
        "vehicles": [vehicle.to_dict() for vehicle in vehicles],
        "waiting": [
            {**vehicle.to_dict(), "position": position}
            for position, vehicle in enumerate(waiting, start=1)
        ],
        "history": [record.to_dict() for record in history],
    }


def create_app(
    database_path: str | Path | None = None, *, seed_data: bool = True
) -> Flask:
    app = Flask(__name__)
    app.config["MAX_CONTENT_LENGTH"] = 16 * 1024
    selected_database = Path(
        database_path
        or os.environ.get("SMART_PARKING_DB", str(DEFAULT_DATABASE))
    ).resolve()
    initialize_database(selected_database)
    if seed_data:
        seed_sample_data(selected_database)
    app.config["DATABASE"] = selected_database
    app.extensions["parking_lot"] = load_parking_lot(selected_database)

    def current_lot() -> ParkingLot:
        return app.extensions["parking_lot"]

    def persist() -> None:
        try:
            save_parking_lot(selected_database, current_lot())
        except sqlite3.Error:
            app.extensions["parking_lot"] = load_parking_lot(selected_database)
            raise

    @app.get("/")
    def home():
        return render_template("index.html")

    @app.get("/api/state")
    def api_state():
        return jsonify(make_state(current_lot()))

    @app.get("/api/search")
    def api_search():
        registration = request.args.get("registration", "").strip()
        if not registration:
            return jsonify({"error": "Enter a registration number to search."}), 400
        try:
            vehicle, status = current_lot().search(registration)
        except ValueError as error:
            return jsonify({"error": str(error)}), 400
        if vehicle is None:
            return jsonify({"found": False, "message": "Vehicle not found."})
        vehicle_data = vehicle.to_dict()
        if status == "waiting":
            vehicle_data["position"] = next(
                index
                for index, queued in enumerate(current_lot().waiting_vehicles(), start=1)
                if queued.registration == vehicle.registration
            )
        return jsonify({"found": True, "status": status, "vehicle": vehicle_data})

    @app.post("/api/vehicles")
    def api_add_vehicle():
        data = request.get_json(silent=True) or request.form
        registration = str(data.get("registration", "")).strip()
        owner_name = str(data.get("owner_name", "")).strip()
        vehicle_type = str(data.get("vehicle_type", "")).strip()
        if not registration or not owner_name or not vehicle_type:
            return jsonify(
                {"error": "Registration, owner name, and vehicle type are required."}
            ), 400
        try:
            vehicle, status = current_lot().add_vehicle(
                registration, owner_name, vehicle_type
            )
        except ValueError as error:
            return jsonify({"error": str(error)}), 400
        if vehicle is None:
            return jsonify({"error": status}), 409
        try:
            persist()
        except sqlite3.Error:
            app.logger.exception("Could not save vehicle parking transaction")
            return jsonify({"error": "The parking change could not be saved."}), 500
        response_code = 202 if status == "waiting" else 201
        message = (
            f"{vehicle.registration} added to the waiting queue."
            if status == "waiting"
            else f"{vehicle.registration} parked in space {vehicle.slot_number}."
        )
        return jsonify({"message": message, "status": status, **make_state(current_lot())}), (
            response_code
        )

    @app.post("/api/vehicles/<registration>/exit")
    def api_exit_vehicle(registration: str):
        try:
            receipt = current_lot().exit_vehicle(registration)
        except ValueError as error:
            return jsonify({"error": str(error)}), 404
        try:
            persist()
        except sqlite3.Error:
            app.logger.exception("Could not save vehicle exit transaction")
            return jsonify({"error": "The exit could not be saved."}), 500
        return jsonify({"message": "Vehicle exit recorded.", "receipt": receipt.to_dict(),
                        **make_state(current_lot())})

    @app.get("/health")
    def health():
        return jsonify({"status": "ok"})

    return app


app = create_app()


if __name__ == "__main__":
    print("Smart Parking is running at http://127.0.0.1:5000")
    app.run(host="127.0.0.1", port=5000, debug=False, threaded=False)
