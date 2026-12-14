#!/usr/bin/env python3
"""One-click flasher and optional local companion server for the Ploopy A+.

Usage:
  ./firmware/flash.py              # Back up keymap/macros, reboot to RPI-RP2, copy aplus-viam.uf2, wait & restore
  ./firmware/flash.py --build      # Build firmware/aplus-viam.uf2 first, then flash
  ./firmware/flash.py --stock      # Flash firmware/ploopy-stock.uf2
  ./firmware/flash.py --serve      # Run localhost companion server (127.0.0.1:18427) for the web configurator
"""

from __future__ import annotations

import argparse
import errno
import json
import mimetypes
import os
import subprocess
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any
from urllib.parse import unquote, urlsplit

try:
    import hid
except ImportError:
    hid = None  # type: ignore[assignment]

VID = 0x5043
PID = 0x81DB
USAGE_PAGE = 0xFF60
USAGE = 0x61
CHUNK = 28
LAYERS = 8
COLS = 8
CUSTOM_ROWS = 4

HERE = Path(__file__).resolve().parent
DEFAULT_UF2 = HERE / "aplus-viam.uf2"
STOCK_UF2 = HERE / "ploopy-stock.uf2"
BACKUP_PATH = HERE / ".last-backup.json"
DEFAULT_PORT = 18427
RPI_VOLUMES = (Path("/Volumes/RPI-RP2"), Path("/Volumes/RPI-RP2 1"))


def find_qmk_dir() -> Path | None:
    env = os.environ.get("APLUS_QMK")
    candidates = [Path(env)] if env else []
    candidates += [HERE.parent.parent / "aplus-qmk", HERE.parent / "aplus-qmk"]
    for p in candidates:
        if (p / "keyboards" / "ploopyco").is_dir():
            return p.resolve()
    return None


def find_rpi_rp2() -> Path | None:
    for vol in RPI_VOLUMES:
        if (vol / "INFO_UF2.TXT").is_file():
            return vol
    return None


def find_hid_path() -> bytes | None:
    if hid is None:
        return None
    for d in hid.enumerate(VID, PID):
        if d.get("usage_page") == USAGE_PAGE and d.get("usage") == USAGE:
            return d["path"]
    return None


