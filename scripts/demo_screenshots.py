#!/usr/bin/env python3
"""
ZoeOS automated demo via QMP.
Boots the VIRTUAL disk image only (never touches physical disks).
"""

from __future__ import annotations

import json
import os
import shutil
import signal
import socket
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "build" / "os-image.bin"
SHOT_DIR = ROOT / "screenshots"
TMP_IMG = Path("/tmp/zoe_demo.img")
QMP_SOCK = Path("/tmp/zoe_demo_qmp.sock")
PIDFILE = Path("/tmp/zoe_demo.pid")
VGA_BIN = Path("/tmp/zoe_vga.bin")


class QMP:
    def __init__(self, path: Path):
        self.s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self.s.settimeout(5.0)
        deadline = time.time() + 10
        while True:
            try:
                self.s.connect(str(path))
                break
            except OSError:
                if time.time() > deadline:
                    raise
                time.sleep(0.2)
        self._recv()  # greeting
        self.cmd("qmp_capabilities")

    def _recv(self):
        buf = b""
        while True:
            chunk = self.s.recv(1)
            if not chunk:
                raise RuntimeError("QMP connection closed")
            buf += chunk
            if buf.endswith(b"\n"):
                return json.loads(buf.decode())

    def cmd(self, execute: str, **args):
        msg = {"execute": execute}
        if args:
            msg["arguments"] = args
        self.s.sendall((json.dumps(msg) + "\n").encode())
        while True:
            resp = self._recv()
            if "event" in resp:
                continue
            if "error" in resp:
                raise RuntimeError(resp["error"])
            return resp.get("return")

    def hmp(self, command: str):
        return self.cmd("human-monitor-command", **{"command-line": command})

    def close(self):
        try:
            self.cmd("quit")
        except Exception:
            pass
        self.s.close()


def kill_qemu() -> None:
    if PIDFILE.exists():
        try:
            os.kill(int(PIDFILE.read_text().strip()), signal.SIGTERM)
        except (ValueError, ProcessLookupError, OSError):
            pass
        PIDFILE.unlink(missing_ok=True)
    subprocess.run(["pkill", "-f", "qemu-system-i386.*zoe_demo"], check=False)
    time.sleep(0.4)
    QMP_SOCK.unlink(missing_ok=True)


def send_text(q: QMP, text: str) -> None:
    keymap = {
        " ": "spc",
        ".": "dot",
        "/": "slash",
        "-": "minus",
        "=": "equal",
    }
    for ch in text:
        if ch in keymap:
            key = keymap[ch]
        elif "A" <= ch <= "Z":
            key = f"shift-{ch.lower()}"
        elif ("a" <= ch <= "z") or ("0" <= ch <= "9"):
            key = ch
        else:
            continue
        q.hmp(f"sendkey {key}")
        time.sleep(0.02)
    q.hmp("sendkey ret")
    time.sleep(0.4)


def read_vga(q: QMP) -> str:
    VGA_BIN.unlink(missing_ok=True)
    q.cmd("pmemsave", val=0xB8000, size=4000, filename=str(VGA_BIN))
    data = VGA_BIN.read_bytes()
    return "".join(
        chr(data[i]) if 32 <= data[i] < 127 else " " for i in range(0, len(data), 2)
    )


def ppm_to_png(ppm: Path, png: Path) -> None:
    try:
        from PIL import Image
    except ImportError:
        subprocess.check_call([sys.executable, "-m", "pip", "install", "pillow", "-q"])
        from PIL import Image
    Image.open(ppm).save(png)


def shot(q: QMP, name: str) -> None:
    tmp_ppm = Path(f"/tmp/zoe_{name}.ppm")
    tmp_ppm.unlink(missing_ok=True)
    q.hmp(f"screendump {tmp_ppm}")
    time.sleep(0.2)
    if not tmp_ppm.exists() or tmp_ppm.stat().st_size < 1000:
        print(f"WARNING: screendump failed for {name}")
        return
    dest_ppm = SHOT_DIR / f"{name}.ppm"
    dest_png = SHOT_DIR / f"{name}.png"
    shutil.copy2(tmp_ppm, dest_ppm)
    ppm_to_png(dest_ppm, dest_png)
    print(f"saved {dest_png.name} ({dest_png.stat().st_size} bytes)")


def main() -> int:
    if not IMAGE.exists():
        print("Run `make` first", file=sys.stderr)
        return 1

    SHOT_DIR.mkdir(exist_ok=True)
    kill_qemu()
    shutil.copy2(IMAGE, TMP_IMG)

    subprocess.check_call([
        "qemu-system-i386",
        "-drive", f"format=raw,file={TMP_IMG},if=ide,media=disk",
        "-boot", "order=c,menu=off",
        "-m", "32M",
        "-display", "none",
        "-vga", "std",
        "-qmp", f"unix:{QMP_SOCK},server,nowait",
        "-daemonize",
        "-pidfile", str(PIDFILE),
    ])
    time.sleep(2.0)
    q = QMP(QMP_SOCK)
    results = {}

    text = read_vga(q)
    results["boot"] = "Welcome to ZoeOS" in text and "ZoeOS>" in text
    print("boot:", "PASS" if results["boot"] else f"FAIL ({text[:160]!r})")
    shot(q, "01_boot")

    send_text(q, "help")
    send_text(q, "list")
    text = read_vga(q)
    results["help_list"] = "welcome.txt" in text
    print("help/list:", "PASS" if results["help_list"] else "FAIL")
    shot(q, "02_help_list")

    send_text(q, "create homework.txt")
    send_text(q, "mkdir work")
    send_text(q, "list")
    text = read_vga(q)
    results["create_mkdir"] = "homework.txt" in text and "work" in text
    print("create/mkdir:", "PASS" if results["create_mkdir"] else "FAIL")
    shot(q, "03_create_mkdir")

    send_text(q, "write homework.txt My OS project")
    send_text(q, "read homework.txt")
    text = read_vga(q)
    results["write_read"] = "My OS project" in text
    print("write/read:", "PASS" if results["write_read"] else "FAIL")
    shot(q, "04_write_read")

    send_text(q, "rename homework.txt report.txt")
    send_text(q, "move report.txt docs")
    send_text(q, "list docs")
    text = read_vga(q)
    results["rename_move"] = "report.txt" in text
    print("rename/move:", "PASS" if results["rename_move"] else "FAIL")
    shot(q, "05_rename_move")

    send_text(q, "read docs/report.txt")
    send_text(q, "delete docs/report.txt")
    send_text(q, "delete missing.txt")
    send_text(q, "create notes.txt")
    send_text(q, "bogus")
    text = read_vga(q)
    low = text.lower()
    results["delete_errors"] = (
        ("not found" in low or "File or directory not found" in text)
        and ("unknown command" in low or "already exists" in low or "Name already exists" in text)
    )
    print("delete/errors:", "PASS" if results["delete_errors"] else "FAIL")
    shot(q, "06_delete_errors")

    send_text(q, "clear")
    send_text(q, "list")
    text = read_vga(q)
    results["clear"] = "ZoeOS>" in text and "welcome.txt" in text
    print("clear/list:", "PASS" if results["clear"] else "FAIL")
    shot(q, "07_clear_list")

    q.close()
    kill_qemu()

    print("\n=== Summary ===")
    ok = True
    for k, v in results.items():
        print(f"  {k}: {'PASS' if v else 'FAIL'}")
        ok = ok and v
    print("ALL PASS" if ok else "SOME FAILURES")
    return 0 if ok else 2


if __name__ == "__main__":
    raise SystemExit(main())
