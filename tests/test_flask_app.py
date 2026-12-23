"""Functional tests for the Flask app and its manual DSA structures."""

from __future__ import annotations

import os
import sqlite3
import tempfile
import unittest
from datetime import datetime, timedelta
from pathlib import Path

_test_database_directory = tempfile.TemporaryDirectory(prefix="smart-parking-import-")
os.environ["SMART_PARKING_DB"] = str(
    Path(_test_database_directory.name) / "imported_app.sqlite"
)

from app import create_app  # noqa: E402
from parking_dsa import ParkingLot, Vehicle  # noqa: E402


class ParkingStructuresTests(unittest.TestCase):
    def test_slot_array_and_linked_vehicle_search(self) -> None:
        lot = ParkingLot(capacity=2)
        first, first_status = lot.add_vehicle("ab-1", "Owner One", "Car")
        second, second_status = lot.add_vehicle("AB-2", "Owner Two", "Motorcycle")
        queued, queued_status = lot.add_vehicle("AB-3", "Owner Three", "Car")

        self.assertEqual((first_status, second_status, queued_status),
                         ("parked", "parked", "waiting"))
        self.assertEqual(first.slot_number, 1)
        self.assertEqual(second.slot_number, 2)
        self.assertEqual(lot.search(" ab-1 ")[0].registration, "AB-1")
        self.assertEqual(lot.search("ab-3")[1], "waiting")
        self.assertEqual(queued.slot_number, None)

    def test_linked_queue_promotes_in_first_in_first_out_order(self) -> None:
        lot = ParkingLot(capacity=1)
        lot.add_vehicle("LOT-1", "Parked", "Car")
        lot.add_vehicle("LOT-2", "First", "Motorcycle")
        lot.add_vehicle("LOT-3", "Second", "Car")

        lot.exit_vehicle("LOT-1")
        self.assertEqual(lot.parked_vehicles()[0].registration, "LOT-2")
        self.assertEqual([vehicle.registration for vehicle in lot.waiting_vehicles()],
                         ["LOT-3"])
        lot.exit_vehicle("LOT-2")
        self.assertEqual(lot.parked_vehicles()[0].registration, "LOT-3")

    def test_history_stack_and_hourly_billing(self) -> None:
        lot = ParkingLot(capacity=1, first_hour_rate=50, additional_hour_rate=30)
        entry = datetime.now().replace(microsecond=0) - timedelta(minutes=80)
        vehicle = Vehicle("BILL-1", "Owner", "Car", entry)
        self.assertTrue(lot.restore_vehicle(vehicle, 1))

        receipt = lot.exit_vehicle("BILL-1", entry + timedelta(minutes=80))
        self.assertEqual(receipt.fee, 80)
        self.assertEqual(lot.history_records()[0].registration, "BILL-1")
        self.assertEqual(lot.slots.first_available(), 1)


class FlaskRoutesTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp_directory = tempfile.TemporaryDirectory(prefix="smart-parking-test-")
        self.database_path = Path(self.temp_directory.name) / "parking.sqlite"
        self.app = create_app(self.database_path, seed_data=False)
        self.app.testing = True
        self.client = self.app.test_client()

    def tearDown(self) -> None:
        self.temp_directory.cleanup()

    def test_dashboard_and_seed_data(self) -> None:
        self.app = create_app(self.database_path, seed_data=True)
        self.client = self.app.test_client()
        page = self.client.get("/")
        state = self.client.get("/api/state").get_json()

        self.assertEqual(page.status_code, 200)
        self.assertIn(b"Smart Parking", page.data)
        self.assertEqual(state["capacity"], 12)
        self.assertEqual(state["occupied"], 4)
        self.assertEqual(state["available"], 8)
        self.assertGreaterEqual(len(state["history"]), 1)

    def test_existing_prototype_database_is_migrated_without_losing_vehicles(self) -> None:
        legacy_path = Path(self.temp_directory.name) / "legacy.sqlite"
        connection = sqlite3.connect(legacy_path)
        try:
            connection.execute(
                "CREATE TABLE vehicles "
                "(id INTEGER PRIMARY KEY, reg TEXT UNIQUE, vehicle_type TEXT, slot TEXT)"
            )
            connection.execute(
                "INSERT INTO vehicles(reg, vehicle_type, slot) VALUES (?, ?, ?)",
                ("old-77", "Car", "P7"),
            )
            connection.commit()
        finally:
            connection.close()

        migrated_app = create_app(legacy_path, seed_data=True)
        state = migrated_app.test_client().get("/api/state").get_json()
        self.assertEqual(state["occupied"], 1)
        self.assertEqual(state["vehicles"][0]["registration"], "OLD-77")
        self.assertEqual(state["vehicles"][0]["slot_number"], 7)
        connection = sqlite3.connect(legacy_path)
        try:
            legacy_count = connection.execute(
                "SELECT COUNT(*) FROM vehicles_legacy"
            ).fetchone()[0]
        finally:
            connection.close()
        self.assertEqual(legacy_count, 1)

    def test_park_duplicate_search_and_persistence(self) -> None:
        created = self.client.post(
            "/api/vehicles",
            json={
                "registration": "test-51",
                "owner_name": "Test Owner",
                "vehicle_type": "Car",
            },
        )
        duplicate = self.client.post(
            "/api/vehicles",
            json={
                "registration": "TEST-51",
                "owner_name": "Another Owner",
                "vehicle_type": "Car",
            },
        )
        search = self.client.get("/api/search?registration=test-51")

        self.assertEqual(created.status_code, 201)
        self.assertEqual(duplicate.status_code, 409)
        self.assertEqual(search.get_json()["vehicle"]["registration"], "TEST-51")

        reloaded = create_app(self.database_path, seed_data=False).test_client()
        state = reloaded.get("/api/state").get_json()
        self.assertIn("TEST-51", [vehicle["registration"] for vehicle in state["vehicles"]])

    def test_full_lot_waiting_queue_fee_and_auto_assignment(self) -> None:
        lot = self.app.extensions["parking_lot"]
        now = datetime.now().replace(microsecond=0)
        for number in range(lot.capacity):
            vehicle, status = lot.add_vehicle(
                f"FULL-{number + 1}", f"Owner {number + 1}", "Car"
            )
            if number == 0:
                vehicle.entry_time = now - timedelta(minutes=90)
        waiting = self.client.post(
            "/api/vehicles",
            json={
                "registration": "WAIT-1",
                "owner_name": "Queue Owner",
                "vehicle_type": "Motorcycle",
            },
        )

        self.assertEqual(waiting.status_code, 202)
        self.assertEqual(waiting.get_json()["waiting_count"], 1)
        receipt = self.client.post("/api/vehicles/FULL-1/exit").get_json()
        self.assertEqual(receipt["receipt"]["fee"], 80)
        self.assertEqual(receipt["waiting_count"], 0)
        self.assertIn(
            "WAIT-1",
            [vehicle["registration"] for vehicle in receipt["vehicles"]],
        )
        self.assertEqual(receipt["available"], 0)

    def test_invalid_registration_is_reported(self) -> None:
        response = self.client.post(
            "/api/vehicles",
            json={"registration": "@@@", "owner_name": "Bad", "vehicle_type": "Car"},
        )
        self.assertEqual(response.status_code, 400)
        self.assertIn("registration", response.get_json()["error"].lower())


if __name__ == "__main__":
    unittest.main()