class APlusHid:
    def __init__(self, path: bytes):
        if hid is None:
            raise RuntimeError("Python 'hid' package not installed (pip install hidapi)")
        self.dev = hid.device()
        self.dev.open_path(path)

    def close(self) -> None:
        try:
            self.dev.close()
        except Exception:
            pass

    def __enter__(self) -> APlusHid:
        return self

    def __exit__(self, *_: Any) -> None:
        self.close()

    def cmd(self, payload: list[int], timeout_ms: int = 1000) -> list[int]:
        if len(payload) > 32:
            raise ValueError("HID payload > 32 bytes")
        pkt = [0x00] + payload + [0] * (32 - len(payload))
        n = self.dev.write(pkt)
        if n < 0:
            raise RuntimeError(f"HID write failed: {self.dev.error()}")
        deadline = time.monotonic() + timeout_ms / 1000.0
        cmd_id = payload[0]
        while True:
            rem = int((deadline - time.monotonic()) * 1000)
            if rem <= 0:
                raise TimeoutError(f"No HID reply for command 0x{cmd_id:02X}")
            r = self.dev.read(32, timeout_ms=min(rem, 250))
            if r and (r[0] == cmd_id or r[0] == 0xFF):
                return list(r)

    def check(self, payload: list[int], timeout_ms: int = 1000) -> list[int]:
        r = self.cmd(payload, timeout_ms=timeout_ms)
        if r[0] == 0xFF:
            raise PermissionError(f"A+ refused command 0x{payload[0]:02X}")
        return r

    def is_custom(self) -> bool:
        r = self.cmd([0x08, 0x00, 232])
        return r[0] == 0x08

    def detect_rows(self) -> tuple[bool, int]:
        custom = self.is_custom()
        if not custom:
            return False, 1
        r = self.cmd([0x08, 0x00, 130])
        ver = r[3] if r[0] == 0x08 else 0
        return True, (CUSTOM_ROWS if ver >= 6 else 3)

    def read_backup(self) -> dict[str, Any]:
        custom, rows = self.detect_rows()
        layers = min(self.check([0x11])[1], LAYERS)
        km_size = layers * rows * COLS * 2
        km_bytes: list[int] = []
        for off in range(0, km_size, CHUNK):
            n = min(CHUNK, km_size - off)
            r = self.check([0x12, off >> 8, off & 0xFF, n])
            km_bytes.extend(r[4 : 4 + n])

        macro_count = self.check([0x0C])[1]
        s = self.check([0x0D])
        macro_size = (s[1] << 8) | s[2]
        macro_bytes: list[int] = []
        zeros = 0
        for off in range(0, macro_size, CHUNK):
            n = min(CHUNK, macro_size - off)
            r = self.check([0x0E, off >> 8, off & 0xFF, n])
            part = r[4 : 4 + n]
            macro_bytes.extend(part)
            zeros += part.count(0)
            if zeros >= macro_count:
                break

        return {
            "ts": int(time.time()),
            "custom": custom,
            "layers": layers,
            "rows": rows,
            "keymap_bytes": km_bytes,
            "macro_count": macro_count,
            "macro_bytes": macro_bytes,
        }

    def restore_backup(self, backup: dict[str, Any]) -> bool:
        custom, rows = self.detect_rows()
        if custom != backup["custom"]:
            return False

        src_rows = backup["rows"]
        layers = backup["layers"]
        km_bytes: list[int] = backup["keymap_bytes"]
        if rows != src_rows:
            # Upgrade/downgrade custom row count (e.g. v5 3-row -> v6 4-row) by copying shared rows per layer.
            src_stride = src_rows * COLS * 2
            dst_stride = rows * COLS * 2
            copy_n = min(src_stride, dst_stride)
            remapped: list[int] = []
            for l in range(layers):
                chunk = km_bytes[l * src_stride : l * src_stride + copy_n]
                remapped.extend(chunk)
                remapped.extend([0] * (dst_stride - len(chunk)))
            km_bytes = remapped

        if custom and self.check([0x08, 0, 130])[3] >= 9:
            # Older custom images used separate drag keys and a manual task switcher.
            remap = {1: 0x5700, 2: 0x5700, 3: 0x5700, 5: 0x7E45, 6: 0x7E46,
                     **dict.fromkeys(range(16, 27), 0)}
            km_bytes = km_bytes.copy()
            for i in range(0, len(km_bytes), 2):
                if km_bytes[i] == 0x7E and km_bytes[i + 1] in remap:
                    km_bytes[i:i + 2] = remap[km_bytes[i + 1]].to_bytes(2, "big")

        for off in range(0, len(km_bytes), CHUNK):
            part = km_bytes[off : off + CHUNK]
            self.check([0x13, off >> 8, off & 0xFF, len(part), *part])

        macro_bytes: list[int] = backup["macro_bytes"]
        if macro_bytes:
            s = self.check([0x0D])
            macro_size = (s[1] << 8) | s[2]
            if len(macro_bytes) <= macro_size:
                for off in range(0, len(macro_bytes), CHUNK):
                    part = macro_bytes[off : off + CHUNK]
                    self.check([0x0F, off >> 8, off & 0xFF, len(part), *part], timeout_ms=5000)
        return True

    def jump_bootloader(self) -> None:
        self.check([0x0B])


def notify(title: str, message: str) -> None:
    if sys.platform != "darwin":
        return
    t = title.replace("\\", "\\\\").replace('"', '\\"')
    m = message.replace("\\", "\\\\").replace('"', '\\"')
    subprocess.run(
        ["osascript", "-e", f'display notification "{m}" with title "{t}"'],
        check=False,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )


def build_firmware(qmk_dir: Path | None = None) -> Path:
    qmk = qmk_dir or find_qmk_dir()
    if not qmk:
        raise RuntimeError("Could not find aplus-qmk checkout (set APLUS_QMK or place it at ../aplus-qmk)")
    res = subprocess.run(
        [str(HERE / "build.sh"), str(qmk)],
        cwd=str(HERE.parent),
        capture_output=True,
        text=True,
    )
    if res.returncode != 0:
        tail = (res.stderr or res.stdout).strip().splitlines()[-12:]
        raise RuntimeError("Build failed:\n" + "\n".join(tail))
    return DEFAULT_UF2


def copy_uf2(uf2: Path, vol: Path) -> None:
    dst = vol / uf2.name
    data = uf2.read_bytes()
    try:
        with open(dst, "wb") as f:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
    except OSError as e:
        # RP2040 reboots immediately on the last block, which can raise ENXIO/EIO/ENOENT on flush/close.
        if e.errno not in (errno.ENXIO, errno.EIO, errno.ENOENT, errno.EPIPE):
            raise


def flash_once(
    uf2: Path,
    *,
    do_build: bool = False,
    do_restore: bool = True,
    qmk_dir: Path | None = None,
    log: Any = print,
) -> dict[str, Any]:
    t0 = time.monotonic()
    steps: list[str] = []

    def step(msg: str) -> None:
        steps.append(msg)
        if log:
            log(msg)

    if do_build:
        step("Building firmware...")
        uf2 = build_firmware(qmk_dir)
        step(f"Built {uf2.name}")

    uf2 = uf2.resolve()
    if not uf2.is_file():
        raise FileNotFoundError(f"Firmware file not found: {uf2}")

    backup: dict[str, Any] | None = None
    vol = find_rpi_rp2()

    if vol is None:
        path = find_hid_path()
        if path is None:
            raise RuntimeError(
                "Ploopy A+ not found (and RPI-RP2 is not mounted). Plug it in or hold bottom-left while plugging in."
            )
        with APlusHid(path) as dev:
            if do_restore:
                step("Backing up keymap and macros...")
                backup = dev.read_backup()
                BACKUP_PATH.write_text(json.dumps(backup))
            step("Rebooting A+ into bootloader...")
            try:
                dev.jump_bootloader()
            except PermissionError:
                raise RuntimeError(
                    "Current firmware cannot reboot itself (stock firmware). Unplug A+, hold bottom-left, plug in, then run again."
                )

        step("Waiting for RPI-RP2 drive...")
        deadline = time.monotonic() + 15.0
        while time.monotonic() < deadline:
            vol = find_rpi_rp2()
            if vol is not None:
                break
            time.sleep(0.1)
        if vol is None:
            raise TimeoutError("Timed out waiting for /Volumes/RPI-RP2 to mount")
    else:
        step(f"Found mounted {vol}")

    step(f"Flashing {uf2.name} ({uf2.stat().st_size} bytes) to {vol}...")
    copy_uf2(uf2, vol)

    step("Waiting for A+ to reboot...")
    time.sleep(0.8)
    deadline = time.monotonic() + 15.0
    new_path: bytes | None = None
    while time.monotonic() < deadline:
        if find_rpi_rp2() is None:
            new_path = find_hid_path()
            if new_path is not None:
                break
        time.sleep(0.15)

    restored = False
    if new_path is None:
        step("Flashed (A+ HID did not reappear within 15 s)")
    elif backup is not None and do_restore:
        time.sleep(0.3)
        with APlusHid(new_path) as dev:
            restored = dev.restore_backup(backup)
        step("Restored keymap and macros" if restored else "Skipped restore (different firmware layout)")
    else:
        step("A+ is back online")

    elapsed_ms = int((time.monotonic() - t0) * 1000)
    step(f"Done in {elapsed_ms / 1000:.1f}s")
    return {"ok": True, "steps": steps, "restored": restored, "elapsed_ms": elapsed_ms, "file": uf2.name}


