#!/usr/bin/env python3
"""One-click flasher and optional local companion server for the Ploopy A+.

Usage:
  ./firmware/flash.py              # Back up keymap/macros, reboot to RPI-RP2, copy aplus-viam.uf2, wait & restore
  ./firmware/flash.py --build      # Build firmware/aplus-viam.uf2 first, then flash
  ./firmware/flash.py --stock      # Flash firmware/ploopy-stock.uf2
  ./firmware/flash.py --serve      # Run localhost companion server (127.0.0.1:18427) for the web configurator
  ./firmware/flash.py --restore    # Write the newest firmware/backups/backup-*.json back to the A+ (or --restore FILE)
"""

from __future__ import annotations

import argparse
import errno
import hmac
import json
import mimetypes
import os
import signal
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
CUSTOM_ROWS = 2
MAX_CUSTOM_ROWS = 4

HERE = Path(__file__).resolve().parent
DEFAULT_UF2 = HERE / "aplus-viam.uf2"
STOCK_UF2 = HERE / "ploopy-stock.uf2"
BACKUP_DIR = HERE / "backups"
BACKUP_GLOB = "backup-" + "[0-9]" * 8 + "-" + "[0-9]" * 6 + ".json"
BACKUP_KEEP = 10
LEGACY_BACKUP = HERE / ".last-backup.json"  # single-file backup written before the rolling ones
DEFAULT_PORT = 18427
MAX_BODY = 64 * 1024
RECORD_DIR = HERE / "recordings"  # ball gesture recordings from the page, ignored by git
MAX_RECORDING = 8 * 1024 * 1024
RECORD_KINDS = {"cw", "ccw", "up", "down", "left", "right", "ordinary"}
# Leading bytes of a VIA reply (command id included) that echo the request: value id, offset and size, layer/row/col.
ECHO_LEN = {0x02: 2, 0x03: 2, 0x04: 4, 0x05: 4, 0x07: 3, 0x08: 3, 0x09: 2,
            0x0E: 4, 0x0F: 4, 0x12: 4, 0x13: 4, 0x14: 3, 0x15: 3}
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


def save_backup(backup: dict[str, Any]) -> Path:
    """Write backup-YYYYMMDD-HHMMSS.json and keep the newest BACKUP_KEEP."""
    BACKUP_DIR.mkdir(exist_ok=True)
    BACKUP_DIR.chmod(0o700)  # macros can hold passwords
    path = BACKUP_DIR / time.strftime("backup-%Y%m%d-%H%M%S.json")
    tmp = path.with_suffix(".tmp")
    tmp.touch(0o600)
    tmp.write_text(json.dumps(backup))
    tmp.replace(path)
    for old in sorted(BACKUP_DIR.glob(BACKUP_GLOB))[:-BACKUP_KEEP]:
        old.unlink()
    return path


def save_recording(rec: dict[str, Any]) -> Path:
    """Write one recording session. Rebuilt from checked numbers, so nothing but ball movement can get in."""
    def num(v: Any, lo: float, hi: float) -> float:
        if isinstance(v, bool) or not isinstance(v, (int, float)) or not lo <= v <= hi:
            raise ValueError("Recording has a bad number")
        return v

    session = rec.get("session")
    if not isinstance(session, str) or len(session) != 15 or session[8] != "-" or not (session[:8] + session[9:]).isdecimal():
        raise ValueError("Recording has a bad session name")
    if not session.isascii() or not isinstance(rec.get("tries"), list) or len(rec["tries"]) > 200:
        raise ValueError("Recording has a bad list of tries")
    out: dict[str, Any] = {"format": "aplus-gesture-recording", "version": 1, "session": session, "dpi": num(rec.get("dpi"), 100, 12000),
                           "profile": [num(x, 0, 255) for x in rec.get("profile", [])[:14]], "tries": []}
    for flag in ("raw_profile", "raw_macos", "left_handed", "invert_x", "invert_y", "demo"):
        out[flag] = rec.get(flag) is True
    for t in rec["tries"]:
        if not isinstance(t, dict) or t.get("kind") not in RECORD_KINDS:
            raise ValueError("Recording has an unknown gesture")
        cols = [t.get(k) for k in ("t", "x", "y")]
        if not all(isinstance(c, list) and len(c) == len(cols[0]) <= 200_000 for c in cols):
            raise ValueError("Recording has bad samples")
        out["tries"].append({"kind": t["kind"], "t": [num(v, 0, 1e6) for v in cols[0]], "x": [num(v, -40000, 40000) for v in cols[1]],
                             "y": [num(v, -40000, 40000) for v in cols[2]],
                             "device": {k: num((t.get("device") or {}).get(k, 0), 0, 2**32) for k in ("travel", "peak", "radius")}})
    RECORD_DIR.mkdir(exist_ok=True)
    RECORD_DIR.chmod(0o700)
    path = RECORD_DIR / f"gestures-{session}.json"
    tmp = path.with_suffix(".tmp")
    tmp.touch(0o600)
    tmp.write_text(json.dumps(out, separators=(",", ":")))
    tmp.replace(path)
    return path


