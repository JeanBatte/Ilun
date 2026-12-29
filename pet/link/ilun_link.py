#!/usr/bin/env python3

import argparse
import glob
import os
import socket
import sys
import time
from pathlib import Path

STATE_FILE = Path.home() / ".ilun" / "etat"
STATES = ("work", "wait", "idle", "error")
STALE = 600
REPEAT = 20
BOOT = 2.5
PATTERNS = ("/dev/cu.usbserial*", "/dev/cu.wchusbserial*", "/dev/cu.SLAB_USBtoUART*", "/dev/cu.usbmodem*",
            "/dev/ttyUSB*", "/dev/ttyACM*")

class Port:
    def __init__(self, path):
        self.path, self.buf = path, b""
        if os.name == "nt":
            import serial
            self.ser, self.fd = serial.Serial(path, 115200, timeout=0), None
            return
        import termios
        self.ser = None
        self.fd = os.open(path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
        try:
            a = termios.tcgetattr(self.fd)
            a[0] = a[1] = a[3] = 0
            a[2] = (termios.CS8 | termios.CREAD | termios.CLOCAL) & ~termios.HUPCL
            a[4] = a[5] = termios.B115200
            termios.tcsetattr(self.fd, termios.TCSANOW, a)
        except Exception:
            os.close(self.fd)
            raise

    def write(self, line):
        data = (line + "\n").encode()
        if self.ser:
            self.ser.write(data)
        else:
            os.write(self.fd, data)

    def lines(self):
        try:
            chunk = self.ser.read(256) if self.ser else os.read(self.fd, 256)
        except BlockingIOError:
            chunk = b""
        if chunk == b"" and not self.ser and not os.path.exists(self.path):
            raise OSError("port gone")
        self.buf = (self.buf + chunk)[-512:]
        *done, self.buf = self.buf.split(b"\n")
        return [l.decode("ascii", "replace").strip() for l in done]

    def close(self):
        try:
            self.ser.close() if self.ser else os.close(self.fd)
        except OSError:
            pass

class Net:
    PORT = 4210

    def __init__(self, host):
        self.path = host
        self.addr = (socket.gethostbyname(host), self.PORT)
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.setblocking(False)
        self.asked, self.heard = 0, time.time()

    def write(self, line):
        self.sock.sendto((line + "\n").encode(), self.addr)

    def lines(self):
        if time.time() - self.asked > 10:
            self.write("PING")
            self.asked = time.time()
        got = []
        while True:
            try:
                data, src = self.sock.recvfrom(256)
            except (BlockingIOError, ConnectionError):
                break
            if src[0] == self.addr[0]:
                got.append(data.decode("ascii", "replace").strip())
        if got:
            self.heard = time.time()
        elif time.time() - self.heard > 45:
            raise OSError("the board stopped answering")
        return got

    def close(self):
        self.sock.close()

def candidates():
    if os.name == "nt":
        try:
            from serial.tools import list_ports
            return [p.device for p in list_ports.comports()]
        except ImportError:
            sys.exit("On Windows, install pyserial first: py -m pip install pyserial")
    return sorted(p for pat in PATTERNS for p in glob.glob(pat))

def connect(wanted, host, log):
    for path in ([wanted] if wanted else [] if host else candidates()):
        try:
            port = Port(path)
        except Exception as e:
            log(f"{path}: {e}")
            continue
        try:
            deadline = time.time() + BOOT + 3
            asked = 0
            while time.time() < deadline:
                if time.time() - asked > 1:
                    port.write("PING")
                    asked = time.time()
                if any(l.startswith("PONG ilun") for l in port.lines()):
                    log(f"Ilun found on {path}")
                    return port
                time.sleep(0.1)
        except OSError:
            pass
        port.close()
    if wanted:
        return None
    try:
        net = Net(host or "ilun.local")
        deadline = time.time() + 3
        while time.time() < deadline:
            net.asked = 0
            if any(l.startswith("PONG ilun") for l in net.lines()):
                log(f"Ilun found on Wi-Fi ({net.addr[0]})")
                return net
            time.sleep(0.5)
        net.close()
    except OSError:
        pass
    return None

def read_state():
    try:
        if time.time() - STATE_FILE.stat().st_mtime > STALE:
            return "idle"
        word = STATE_FILE.read_text().strip()
        return word if word in STATES else "idle"
    except OSError:
        return "idle"

def main():
    ap = argparse.ArgumentParser(description="Claude Code to Ilun link")
    ap.add_argument("--port", help="serial port of the board (default: auto-detect)")
    ap.add_argument("--host", help="address of the board on Wi-Fi (default: ilun.local)")
    ap.add_argument("--quiet", action="store_true", help="print nothing")
    args = ap.parse_args()
    log = (lambda *_: None) if args.quiet else (lambda m: print(time.strftime("%H:%M:%S"), m, flush=True))
    STATE_FILE.parent.mkdir(exist_ok=True)
    port, sent, sent_at, waiting = None, None, 0, False
    try:
        while True:
            if port is None:
                port = connect(args.port, args.host, log)
                if port is None:
                    if not waiting:
                        log("Board not found over USB or Wi-Fi, waiting")
                    waiting = True
                    time.sleep(3)
                    continue
                waiting, sent = False, None
            state = read_state()
            try:
                if state != sent or time.time() - sent_at > REPEAT:
                    port.write("C:" + state)
                    if state != sent:
                        log(f"Claude: {state}")
                    sent, sent_at = state, time.time()
                port.lines()
            except OSError:
                log("Board lost.")
                port.close()
                port = None
            time.sleep(0.2)
    except KeyboardInterrupt:
        if port:
            try:
                port.write("C:idle")
            except OSError:
                pass
            port.close()

if __name__ == "__main__":
    main()