_flash_lock = threading.Lock()
_hid_lock = threading.Lock()
_hid_conn: APlusHid | None = None


def _hid_close() -> None:
    global _hid_conn
    if _hid_conn is not None:
        _hid_conn.close()
        _hid_conn = None


def _hid_cmd(payload: list[int], timeout_ms: int = 1000) -> list[int]:
    global _hid_conn
    with _hid_lock:
        if _hid_conn is None:
            path = find_hid_path()
            if path is None:
                raise RuntimeError("Ploopy A+ not found. Plug it in and try again.")
            _hid_conn = APlusHid(path)
        try:
            return _hid_conn.cmd(payload, timeout_ms=timeout_ms)
        except Exception:
            _hid_close()
            raise


def serve(port: int, qmk_dir: Path | None) -> None:
    site_root = HERE.parent.resolve()
    allowed_files = {DEFAULT_UF2.name: DEFAULT_UF2, STOCK_UF2.name: STOCK_UF2}

    local_hosts = {f"127.0.0.1:{port}", f"localhost:{port}"}
    allowed_origins = {f"http://{host}" for host in local_hosts} | {"https://chowdhuryaj.github.io"}

    class Handler(BaseHTTPRequestHandler):
        def parse_request(self) -> bool:
            if not super().parse_request():
                return False
            origin = self.headers.get("Origin")
            if self.headers.get("Host") not in local_hosts or (origin is not None and origin not in allowed_origins):
                self.send_error(403)
                return False
            return True

        def log_message(self, fmt: str, *args: Any) -> None:
            sys.stderr.write(f"[aplus-app] {fmt % args}\n")

        def _cors(self) -> None:
            origin = self.headers.get("Origin")
            if origin in allowed_origins:
                self.send_header("Access-Control-Allow-Origin", origin)
            self.send_header("Vary", "Origin")
            self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
            self.send_header("Access-Control-Allow-Headers", "Content-Type")
            self.send_header("Access-Control-Allow-Private-Network", "true")

        def _json(self, code: int, body: dict[str, Any]) -> None:
            raw = json.dumps(body).encode()
            self.send_response(code)
            self._cors()
            self.send_header("Content-Type", "application/json")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(raw)))
            self.end_headers()
            self.wfile.write(raw)

        def _serve_static(self, url_path: str) -> None:
            rel = unquote(url_path.lstrip("/")) or "index.html"
            target = (site_root / rel).resolve()
            if rel not in {"index.html", "via.js", "aplus.json", "firmware/aplus-viam.json",
                           "firmware/aplus-viam.uf2", "firmware/ploopy-stock.uf2"} or not target.is_relative_to(site_root) or not target.is_file():
                return self._json(404, {"ok": False, "error": "Not found"})
            ctype = mimetypes.guess_type(target.name)[0] or "application/octet-stream"
            if target.suffix == ".js":
                ctype = "application/javascript; charset=utf-8"
            elif target.suffix == ".html":
                ctype = "text/html; charset=utf-8"
            elif target.suffix == ".json":
                ctype = "application/json; charset=utf-8"
            raw = target.read_bytes()
            self.send_response(200)
            self._cors()
            self.send_header("Content-Type", ctype)
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(raw)))
            self.end_headers()
            self.wfile.write(raw)

        def do_OPTIONS(self) -> None:
            self.send_response(204)
            self._cors()
            self.end_headers()

        def do_GET(self) -> None:
            path = urlsplit(self.path).path
            if path == "/status":
                qmk = qmk_dir or find_qmk_dir()
                return self._json(
                    200,
                    {
                        "ok": True,
                        "connected": find_hid_path() is not None,
                        "rpi_rp2": find_rpi_rp2() is not None,
                        "busy": _flash_lock.locked(),
                        "can_build": qmk is not None,
                        "files": [name for name, p in allowed_files.items() if p.is_file()],
                    },
                )
            self._serve_static(path)

        def do_POST(self) -> None:
            path = urlsplit(self.path).path
            if path == "/hid":
                if _flash_lock.locked():
                    return self._json(409, {"ok": False, "error": "Flash in progress"})
                try:
                    length = int(self.headers.get("Content-Length", "0"))
                    req = json.loads(self.rfile.read(length) or b"{}")
                    cmd = [int(x) & 0xFF for x in req.get("cmd", [])]
                    if not cmd or len(cmd) > 32:
                        return self._json(400, {"ok": False, "error": "Invalid HID command"})
                    timeout_ms = 5000 if cmd[0] in (0x06, 0x10) else 1000
                    res = _hid_cmd(cmd, timeout_ms=timeout_ms)
                    return self._json(200, {"ok": True, "res": res})
                except Exception as e:
                    return self._json(500, {"ok": False, "error": str(e)})
            if path == "/hid/close":
                with _hid_lock:
                    _hid_close()
                return self._json(200, {"ok": True})
            if path != "/flash":
                return self._json(404, {"ok": False, "error": "Not found"})
            if not _flash_lock.acquire(blocking=False):
                return self._json(409, {"ok": False, "error": "Flash already in progress"})
            try:
                with _hid_lock:
                    _hid_close()
                length = int(self.headers.get("Content-Length", "0"))
                req = json.loads(self.rfile.read(length) or b"{}")
                fname = req.get("file", DEFAULT_UF2.name)
                if fname not in allowed_files:
                    return self._json(400, {"ok": False, "error": f"Unknown firmware: {fname}"})
                do_build = bool(req.get("build", False)) and fname == DEFAULT_UF2.name
                do_restore = bool(req.get("restore", True))
                res = flash_once(allowed_files[fname], do_build=do_build, do_restore=do_restore, qmk_dir=qmk_dir)
                self._json(200, res)
            except Exception as e:
                self._json(500, {"ok": False, "error": str(e)})
            finally:
                _flash_lock.release()

    srv = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    print(f"A+ Config desktop server listening on http://127.0.0.1:{port} (Ctrl+C to stop)")
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        srv.server_close()