def latest_backup() -> Path | None:
    found = sorted(BACKUP_DIR.glob(BACKUP_GLOB))
    return found[-1] if found else LEGACY_BACKUP if LEGACY_BACKUP.is_file() else None


def check_backup(backup: Any) -> None:
    """Raise ValueError unless this is a backup restore_backup can write without corrupting the A+."""
    def is_bytes(v: Any) -> bool:
        return isinstance(v, list) and all(type(x) is int and 0 <= x <= 255 for x in v)

    if not isinstance(backup, dict):
        raise ValueError("Backup is not a JSON object")
    if type(backup.get("custom")) is not bool:
        raise ValueError("Backup has no 'custom' flag")
    for key, top in (("layers", LAYERS), ("rows", MAX_CUSTOM_ROWS)):
        if type(backup.get(key)) is not int or not 1 <= backup[key] <= top:
            raise ValueError(f"Backup has a bad '{key}' value")
    for key in ("keymap_bytes", "macro_bytes"):
        if not is_bytes(backup.get(key)):
            raise ValueError(f"Backup '{key}' is not a list of bytes")
    if len(backup["keymap_bytes"]) % 2:
        raise ValueError("Backup keymap has an odd number of bytes (truncated file?)")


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
        # Another program on the same A+ (a VIA tab) has its replies delivered to us too, so the first byte is not
        # enough: a 0x12 reply for a different offset would be taken as ours.
        echo = pkt[2 : 1 + ECHO_LEN.get(cmd_id, 1)]
        refused: list[int] | None = None
        while True:
            rem = int((deadline - time.monotonic()) * 1000)
            if rem <= 0:
                if refused is not None:
                    # QMK leaves a refused command's bytes untouched. A firmware that does not still has its
                    # refusal reported, after the timeout, instead of a "no reply" error.
                    return refused
                raise TimeoutError(f"No HID reply for command 0x{cmd_id:02X}")
            r = self.dev.read(32, timeout_ms=min(rem, 250))
            if not r or r[0] not in (cmd_id, 0xFF):
                continue
            if list(r[1 : 1 + len(echo)]) == echo:
                return list(r)
            if r[0] == 0xFF:
                refused = list(r)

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
        return True, (2 if ver >= 11 else 4 if ver >= 6 else 3)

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
        check_backup(backup)
        custom, rows = self.detect_rows()
        if custom != backup["custom"]:
            return False

        src_rows = backup["rows"]
        src_layers = backup["layers"]
        dst_layers = min(self.check([0x11])[1], LAYERS)
        layers = min(src_layers, dst_layers)
        km_bytes: list[int] = backup["keymap_bytes"]
        ver = self.check([0x08, 0, 130])[3] if custom else 0
        if rows != src_rows or dst_layers != src_layers:
            # Map rows across firmware generations: v1-v10 stored knobs on row 2, v11 stores knobs on row 1.
            src_stride = src_rows * COLS * 2
            dst_stride = rows * COLS * 2
            row_bytes = COLS * 2
            remapped: list[int] = []
            for l in range(dst_layers):
                if l >= src_layers:
                    remapped.extend([0] * dst_stride)
                    continue
                layer_src = km_bytes[l * src_stride : (l + 1) * src_stride]
                if src_rows >= 3 and rows == 2:
                    row0 = layer_src[:row_bytes]
                    row_knobs = layer_src[2 * row_bytes : 3 * row_bytes]
                    remapped.extend(row0 + [0] * (row_bytes - len(row0)))
                    remapped.extend(row_knobs + [0] * (row_bytes - len(row_knobs)))
                elif src_rows == 2 and rows >= 3:
                    row0 = layer_src[:row_bytes]
                    row_knobs = layer_src[row_bytes : 2 * row_bytes]
                    remapped.extend(row0 + [0] * (row_bytes - len(row0)))
                    remapped.extend([0] * row_bytes)
                    remapped.extend(row_knobs + [0] * (row_bytes - len(row_knobs)))
                    remapped.extend([0] * (dst_stride - 3 * row_bytes))
                else:
                    copy_n = min(src_stride, dst_stride)
                    chunk = layer_src[:copy_n]
                    remapped.extend(chunk + [0] * (dst_stride - len(chunk)))
            km_bytes = remapped

        if custom and ver >= 9:
            # Older custom images used separate drag keys and a manual task switcher.
            remap = {1: 0x5700, 2: 0x5700, 3: 0x5700, 5: 0x7E45, 6: 0x7E46,
                     **dict.fromkeys(range(16, 27), 0)}
            if ver >= 11:
                remap.update({0x09: 0, 0x0A: 0, 0x0D: 0, 0x0E: 0, 0x0F: 0, 0x1B: 0})
            km_bytes = km_bytes.copy()
            for i in range(0, len(km_bytes), 2):
                code = (km_bytes[i] << 8) | km_bytes[i + 1]
                if km_bytes[i] == 0x7E and km_bytes[i + 1] in remap:
                    km_bytes[i:i + 2] = remap[km_bytes[i + 1]].to_bytes(2, "big")
                elif ver >= 11 and dst_layers == 1 and (
                    0x4000 <= code < 0x5000 or 0x5200 <= code < 0x52A0 or 0x52C0 <= code < 0x5300
                ):
                    km_bytes[i:i + 2] = b"\x00\x00"

        for off in range(0, len(km_bytes), CHUNK):
            part = km_bytes[off : off + CHUNK]
            self.check([0x13, off >> 8, off & 0xFF, len(part), *part])

        macro_bytes: list[int] = backup["macro_bytes"]
        if macro_bytes:
            s = self.check([0x0D])
            macro_size = (s[1] << 8) | s[2]
            ends = [i for i, b in enumerate(macro_bytes) if b == 0][: backup["macro_count"]]
            if len(ends) == backup["macro_count"]:
                macro_bytes = macro_bytes[: ends[-1] + 1]  # reads come in chunks: drop what follows the last macro
            if len(macro_bytes) > macro_size:
                raise RuntimeError(f"Restored the keymap but not the macros: they need {len(macro_bytes)} bytes and "
                                   f"this firmware has {macro_size}. They are still in the backup file.")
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
                step(f"Saved {save_backup(backup).name}")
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


