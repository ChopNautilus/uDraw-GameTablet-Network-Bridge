import unittest

from protocol import (
    PenState, decode_packet, PACKET_SIZE,
    FLAG_IN_SURFACE, FLAG_PEN_PRESENT, FLAG_TIP_DOWN,
    BUTTON_LEFT, PRESSURE_DOWN, UDRAW_X_MAX, UDRAW_Y_MAX,
)


class ProtocolTests(unittest.TestCase):
    def test_pressed_packet(self):
        packet = PenState(42, 100, 200, True, True, False, False).encode()
        self.assertEqual(len(packet), PACKET_SIZE)
        decoded = decode_packet(packet)
        self.assertEqual(decoded["sequence"], 42)
        self.assertEqual(decoded["x"], 100)
        self.assertEqual(decoded["y"], 200)
        self.assertEqual(decoded["pressure"], PRESSURE_DOWN)
        self.assertEqual(decoded["flags"], FLAG_IN_SURFACE | FLAG_PEN_PRESENT | FLAG_TIP_DOWN)
        self.assertEqual(decoded["buttons"], BUTTON_LEFT)

    def test_coordinates_are_clamped(self):
        decoded = decode_packet(PenState(0, -5, 99999, True, False, False, False).encode())
        self.assertEqual(decoded["x"], 0)
        self.assertEqual(decoded["y"], UDRAW_Y_MAX)
        self.assertLessEqual(decoded["x"], UDRAW_X_MAX)

    def test_crc_detects_change(self):
        packet = bytearray(PenState(1, 10, 20, True, False, False, False).encode())
        packet[8] ^= 1
        with self.assertRaises(ValueError):
            decode_packet(bytes(packet))


if __name__ == "__main__":
    unittest.main()
