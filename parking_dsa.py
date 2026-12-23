"""Small manual DSA implementations used by the Flask parking application."""

from __future__ import annotations

import math
import re
from dataclasses import dataclass
from datetime import datetime
from typing import Iterator


@dataclass
class Vehicle:
    registration: str
    owner_name: str
    vehicle_type: str
    entry_time: datetime | None = None
    slot_number: int | None = None
    queued_at: datetime | None = None

    def to_dict(self) -> dict[str, object]:
        return {
            "registration": self.registration,
            "owner_name": self.owner_name,
            "vehicle_type": self.vehicle_type,
            "entry_time": self.entry_time.isoformat(timespec="minutes")
            if self.entry_time
            else None,
            "slot_number": self.slot_number,
            "queued_at": self.queued_at.isoformat(timespec="minutes")
            if self.queued_at
            else None,
        }


@dataclass
class HistoryRecord:
    record_id: int
    registration: str
    owner_name: str
    vehicle_type: str
    slot_number: int
    entry_time: datetime
    exit_time: datetime
    duration_minutes: int
    fee: int

    def to_dict(self) -> dict[str, object]:
        return {
            "record_id": self.record_id,
            "registration": self.registration,
            "owner_name": self.owner_name,
            "vehicle_type": self.vehicle_type,
            "slot_number": self.slot_number,
            "entry_time": self.entry_time.isoformat(timespec="minutes"),
            "exit_time": self.exit_time.isoformat(timespec="minutes"),
            "duration_minutes": self.duration_minutes,
            "fee": self.fee,
        }


class ParkingSlotArray:
    """Fixed-size array: index i stores parking space number i + 1."""

    def __init__(self, capacity: int) -> None:
        if not 1 <= capacity <= 20:
            raise ValueError("Parking capacity must be between 1 and 20.")
        self._slots: list[Vehicle | None] = [None] * capacity

    def first_available(self) -> int | None:
        for index, vehicle in enumerate(self._slots):
            if vehicle is None:
                return index + 1
        return None

    def park(self, vehicle: Vehicle, slot_number: int | None = None) -> int:
        selected = slot_number if slot_number is not None else self.first_available()
        if selected is None or not 1 <= selected <= len(self._slots):
            raise ValueError("No valid parking space is available.")
        if self._slots[selected - 1] is not None:
            raise ValueError(f"Parking space {selected} is already occupied.")
        self._slots[selected - 1] = vehicle
        vehicle.slot_number = selected
        return selected

    def release(self, slot_number: int) -> Vehicle:
        if not 1 <= slot_number <= len(self._slots):
            raise ValueError("Parking space does not exist.")
        vehicle = self._slots[slot_number - 1]
        if vehicle is None:
            raise ValueError("Parking space is already available.")
        self._slots[slot_number - 1] = None
        return vehicle

    def get(self, slot_number: int) -> Vehicle | None:
        if not 1 <= slot_number <= len(self._slots):
            return None
        return self._slots[slot_number - 1]

    def states(self) -> list[tuple[int, str | None]]:
        return [
            (index + 1, vehicle.registration if vehicle else None)
            for index, vehicle in enumerate(self._slots)
        ]

    def __len__(self) -> int:
        return len(self._slots)


@dataclass
class _VehicleNode:
    vehicle: Vehicle
    next: _VehicleNode | None = None


class ParkedVehicleLinkedList:
    """Singly linked list for active vehicle records."""

    def __init__(self) -> None:
        self.head: _VehicleNode | None = None
        self._count = 0

    def find(self, registration: str) -> Vehicle | None:
        target = normalize_registration(registration)
        node = self.head
        while node is not None:
            if node.vehicle.registration == target:
                return node.vehicle
            node = node.next
        return None

    def add(self, vehicle: Vehicle) -> None:
        self.head = _VehicleNode(vehicle, self.head)
        self._count += 1

    def remove(self, registration: str) -> Vehicle | None:
        target = normalize_registration(registration)
        previous: _VehicleNode | None = None
        node = self.head
        while node is not None:
            if node.vehicle.registration == target:
                if previous is None:
                    self.head = node.next
                else:
                    previous.next = node.next
                self._count -= 1
                return node.vehicle
            previous, node = node, node.next
        return None

    def __iter__(self) -> Iterator[Vehicle]:
        node = self.head
        while node is not None:
            yield node.vehicle
            node = node.next

    def __len__(self) -> int:
        return self._count


@dataclass
class _QueueNode:
    vehicle: Vehicle
    next: _QueueNode | None = None


class WaitingVehicleQueue:
    """Linked first-in-first-out queue with head and tail pointers."""

    def __init__(self) -> None:
        self.head: _QueueNode | None = None
        self.tail: _QueueNode | None = None
        self._count = 0

    def enqueue(self, vehicle: Vehicle) -> None:
        new_node = _QueueNode(vehicle)
        if self.tail is None:
            self.head = self.tail = new_node
        else:
            self.tail.next = new_node
            self.tail = new_node
        self._count += 1

    def dequeue(self) -> Vehicle | None:
        if self.head is None:
            return None
        first = self.head
        self.head = first.next
        if self.head is None:
            self.tail = None
        self._count -= 1
        return first.vehicle

    def find(self, registration: str) -> Vehicle | None:
        target = normalize_registration(registration)
        node = self.head
        while node is not None:
            if node.vehicle.registration == target:
                return node.vehicle
            node = node.next
        return None

    def __iter__(self) -> Iterator[Vehicle]:
        node = self.head
        while node is not None:
            yield node.vehicle
            node = node.next

    def __len__(self) -> int:
        return self._count