def main() -> int:
    ap = argparse.ArgumentParser(description="One-click flasher for the Ploopy A+")
    ap.add_argument("--build", "-b", action="store_true", help="Build aplus-viam.uf2 first")
    ap.add_argument("--stock", action="store_true", help="Flash ploopy-stock.uf2 instead of custom firmware")
    ap.add_argument("--uf2", type=Path, help="Path to a .uf2 file to flash")
    ap.add_argument("--qmk", type=Path, help="Path to aplus-qmk checkout (for --build)")
    ap.add_argument("--no-restore", action="store_true", help="Do not restore keymap/macros after flashing")
    ap.add_argument("--notify", action="store_true", help="Show macOS notification on completion/error")
    ap.add_argument("--serve", action="store_true", help="Run localhost helper for the web configurator")
    ap.add_argument("--port", type=int, default=DEFAULT_PORT, help=f"Helper port (default {DEFAULT_PORT})")
    args = ap.parse_args()

    if args.serve:
        serve(args.port, args.qmk)
        return 0

    uf2 = args.uf2 or (STOCK_UF2 if args.stock else DEFAULT_UF2)
    try:
        res = flash_once(
            uf2,
            do_build=args.build,
            do_restore=not args.no_restore,
            qmk_dir=args.qmk,
        )
        if args.notify:
            extra = " (keymap restored)" if res["restored"] else ""
            notify("Ploopy A+ Flashed", f"{res['file']} in {res['elapsed_ms'] / 1000:.1f}s{extra}")
        return 0
    except Exception as e:
        print(f"Error: {e}", file=sys.stderr)
        if args.notify:
            notify("Ploopy A+ Flash Failed", str(e))
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
