from __future__ import annotations

import argparse
import tkinter as tk
import time
from tkinter import ttk

from protocol import PenState, UDRAW_X_MAX, UDRAW_Y_MAX
from udp_transport import UdpTransport

SEND_INTERVAL_MS = 8  # 125 Hz
PING_INTERVAL_MS = 500
PONG_TIMEOUT_S = 1.5
UDP_PORT = 31337


class UDrawSenderApp:
    def __init__(self, root: tk.Tk, host: str, port: int) -> None:
        self.root = root
        self.root.title("uDraw PC Sender")
        self.root.minsize(640, 420)

        self.host_var = tk.StringVar(value=host)
        self.status_var = tk.StringVar(value="Stopped")
        self.coords_var = tk.StringVar(value="X=0  Y=0")

        self.transport: UdpTransport | None = None
        self.running = False
        self.sequence = 0
        self.mouse_x = 0
        self.mouse_y = 0
        self.in_surface = False
        self.left = False
        self.right = False
        self.middle = False
        self.keys_down: set[str] = set()
        self.last_pong = 0.0

        self._build_ui()
        self.root.bind_all("<KeyPress>", self._key_press)
        self.root.bind_all("<KeyRelease>", self._key_release)
        self.root.protocol("WM_DELETE_WINDOW", self.close)
        self.root.after(100, self._ping_tick)

    def _build_ui(self) -> None:
        controls = ttk.Frame(self.root, padding=8)
        controls.pack(fill="x")

        ttk.Label(controls, text="Pico IP:").grid(row=0, column=0, sticky="w")
        ttk.Entry(controls, textvariable=self.host_var, width=18).grid(row=0, column=1, padx=(4, 12))
        ttk.Label(controls, text="UDP port:").grid(row=0, column=2, sticky="w")
        ttk.Label(controls, text=str(UDP_PORT)).grid(row=0, column=3, padx=(4, 12))

        self.start_button = ttk.Button(controls, text="Start", command=self.toggle)
        self.start_button.grid(row=0, column=4, padx=4)
        ttk.Label(controls, textvariable=self.status_var).grid(row=0, column=5, padx=8)
        self.ping_var = tk.StringVar(value="Pico: offline")
        self.ping_label = tk.Label(controls, textvariable=self.ping_var, fg="#d13438")
        self.ping_label.grid(row=0, column=6, padx=8)

        info = ttk.Frame(self.root, padding=(8, 0, 8, 8))
        info.pack(fill="x")
        ttk.Label(info, text="Mouse = pen. Keyboard / Controller:").pack(side="left")
        ttk.Label(info, textvariable=self.coords_var).pack(side="right")


        controller = tk.Frame(self.root, bg="#1b1f2a", padx=8, pady=7)
        controller.pack(fill="x", padx=8, pady=(0, 8))

        def face_button(text: str, key: str, color: str, width: int = 3) -> tk.Button:
            btn = tk.Button(controller, text=text, width=width, height=1, font=("Segoe UI Symbol", 15, "bold"),
                            fg=color, bg="#11151f", activeforeground=color, activebackground="#303746",
                            relief="ridge", bd=2, cursor="hand2", takefocus=False)
            self._bind_virtual_button(btn, key)
            return btn

        face_button("△", "2", "#19d8d1").pack(side="left", padx=4)
        face_button("○", "3", "#ff666b").pack(side="left", padx=4)
        face_button("×", "1", "#8da1e0").pack(side="left", padx=4)
        face_button("□", "4", "#df83b6").pack(side="left", padx=4)

        ttk.Separator(controller, orient="vertical").pack(side="left", fill="y", padx=10)

        select_btn = tk.Button(controller, text="SELECT\n[6]", width=7, bg="#bccbd9", relief="raised", cursor="hand2", takefocus=False)
        start_btn = tk.Button(controller, text="START\n[5]", width=7, bg="#bccbd9", relief="raised", cursor="hand2", takefocus=False)
        self._bind_virtual_button(select_btn, "6")
        self._bind_virtual_button(start_btn, "5")
        select_btn.pack(side="left", padx=3)
        start_btn.pack(side="left", padx=3)

        dpad = tk.Frame(controller, bg="#1b1f2a")
        dpad.pack(side="left", padx=12)
        for label, key, row, col in (("▲", "up", 0, 1), ("◀", "left", 1, 0), ("▶", "right", 1, 2), ("▼", "down", 2, 1)):
            b = tk.Button(dpad, text=label, width=3, height=1, bg="#bccbd9", activebackground="#e1e8ef",
                          relief="raised", cursor="hand2", takefocus=False)
            self._bind_virtual_button(b, key)
            b.grid(row=row, column=col, padx=1, pady=1)

        ps_btn = tk.Button(controller, text="PS\n[7]", width=5, height=2, font=("Segoe UI", 10, "bold"),
                           fg="#1b1f2a", bg="#c8d7e5", activebackground="#eef5fb",
                           relief="raised", bd=2, cursor="hand2", takefocus=False)
        self._bind_virtual_button(ps_btn, "7")
        ps_btn.pack(side="left", padx=8)

        ttk.Label(controller, text="1=X   2=△   3=○   4=□   5=Start   6=Select   7=PS   D-pad=arrows",
                  background="#1b1f2a", foreground="#dce6ef").pack(side="left", padx=(8, 0))

        self.canvas = tk.Canvas(self.root, background="#f7f7f7", highlightthickness=1, highlightbackground="#666")
        self.canvas.pack(fill="both", expand=True, padx=8, pady=(0, 8))
        self.cursor = self.canvas.create_oval(-10, -10, -2, -2, fill="#0067c0", outline="")

        self.canvas.bind("<Enter>", self._enter)
        self.canvas.bind("<Leave>", self._leave)
        self.canvas.bind("<Motion>", self._motion)
        self.canvas.bind("<ButtonPress-1>", lambda _: self._set_button("left", True))
        self.canvas.bind("<ButtonRelease-1>", lambda _: self._set_button("left", False))
        self.canvas.bind("<ButtonPress-2>", lambda _: self._set_button("middle", True))
        self.canvas.bind("<ButtonRelease-2>", lambda _: self._set_button("middle", False))
        self.canvas.bind("<ButtonPress-3>", lambda _: self._set_button("right", True))
        self.canvas.bind("<ButtonRelease-3>", lambda _: self._set_button("right", False))

    def _virtual_press(self, key: str) -> None:
        if not self.running:
            self.status_var.set("Press Start before using controller buttons")
            return
        if key not in self.keys_down:
            self.keys_down.add(key)
            self._send_gamepad_state()

    def _virtual_release(self, key: str) -> None:
        if key in self.keys_down:
            self.keys_down.remove(key)
            self._send_gamepad_state()

    def _bind_virtual_button(self, button: tk.Button, key: str) -> None:
        button.bind("<ButtonPress-1>", lambda _e, k=key: self._virtual_press(k))
        button.bind("<ButtonRelease-1>", lambda _e, k=key: self._virtual_release(k))
        button.bind("<Leave>", lambda e, k=key: self._virtual_release(k) if (e.state & 0x0100) else None)

    def _key_press(self, event: tk.Event) -> None:
        key = event.keysym.lower()
        allowed = {"1", "2", "3", "4", "5", "6", "7", "up", "down", "left", "right"}
        if not self.running:
            self.status_var.set("Press Start before using mouse or keyboard")
            return
        if key in allowed and key not in self.keys_down:
            self.keys_down.add(key)
            self._send_gamepad_state()

    def _key_release(self, event: tk.Event) -> None:
        key = event.keysym.lower()
        if not self.running:
            return
        if key in self.keys_down:
            self.keys_down.remove(key)
            self._send_gamepad_state()

    def _gamepad_state(self) -> tuple[int, int, int]:
        b0 = 0
        b1 = 0
        if "1" in self.keys_down: b0 |= 0x02  # Cross/X
        if "2" in self.keys_down: b0 |= 0x08  # Triangle
        if "3" in self.keys_down: b0 |= 0x04  # Circle
        if "4" in self.keys_down: b0 |= 0x01  # Square
        if "6" in self.keys_down: b1 |= 0x01  # Select
        if "5" in self.keys_down: b1 |= 0x02  # Start
        if "7" in self.keys_down: b1 |= 0x10  # PS
        up, down = "up" in self.keys_down, "down" in self.keys_down
        left, right = "left" in self.keys_down, "right" in self.keys_down
        dpad = 0x0F
        if up and right: dpad = 1
        elif right and down: dpad = 3
        elif down and left: dpad = 5
        elif left and up: dpad = 7
        elif up: dpad = 0
        elif right: dpad = 2
        elif down: dpad = 4
        elif left: dpad = 6
        return b0, b1, dpad

    def _ensure_transport(self) -> bool:
        if self.transport:
            return True
        host = self.host_var.get().strip()
        try:
            if not host: raise ValueError
            self.transport = UdpTransport(host, UDP_PORT)
            return True
        except (ValueError, OSError):
            self.status_var.set("Invalid IP/host")
            return False

    def _send_gamepad_state(self) -> None:
        if not self._ensure_transport(): return
        b0, b1, dpad = self._gamepad_state()
        try:
            self.transport.send_gamepad(b0, b1, dpad)
            self.status_var.set(f"Gamepad b0={b0:02X} dpad={dpad:X}")
        except OSError as exc:
            self.status_var.set(f"Gamepad error: {exc}")

    def toggle(self) -> None:
        if self.running:
            self.stop()
            return
        host = self.host_var.get().strip()
        try:
            port = UDP_PORT
            if not host:
                raise ValueError
        except ValueError:
            self.status_var.set("Invalid IP/host")
            return
        self.transport = UdpTransport(host, port)
        self.running = True
        self.start_button.configure(text="Stop")
        self.status_var.set(f"LIVE: mouse + keyboard to {host}:{port} at 125 Hz")
        self.root.focus_force()
        self._send_tick()

    def stop(self) -> None:
        self.running = False
        self.keys_down.clear()
        if self.transport:
            try: self.transport.send_gamepad(0, 0, 0x0F)
            except OSError: pass
        if self.transport:
            self.transport.close()
            self.transport = None
        self.start_button.configure(text="Start")
        self.status_var.set("Stopped")

    def _enter(self, _: tk.Event) -> None:
        self.in_surface = True

    def _leave(self, _: tk.Event) -> None:
        self.in_surface = False
        self.left = self.right = self.middle = False

    def _motion(self, event: tk.Event) -> None:
        width = max(1, self.canvas.winfo_width() - 1)
        height = max(1, self.canvas.winfo_height() - 1)
        self.mouse_x = round(max(0, min(width, event.x)) * UDRAW_X_MAX / width)
        self.mouse_y = round(max(0, min(height, event.y)) * UDRAW_Y_MAX / height)
        self.coords_var.set(f"X={self.mouse_x}  Y={self.mouse_y}")
        radius = 5 if self.left else 3
        self.canvas.coords(self.cursor, event.x-radius, event.y-radius, event.x+radius, event.y+radius)
        self.canvas.itemconfigure(self.cursor, fill="#d13438" if self.left else "#0067c0")

    def _set_button(self, name: str, value: bool) -> None:
        setattr(self, name, value)

    def _send_tick(self) -> None:
        if not self.running or not self.transport:
            return
        state = PenState(
            sequence=self.sequence,
            x=self.mouse_x,
            y=self.mouse_y,
            in_surface=self.in_surface,
            left=self.left,
            right=self.right,
            middle=self.middle,
        )
        try:
            self.transport.send(state.encode())
            b0, b1, dpad = self._gamepad_state()
            self.transport.send_gamepad(b0, b1, dpad)
            self.sequence = (self.sequence + 1) & 0xFFFF
        except OSError as exc:
            self.status_var.set(f"Network error: {exc}")
            self.stop()
            return
        self.root.after(SEND_INTERVAL_MS, self._send_tick)

    def _ping_tick(self) -> None:
        host = self.host_var.get().strip()
        try:
            if host:
                if not self.transport:
                    self.transport = UdpTransport(host, UDP_PORT)
                elif self.transport.host != host:
                    self.transport.close()
                    self.transport = UdpTransport(host, UDP_PORT)
                    self.last_pong = 0.0
                self.transport.send_ping()
                if self.transport.poll_pong():
                    self.last_pong = time.monotonic()
        except OSError:
            self.last_pong = 0.0
        alive = bool(self.last_pong and time.monotonic()-self.last_pong <= PONG_TIMEOUT_S)
        self.ping_var.set("Pico: online" if alive else "Pico: offline")
        self.ping_label.configure(fg="#107c10" if alive else "#d13438")
        self.root.after(PING_INTERVAL_MS, self._ping_tick)

    def close(self) -> None:
        self.stop()
        self.root.destroy()


def main() -> None:
    parser = argparse.ArgumentParser(description="Send mouse/pen state to a Pico over UDP")
    parser.add_argument("--host", default="192.168.1.100", help="Pico IPv4 address or host name")
    args = parser.parse_args()

    root = tk.Tk()
    UDrawSenderApp(root, args.host, UDP_PORT)
    root.mainloop()


if __name__ == "__main__":
    main()
