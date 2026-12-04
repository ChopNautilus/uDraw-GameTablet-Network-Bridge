"""PC/Vita -> Pico protocol for the uDraw bridge.

All multi-byte integers use network byte order (big-endian).
Packet size is fixed at 16 bytes.
"""
from __future__ import annotations

from dataclasses import dataclass
import struct

MAGIC = b"UD"
VERSION = 1
TYPE_PEN_STATE = 1
PACKET_STRUCT = struct.Struct("!2sBBHBBHHBBH")
PACKET_SIZE = PACKET_STRUCT.size

FLAG_IN_SURFACE = 1 << 0
FLAG_PEN_PRESENT = 1 << 1
FLAG_TIP_DOWN = 1 << 2

BUTTON_LEFT = 1 << 0
BUTTON_RIGHT = 1 << 1
BUTTON_MIDDLE = 1 << 2

UDRAW_X_MAX = 1919
UDRAW_Y_MAX = 1079
PRESSURE_HOVER = 0x72
PRESSURE_DOWN = 0xBB


def crc16_ccitt(data: bytes, initial: int = 0xFFFF) -> int:
    crc = initial
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


@dataclass(frozen=True)
class PenState:
    sequence: int
    x: int
    y: int
    in_surface: bool
    left: bool
    right: bool
    middle: bool

    def encode(self) -> bytes:
        x = max(0, min(UDRAW_X_MAX, int(self.x)))
        y = max(0, min(UDRAW_Y_MAX, int(self.y)))
        flags = 0
        if self.in_surface:
            flags |= FLAG_IN_SURFACE | FLAG_PEN_PRESENT
        if self.left:
            flags |= FLAG_TIP_DOWN

        buttons = (BUTTON_LEFT if self.left else 0) | (BUTTON_RIGHT if self.right else 0) | (BUTTON_MIDDLE if self.middle else 0)
        pressure = PRESSURE_DOWN if self.left else PRESSURE_HOVER

        first_14 = PACKET_STRUCT.pack(
            MAGIC, VERSION, TYPE_PEN_STATE, self.sequence & 0xFFFF,
            flags, buttons, x, y, pressure, 0, 0
        )[:-2]
        checksum = crc16_ccitt(first_14)
        return first_14 + struct.pack("!H", checksum)


def decode_packet(packet: bytes) -> dict:
    if len(packet) != PACKET_SIZE:
        raise ValueError(f"Expected {PACKET_SIZE} bytes, got {len(packet)}")
    fields = PACKET_STRUCT.unpack(packet)
    magic, version, packet_type, sequence, flags, buttons, x, y, pressure, reserved, checksum = fields
    if magic != MAGIC:
        raise ValueError("Invalid magic")
    if version != VERSION:
        raise ValueError(f"Unsupported version: {version}")
    if crc16_ccitt(packet[:-2]) != checksum:
        raise ValueError("CRC mismatch")
    return {
        "type": packet_type,
        "sequence": sequence,
        "flags": flags,
        "buttons": buttons,
        "x": x,
        "y": y,
        "pressure": pressure,
        "reserved": reserved,
    }