def restore_file(path: Path | None = None, log: Any = print) -> bool:
    """--restore: write a saved backup (the newest when no file is given) to the connected A+."""
    path = path or latest_backup()
    if path is None:
        raise FileNotFoundError(f"No backup found in {BACKUP_DIR}")
    backup = json.loads(path.read_text())
    check_backup(backup)
    hid_path = find_hid_path()
    if hid_path is None:
        raise RuntimeError("Ploopy A+ not found. Plug it in and try again.")
    with APlusHid(hid_path) as dev:
        restored = dev.restore_backup(backup)
    log(f"Restored {path.name}" if restored else f"Skipped {path.name}: it is from a different firmware layout")
    return restored


_flash_lock = threading.Lock()  # one flash at a time; taken before _hid_lock
_hid_lock = threading.Lock()  # guards _hid_conn; a flash holds it from start to finish so /hid cannot reopen the A+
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


def make_server(port: int, qmk_dir: Path | None = None, token: str | None = None) -> ThreadingHTTPServer:
    """The helper on 127.0.0.1:port (0 picks a free port). token: per-launch secret for callers that send no Origin."""
    site_root = HERE.parent.resolve()
    allowed_files = {DEFAULT_UF2.name: DEFAULT_UF2, STOCK_UF2.name: STOCK_UF2}

    class Handler(BaseHTTPRequestHandler):
        def parse_request(self) -> bool:
            if not super().parse_request():
                return False
            # Host must be this machine (DNS rebinding). An Origin, if sent, must be this server too: no other
            # site, the hosted page included, gets CORS headers or any access to the helper.
            hosts = {f"{name}:{self.server.server_port}" for name in ("127.0.0.1", "localhost")}
            origin = self.headers.get("Origin")
            if self.headers.get("Host") not in hosts or (origin is not None and origin not in {f"http://{h}" for h in hosts}):
                self.send_error(403)
                return False
            return True

        def log_message(self, fmt: str, *args: Any) -> None:
            sys.stderr.write(f"[aplus-app] {fmt % args}\n")

        def _token_ok(self) -> bool:
            sent = self.headers.get("Authorization", "")
            return bool(token) and hmac.compare_digest(sent.encode(), f"Bearer {token}".encode())

        def _may_write(self) -> bool:
            # Browsers send Origin on every POST, so a page must be the helper's own page.
            # Callers that send no Origin (scripts, the macOS app) need the per-launch token.
            return self.headers.get("Origin") == f"http://{self.headers.get('Host')}" or self._token_ok()

        def _json(self, code: int, body: dict[str, Any]) -> None:
            raw = json.dumps(body).encode()
            self.send_response(code)
            self.send_header("Content-Type", "application/json")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(raw)))
            self.end_headers()
            self.wfile.write(raw)

        def _body(self, limit: int = MAX_BODY) -> dict[str, Any] | None:
            """The request's JSON object. Replies 400 or 413 itself and returns None when the body is not acceptable."""
            try:
                length = int(self.headers.get("Content-Length") or 0)
            except ValueError:
                length = -1
            if length < 0:
                self._json(400, {"ok": False, "error": "Invalid Content-Length"})
                return None
            if length > limit:
                self._json(413, {"ok": False, "error": f"Request body over {limit} bytes"})
                return None
            try:
                req = json.loads(self.rfile.read(length) or b"{}")
            except ValueError:
                req = None
            if not isinstance(req, dict):
                self._json(400, {"ok": False, "error": "Body must be a JSON object"})
                return None
            return req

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
            self.send_header("Content-Type", ctype)
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(raw)))
            self.end_headers()
            self.wfile.write(raw)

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
                        "can_record": True,
                        "files": [name for name, p in allowed_files.items() if p.is_file()],
                        "token_ok": self._token_ok(),  # lets the macOS app tell the helper it started from another one
                    },
                )
            self._serve_static(path)

        def do_POST(self) -> None:
            path = urlsplit(self.path).path
            if path == "/record":
                if self.headers.get("Origin") != f"http://{self.headers.get('Host')}":  # the page itself only, no token
                    return self._json(403, {"ok": False, "error": "Only the helper's own page may do this"})
                rec = self._body(MAX_RECORDING)
                if rec is None:
                    return
                try:
                    return self._json(200, {"ok": True, "file": save_recording(rec).name})
                except (ValueError, TypeError, AttributeError) as e:
                    return self._json(400, {"ok": False, "error": str(e)})
            if path not in ("/hid", "/hid/close", "/flash"):
                return self._json(404, {"ok": False, "error": "Not found"})
            if not self._may_write():
                return self._json(403, {"ok": False, "error": "Only the helper's own page or its token may do this"})
            req = self._body()
            if req is None:
                return
            if path == "/flash":
                return self._flash(req)
            if _flash_lock.locked():
                return self._json(409, {"ok": False, "error": "Flash in progress"})
            if path == "/hid/close":
                with _hid_lock:
                    _hid_close()
                return self._json(200, {"ok": True})
            try:
                cmd = [int(x) & 0xFF for x in req.get("cmd") or []]  # masked, as the page's Uint8Array does for WebHID
            except (TypeError, ValueError):
                cmd = []
            if not cmd or len(cmd) > 32:
                return self._json(400, {"ok": False, "error": "Invalid HID command"})
            try:
                res = _hid_cmd(cmd, timeout_ms=5000 if cmd[0] in (0x06, 0x10) else 1000)
                return self._json(200, {"ok": True, "res": res})
            except Exception as e:
                return self._json(500, {"ok": False, "error": str(e)})

        def _flash(self, req: dict[str, Any]) -> None:
            fname = req.get("file", DEFAULT_UF2.name)
            if not isinstance(fname, str) or fname not in allowed_files:
                return self._json(400, {"ok": False, "error": f"Unknown firmware: {fname}"})
            if not _flash_lock.acquire(blocking=False):
                return self._json(409, {"ok": False, "error": "Flash already in progress"})
            try:
                # Held until the flash and restore are done: a /hid request that got past the busy check waits
                # here instead of reopening the A+ while it is being flashed.
                with _hid_lock:
                    _hid_close()
                    do_build = bool(req.get("build", False)) and fname == DEFAULT_UF2.name
                    do_restore = bool(req.get("restore", True))
                    res = flash_once(allowed_files[fname], do_build=do_build, do_restore=do_restore, qmk_dir=qmk_dir)
                status = 200
            except Exception as e:
                status, res = 500, {"ok": False, "error": str(e)}
            finally:
                _flash_lock.release()
            self._json(status, res)  # after the release: a page that retries at once must not get "already in progress"

    return ThreadingHTTPServer(("127.0.0.1", port), Handler)


