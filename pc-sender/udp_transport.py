from __future__ import annotations
import socket

PING_PACKET = b"UDPING01"
PONG_PACKET = b"UDPONG01"

class UdpTransport:
    def __init__(self, host: str, port: int) -> None:
        self.host = host
        self.port = port
        self._socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self._socket.setblocking(False)

    def send(self, payload: bytes) -> None:
        self._socket.sendto(payload, (self.host, self.port))

    def send_ping(self) -> None:
        self.send(PING_PACKET)

    def poll_pong(self) -> bool:
        found = False
        expected = socket.gethostbyname(self.host)
        while True:
            try:
                payload, addr = self._socket.recvfrom(64)
            except BlockingIOError:
                break
            if payload == PONG_PACKET and addr[0] == expected:
                found = True
        return found

    def send_gamepad(self, b0: int, b1: int, dpad: int) -> None:
        self.send(bytes((ord("K"), ord("Y"), b0 & 0xFF, b1 & 0x1F, dpad & 0x0F)))

    def close(self) -> None:
        self._socket.close()