@dataclass
class _HistoryNode:
    record: HistoryRecord
    next: _HistoryNode | None = None


class ParkingHistoryStack:
    """Linked last-in-first-out stack; newest completed visit is on top."""

    def __init__(self) -> None:
        self.top: _HistoryNode | None = None
        self._count = 0

    def push(self, record: HistoryRecord) -> None:
        self.top = _HistoryNode(record, self.top)
        self._count += 1

    def __iter__(self) -> Iterator[HistoryRecord]:
        node = self.top
        while node is not None:
            yield node.record
            node = node.next

    def __len__(self) -> int:
        return self._count


def normalize_registration(registration: str) -> str:
    clean = re.sub(r"\s+", "", registration).upper()
    if not clean or len(clean) > 20 or not re.fullmatch(r"[A-Z0-9-]+", clean):
        raise ValueError("Use 1–20 letters, numbers, or hyphens for the registration.")
    return clean


class ParkingLot:
    """Coordinates the custom structures and parking business rules."""

    def __init__(
        self,
        capacity: int = 12,
        first_hour_rate: int = 50,
        additional_hour_rate: int = 30,
    ) -> None:
        if first_hour_rate < 0 or additional_hour_rate < 0:
            raise ValueError("Parking rates cannot be negative.")
        self.capacity = capacity
        self.first_hour_rate = first_hour_rate
        self.additional_hour_rate = additional_hour_rate
        self.slots = ParkingSlotArray(capacity)
        self.parked = ParkedVehicleLinkedList()
        self.waiting = WaitingVehicleQueue()
        self.history = ParkingHistoryStack()
        self._next_history_id = 1

    def add_vehicle(
        self, registration: str, owner_name: str, vehicle_type: str
    ) -> tuple[Vehicle | None, str]:
        clean_registration = normalize_registration(registration)
        clean_owner = owner_name.strip()
        clean_type = vehicle_type.strip().title()
        if not clean_owner or len(clean_owner) > 80:
            raise ValueError("Enter an owner name of 1–80 characters.")
        if clean_type not in {"Car", "Motorcycle"}:
            raise ValueError("Choose Car or Motorcycle as the vehicle type.")
        if self.parked.find(clean_registration) or self.waiting.find(clean_registration):
            return None, "That registration is already parked or waiting."

        vehicle = Vehicle(clean_registration, clean_owner, clean_type)
        slot = self.slots.first_available()
        if slot is None:
            vehicle.queued_at = datetime.now().replace(microsecond=0)
            self.waiting.enqueue(vehicle)
            return vehicle, "waiting"
        vehicle.entry_time = datetime.now().replace(microsecond=0)
        self.slots.park(vehicle, slot)
        self.parked.add(vehicle)
        return vehicle, "parked"

    def restore_vehicle(self, vehicle: Vehicle, slot_number: int) -> bool:
        if self.parked.find(vehicle.registration) or self.waiting.find(vehicle.registration):
            return False
        self.slots.park(vehicle, slot_number)
        self.parked.add(vehicle)
        return True

    def restore_waiting_vehicle(self, vehicle: Vehicle) -> bool:
        if self.parked.find(vehicle.registration) or self.waiting.find(vehicle.registration):
            return False
        self.waiting.enqueue(vehicle)
        return True

    def restore_history(self, record: HistoryRecord) -> None:
        self.history.push(record)
        self._next_history_id = max(self._next_history_id, record.record_id + 1)

    def search(self, registration: str) -> tuple[Vehicle | None, str | None]:
        clean_registration = normalize_registration(registration)
        vehicle = self.parked.find(clean_registration)
        if vehicle is not None:
            return vehicle, "parked"
        vehicle = self.waiting.find(clean_registration)
        return (vehicle, "waiting") if vehicle is not None else (None, None)

    def exit_vehicle(
        self, registration: str, exit_time: datetime | None = None
    ) -> HistoryRecord:
        clean_registration = normalize_registration(registration)
        vehicle = self.parked.find(clean_registration)
        if vehicle is None or vehicle.slot_number is None or vehicle.entry_time is None:
            raise ValueError("No parked vehicle has that registration.")

        now = (exit_time or datetime.now()).replace(microsecond=0)
        elapsed_seconds = max(0, int((now - vehicle.entry_time).total_seconds()))
        duration_minutes = max(1, math.ceil(elapsed_seconds / 60))
        charged_hours = max(1, math.ceil(elapsed_seconds / 3600))
        fee = self.first_hour_rate + max(0, charged_hours - 1) * self.additional_hour_rate
        record = HistoryRecord(
            self._next_history_id,
            vehicle.registration,
            vehicle.owner_name,
            vehicle.vehicle_type,
            vehicle.slot_number,
            vehicle.entry_time,
            now,
            duration_minutes,
            fee,
        )
        self._next_history_id += 1
        self.history.push(record)
        self.parked.remove(clean_registration)
        self.slots.release(vehicle.slot_number)

        next_vehicle = self.waiting.dequeue()
        if next_vehicle is not None:
            next_vehicle.queued_at = None
            next_vehicle.entry_time = now
            available_slot = self.slots.first_available()
            if available_slot is None:
                raise RuntimeError("The released parking space was not available.")
            self.slots.park(next_vehicle, available_slot)
            self.parked.add(next_vehicle)
        return record

    def parked_vehicles(self) -> list[Vehicle]:
        return list(self.parked)

    def waiting_vehicles(self) -> list[Vehicle]:
        return list(self.waiting)

    def history_records(self) -> list[HistoryRecord]:
        return list(self.history)

    def slot_states(self) -> list[tuple[int, str | None]]:
        return self.slots.states()