def serve(port: int, qmk_dir: Path | None, token: str | None = None, watch_stdin: bool = False) -> None:
    srv = make_server(port, qmk_dir, token)
    print(f"A+ Config desktop server listening on http://127.0.0.1:{srv.server_port} (Ctrl+C to stop)")

    def stop(*_: Any) -> None:
        raise KeyboardInterrupt

    signal.signal(signal.SIGTERM, stop)  # the app quitting: leave through the cleanup below
    def stop_at_stdin_eof() -> None:
        # os.read, not sys.stdin: a thread blocked inside sys.stdin's lock makes Python abort (SIGABRT) at exit.
        while os.read(0, 4096):
            pass
        srv.shutdown()

    if watch_stdin:
        # The app holds our stdin pipe open for as long as it lives, so end-of-file means it is gone, crash included.
        threading.Thread(target=stop_at_stdin_eof, daemon=True).start()
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        srv.server_close()
        _flash_lock.acquire(timeout=60)  # let a running flash and restore finish
        _hid_close()


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="One-click flasher for the Ploopy A+")
    ap.add_argument("--build", "-b", action="store_true", help="Build aplus-viam.uf2 first")
    ap.add_argument("--stock", action="store_true", help="Flash ploopy-stock.uf2 instead of custom firmware")
    ap.add_argument("--uf2", type=Path, help="Path to a .uf2 file to flash")
    ap.add_argument("--qmk", type=Path, help="Path to aplus-qmk checkout (for --build)")
    ap.add_argument("--no-restore", action="store_true", help="Do not restore keymap/macros after flashing")
    ap.add_argument("--restore", nargs="?", type=Path, const=Path(), metavar="FILE",
                    help="Write a saved backup to the A+ and exit (default: the newest in firmware/backups)")
    ap.add_argument("--notify", action="store_true", help="Show macOS notification on completion/error")
    ap.add_argument("--serve", action="store_true", help="Run localhost helper for the web configurator")
    ap.add_argument("--port", type=int, default=DEFAULT_PORT, help=f"Helper port (default {DEFAULT_PORT})")
    ap.add_argument("--exit-with-parent", action="store_true",
                    help="With --serve: stop when stdin closes (the macOS app holds it open while it runs)")
    args = ap.parse_args(argv)

    if args.serve:
        # APLUS_TOKEN: the macOS app's per-launch secret, passed in the environment so it stays out of `ps`.
        serve(args.port, args.qmk, token=os.environ.get("APLUS_TOKEN") or None, watch_stdin=args.exit_with_parent)
        return 0

    if args.restore is not None:
        try:
            restore_file(args.restore if args.restore != Path() else None)
            return 0
        except Exception as e:
            print(f"Error: {e}", file=sys.stderr)
            return 1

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
