"""python3 -m pytest firmware/test_flash.py -q

flash.py against a fake A+. No hardware, and the helper only ever listens on a free port the OS picks (never 18427,
which the real A+ Config app may be using).
"""

from __future__ import annotations

import http.client
import json
import os
import re
import signal
import subprocess
import sys
import tempfile
import threading
import time
import types
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import flash  # noqa: E402

KEYMAP_SIZE = 1 * flash.CUSTOM_ROWS * flash.COLS * 2  # custom firmware v11+: 1 layer x 2 rows = 32 bytes
MACRO_SIZE = 2591


class FakeAPlus:
    """The A+ as flash.py sees it: Raw HID with enough of VIA to back up, restore and reboot."""

    def __init__(self, custom: bool = True, version: int = 11, layers: int | None = None, rows: int | None = None):
        self.custom, self.version = custom, version
        self.layers = layers if layers is not None else (1 if (custom and version >= 11) else flash.LAYERS)
        self.rows = rows if rows is not None else (1 if not custom else 2 if version >= 11 else 4 if version >= 6 else 3)
        self.present = True  # shows up in hid.enumerate
        self.bootloader = False  # RPI-RP2 drive mounted
        self.keymap = bytearray(b for i in range(self.layers * self.rows * flash.COLS) for b in (0x00, (i * 7) % 200))
        self.macros = bytearray(MACRO_SIZE)
        self.macros[:3] = b"hi\0"
        self.opens = 0
        self.sent: list[list[int]] = []  # every command written
        self.noise: list[list[int]] = []  # replies meant for another program, delivered before ours
        self.silent = False  # never reply
        self.mangle_refusal = False  # refuse without echoing the request (not what QMK does)
        self.queue: list[list[int]] = []

    def hid_module(self) -> types.SimpleNamespace:
        info = {"usage_page": flash.USAGE_PAGE, "usage": flash.USAGE, "path": b"fake-aplus"}
        return types.SimpleNamespace(enumerate=lambda vid, pid: [info] if self.present else [], device=lambda: FakeDevice(self))

    def wrote(self, command: int) -> list[list[int]]:
        return [c for c in self.sent if c[0] == command]

    def reply(self, d: list[int]) -> list[int]:
        r = list(d)
        off, n = d[1] << 8 | d[2], d[3]
        if d[0] == 0x01:
            r[1:3] = [0, 13]
        elif d[0] == 0x08 and self.custom and d[1] == 0 and d[2] in (130, 232):
            r[3:5] = [self.version, 0] if d[2] == 130 else [0, 24]
        elif d[0] == 0x0B and self.custom:
            self.bootloader, self.present = True, False
        elif d[0] == 0x0C:
            r[1] = 16
        elif d[0] == 0x0D:
            r[1:3] = [MACRO_SIZE >> 8, MACRO_SIZE & 0xFF]
        elif d[0] == 0x0E:
            r[4 : 4 + n] = self.macros[off : off + n]
        elif d[0] == 0x0F:
            self.macros[off : off + n] = bytes(d[4 : 4 + n])
        elif d[0] == 0x11:
            r[1] = self.layers
        elif d[0] == 0x12:
            r[4 : 4 + n] = self.keymap[off : off + n]
        elif d[0] == 0x13:
            self.keymap[off : off + n] = bytes(d[4 : 4 + n])
        else:
            r[0] = 0xFF
            if self.mangle_refusal:
                r[1:] = [0] * 31
        return r


class FakeDevice:
    """Stands in for hid.device()."""

    def __init__(self, aplus: FakeAPlus):
        self.aplus = aplus

    def open_path(self, path: bytes) -> None:
        self.aplus.opens += 1
        self.aplus.queue.clear()

    def close(self) -> None:
        pass

    def error(self) -> str:
        return ""

    def write(self, pkt: list[int]) -> int:
        assert len(pkt) == 33 and pkt[0] == 0, "report id 0 plus 32 bytes"
        self.aplus.sent.append(pkt[1:])
        if not self.aplus.silent:
            self.aplus.queue += [n + [0] * (32 - len(n)) for n in self.aplus.noise] + [self.aplus.reply(pkt[1:])]
            self.aplus.noise = []
        return len(pkt)

    def read(self, size: int, timeout_ms: int = 0) -> list[int]:
        if self.aplus.queue:
            return self.aplus.queue.pop(0)
        time.sleep(0.005)
        return []


def backup_of(aplus: FakeAPlus, **changes) -> dict:
    b = {"ts": 0, "custom": aplus.custom, "layers": aplus.layers, "rows": aplus.rows,
         "keymap_bytes": list(aplus.keymap), "macro_count": 16, "macro_bytes": list(aplus.macros[:28])}
    return {**b, **changes}


class FlashCase(unittest.TestCase):
    def setUp(self) -> None:
        self.aplus = FakeAPlus()
        self.tmp = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(mock.patch.object(flash, "hid", self.aplus.hid_module()))
        self.enterContext(mock.patch.object(flash, "BACKUP_DIR", self.tmp / "backups"))
        self.enterContext(mock.patch.object(flash, "LEGACY_BACKUP", self.tmp / ".last-backup.json"))
        self.addCleanup(flash._hid_close)

    def write_backup(self, name: str, backup: dict) -> Path:
        flash.BACKUP_DIR.mkdir(exist_ok=True)
        path = flash.BACKUP_DIR / name
        path.write_text(json.dumps(backup))
        return path

    def open(self) -> flash.APlusHid:
        dev = flash.APlusHid(flash.find_hid_path())
        self.addCleanup(dev.close)
        return dev


class BackupTests(FlashCase):
    def test_keeps_the_newest_ten(self) -> None:
        stamps = iter(f"backup-20261217-12{i:02d}00.json" for i in range(13))
        flash.BACKUP_DIR.mkdir()
        mine = [flash.BACKUP_DIR / "backup-before-surgery.json", flash.BACKUP_DIR / "notes.json"]
        for f in mine:
            f.write_text("{}")
        with mock.patch.object(flash.time, "strftime", lambda fmt: next(stamps)):
            paths = [flash.save_backup({"n": i}) for i in range(13)]

        kept = sorted(flash.BACKUP_DIR.glob(flash.BACKUP_GLOB))
        self.assertEqual(kept, paths[3:], "exactly the 10 newest stay")
        self.assertEqual(json.loads(paths[-1].read_text()), {"n": 12})
        self.assertTrue(all(f.is_file() for f in mine), "only timestamped backups are pruned")
        self.assertEqual(list(flash.BACKUP_DIR.glob("*.tmp")), [])
        self.assertEqual(flash.latest_backup(), paths[-1])

    def test_only_the_owner_can_read_backups(self) -> None:
        path = flash.save_backup({"macro_bytes": [1]})  # macros can hold passwords
        self.assertEqual((path.stat().st_mode & 0o777, path.parent.stat().st_mode & 0o777), (0o600, 0o700))

    def test_recordings_hold_ball_movement_only(self) -> None:
        with tempfile.TemporaryDirectory() as d, mock.patch.object(flash, "RECORD_DIR", Path(d) / "rec"):
            ok = {"session": "20261225-180000", "dpi": 800, "profile": [20] * 14, "keys": "secret", "raw_macos": True,
                  "tries": [{"kind": "cw", "t": [0, 1.5], "x": [1, -2], "y": [0, 3], "device": {"travel": 5}, "text": "secret"}]}
            path = flash.save_recording(ok)
            self.assertNotIn("secret", path.read_text())
            self.assertEqual((path.stat().st_mode & 0o777, path.parent.stat().st_mode & 0o777), (0o600, 0o700))
            for bad in ({"session": "../../x"}, {"session": "20261225-18000/"}, {"tries": [{"kind": "x"}]}, {"tries": [{"kind": "cw", "t": ["a"], "x": [1], "y": [1]}]},
                        {"tries": [{"kind": "cw", "t": [1, 2], "x": [1], "y": [1]}]}, {"dpi": "x"}, {"tries": None}):
                with self.assertRaises((ValueError, TypeError)):
                    flash.save_recording({**ok, **bad})
            self.assertEqual(len(list(path.parent.iterdir())), 1)

    def test_real_name_is_timestamped(self) -> None:
        self.assertRegex(flash.save_backup({}).name, r"^backup-\d{8}-\d{6}\.json$")

    def test_latest_falls_back_to_the_old_single_file(self) -> None:
        self.assertIsNone(flash.latest_backup())
        flash.LEGACY_BACKUP.write_text("{}")
        self.assertEqual(flash.latest_backup(), flash.LEGACY_BACKUP)
        newer = self.write_backup("backup-20261217-090000.json", {})
        self.assertEqual(flash.latest_backup(), newer)

    def test_flash_saves_a_backup_and_restores_it(self) -> None:
        before = bytes(self.aplus.keymap)
        uf2 = self.tmp / "aplus-viam.uf2"
        uf2.write_bytes(b"UF2")
        volume = self.tmp / "RPI-RP2"

        def new_firmware(_uf2: Path, _vol: Path) -> None:  # flashing wipes the keymap and reboots the A+
            self.aplus.keymap[:] = bytes(KEYMAP_SIZE)
            self.aplus.macros[:] = bytes(MACRO_SIZE)
            self.aplus.bootloader, self.aplus.present = False, True

        with mock.patch.object(flash, "find_rpi_rp2", lambda: volume if self.aplus.bootloader else None), \
                mock.patch.object(flash, "copy_uf2", new_firmware):
            res = flash.flash_once(uf2, log=None)

        self.assertTrue(res["restored"])
        self.assertEqual(bytes(self.aplus.keymap), before)
        self.assertEqual(bytes(self.aplus.macros[:3]), b"hi\0")
        (saved,) = flash.BACKUP_DIR.iterdir()
        self.assertRegex(saved.name, r"^backup-\d{8}-\d{6}\.json$")
        self.assertEqual(json.loads(saved.read_text())["keymap_bytes"], list(before))
        self.assertIn(f"Saved {saved.name}", res["steps"])


class RestoreTests(FlashCase):
    def setUp(self) -> None:
        super().setUp()
        self.old = backup_of(self.aplus, keymap_bytes=[1, 2] * (KEYMAP_SIZE // 2))
        self.new = backup_of(self.aplus, keymap_bytes=[3, 4] * (KEYMAP_SIZE // 2), macro_bytes=list(b"yo\0"))
        self.old_path = self.write_backup("backup-20261216-080000.json", self.old)
        self.new_path = self.write_backup("backup-20261217-080000.json", self.new)

    def test_restore_without_a_file_uses_the_newest(self) -> None:
        self.assertEqual(flash.main(["--restore"]), 0)
        self.assertEqual(list(self.aplus.keymap), self.new["keymap_bytes"])
        self.assertEqual(bytes(self.aplus.macros[:3]), b"yo\0")

    def test_macros_that_no_longer_fit_are_reported(self) -> None:
        # v22 has less macro space than v20/v21. A backup rounded up to whole chunks must still fit.
        text = list(b"x" * (MACRO_SIZE - 16)) + [0] * 16
        fits = self.write_backup("fits.json", backup_of(self.aplus, macro_bytes=text + [7] * 9))
        self.assertTrue(flash.restore_file(fits, log=lambda _: None))
        self.assertEqual(list(self.aplus.macros), text)
        big = self.write_backup("big.json", backup_of(self.aplus, macro_bytes=[120] + text))
        with self.assertRaisesRegex(RuntimeError, "not the macros: they need 2592 bytes"):
            flash.restore_file(big, log=lambda _: None)

    def test_restore_with_a_file_uses_that_file(self) -> None:
        self.assertEqual(flash.main(["--restore", str(self.old_path)]), 0)
        self.assertEqual(list(self.aplus.keymap), self.old["keymap_bytes"])

    def test_restore_still_converts_retired_keys(self) -> None:  # the loop that used to index past the end
        self.write_backup("backup-20261218-080000.json", backup_of(self.aplus, keymap_bytes=[0x7E, 0x05] * (KEYMAP_SIZE // 2)))
        self.assertEqual(flash.main(["--restore"]), 0)
        self.assertEqual(list(self.aplus.keymap[:4]), [0x7E, 0x45, 0x7E, 0x45])

    def test_v10_to_v11_maps_row2_knobs_to_row1_and_zeros_retired(self) -> None:
        # 8 layers x 4 rows x 8 cols x 2 bytes = 512 bytes
        row0 = [0x00, 0xD1, 0x7E, 0x1B, 0x7E, 0x09, 0x7E, 0x0D, 0x57, 0x00, 0x52, 0x62, 0x52, 0x21, 0x41, 0x04]
        row1_flicks = [0x00, 0x4F] * 8
        row2_knobs = [0x00, 0xD9, 0x00, 0xDA, 0x00, 0xA9, 0x00, 0xAA, 0, 0, 0, 0, 0, 0, 0, 0]
        row3_ball = [0x00, 0x50] * 8
        layer0 = row0 + row1_flicks + row2_knobs + row3_ball
        other_layers = [0x00, 0x04] * (7 * 32)
        v10_backup = {"ts": 0, "custom": True, "layers": 8, "rows": 4,
                      "keymap_bytes": layer0 + other_layers, "macro_count": 16, "macro_bytes": list(b"v10\0")}
        flash.check_backup(v10_backup)
        self.assertTrue(self.open().restore_backup(v10_backup))
        # AP_FLICK (7E1B), Sniper B (7E09), PMW_CCW (7E0D), TG(2) (5262), MO(1) (5221), LT(1,KC_A) (4104) zeroed
        self.assertEqual(list(self.aplus.keymap[:16]),
                         [0x00, 0xD1, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x57, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00])
        self.assertEqual(list(self.aplus.keymap[16:32]), row2_knobs)
        self.assertEqual(bytes(self.aplus.macros[:4]), b"v10\0")

    def test_v11_to_v10_downgrade_maps_row1_knobs_to_row2(self) -> None:
        v10 = FakeAPlus(custom=True, version=10)
        self.enterContext(mock.patch.object(flash, "hid", v10.hid_module()))
        row0 = [0x00, 0xD1] * 8
        row_knobs = [0x00, 0xD9, 0x00, 0xDA, 0x00, 0xA9, 0x00, 0xAA, 0, 0, 0, 0, 0, 0, 0, 0]
        v11_backup = {"ts": 0, "custom": True, "layers": 1, "rows": 2,
                      "keymap_bytes": row0 + row_knobs, "macro_count": 16, "macro_bytes": list(b"v11\0")}
        self.assertTrue(self.open().restore_backup(v11_backup))
        self.assertEqual(list(v10.keymap[0:16]), row0)
        self.assertEqual(list(v10.keymap[16:32]), [0] * 16)
        self.assertEqual(list(v10.keymap[32:48]), row_knobs)

    def test_v12_detection_and_layout(self) -> None:
        v12 = FakeAPlus(custom=True, version=12)
        self.enterContext(mock.patch.object(flash, "hid", v12.hid_module()))
        d = self.open()
        self.assertEqual(d.detect_rows(), (True, 2))
        self.assertEqual(d.check([0x08, 0, 130])[3], 12)
        self.assertEqual(d.check([0x11])[1], 1)

    def test_v13_detection_and_layout(self) -> None:
        v13 = FakeAPlus(custom=True, version=13)
        self.enterContext(mock.patch.object(flash, "hid", v13.hid_module()))
        d = self.open()
        self.assertEqual(d.detect_rows(), (True, 2))
        self.assertEqual(d.check([0x08, 0, 130])[3], 13)
        self.assertEqual(d.check([0x11])[1], 1)

    def test_v14_detection_and_layout(self) -> None:
        v14 = FakeAPlus(custom=True, version=14)
        self.enterContext(mock.patch.object(flash, "hid", v14.hid_module()))
        d = self.open()
        self.assertEqual(d.detect_rows(), (True, 2))
        self.assertEqual(d.check([0x08, 0, 130])[3], 14)
        self.assertEqual(d.check([0x11])[1], 1)

    def test_v15_detection_and_layout(self) -> None:
        v15 = FakeAPlus(custom=True, version=15)
        self.enterContext(mock.patch.object(flash, "hid", v15.hid_module()))
        d = self.open()
        self.assertEqual(d.detect_rows(), (True, 2))
        self.assertEqual(d.check([0x08, 0, 130])[3], 15)
        self.assertEqual(d.check([0x11])[1], 1)

    def test_v16_detection_and_layout(self) -> None:
        v16 = FakeAPlus(custom=True, version=16)
        self.enterContext(mock.patch.object(flash, "hid", v16.hid_module()))
        d = self.open()
        self.assertEqual(d.detect_rows(), (True, 2))
        self.assertEqual(d.check([0x08, 0, 130])[3], 16)
        self.assertEqual(d.check([0x11])[1], 1)

    def test_restore_reports_what_is_missing(self) -> None:
        self.assertEqual(flash.main(["--restore", str(self.tmp / "nope.json")]), 1)
        self.aplus.present = False
        self.assertEqual(flash.main(["--restore"]), 1)
        for f in (self.old_path, self.new_path):
            f.unlink()
        self.assertEqual(flash.main(["--restore"]), 1)
        self.assertEqual(self.aplus.opens, 0)

    def test_odd_length_keymap_is_refused_before_any_write(self) -> None:
        odd = backup_of(self.aplus, keymap_bytes=[0x7E, 0x05, 0x7E])  # ends on the first byte of a keycode
        with self.assertRaisesRegex(ValueError, "odd number of bytes"):
            self.open().restore_backup(odd)
        self.assertEqual(flash.main(["--restore", str(self.write_backup("odd.json", odd))]), 1)
        self.assertEqual(self.aplus.wrote(0x13) + self.aplus.wrote(0x0F), [], "nothing reached the A+")

    def test_other_malformed_backups_are_refused(self) -> None:
        for bad in ([], {}, backup_of(self.aplus, keymap_bytes=[300, 1]), backup_of(self.aplus, keymap_bytes="AA"),
                    backup_of(self.aplus, rows=9), backup_of(self.aplus, custom="yes"), backup_of(self.aplus, macro_bytes=None)):
            with self.assertRaises(ValueError, msg=repr(bad)[:60]):
                flash.check_backup(bad)
        flash.check_backup(self.new)
        self.assertEqual(self.aplus.sent, [])

    def test_backup_from_the_other_firmware_is_skipped(self) -> None:
        stock = backup_of(self.aplus, custom=False, rows=1, keymap_bytes=[9, 9] * (flash.LAYERS * flash.COLS))
        self.assertFalse(self.open().restore_backup(stock))
        self.assertEqual(self.aplus.wrote(0x13), [])


class ReplyMatchingTests(FlashCase):
    def test_reply_to_another_offset_is_not_taken(self) -> None:
        self.aplus.noise = [[0x12, 0x00, 0x1C, 28] + [0xEE] * 28]  # someone else read offset 28
        r = self.open().cmd([0x12, 0x00, 0x00, 28])
        self.assertEqual(r[:4], [0x12, 0, 0, 28])
        self.assertEqual(r[4:], list(self.aplus.keymap[:28]))

    def test_reply_to_another_value_id_is_not_taken(self) -> None:
        self.aplus.noise = [[0x08, 0x00, 99, 77], [0x02, 0x03]]
        self.assertEqual(self.open().cmd([0x08, 0x00, 130])[:4], [0x08, 0x00, 130, 11])

    def test_someone_elses_refusal_is_not_taken(self) -> None:
        self.aplus.noise = [[0xFF, 0x05, 99]]
        self.assertEqual(self.open().cmd([0x08, 0x00, 130])[0], 0x08)

    def test_our_refusal_comes_back_at_once(self) -> None:
        self.aplus.custom = False
        dev, t0 = self.open(), time.monotonic()
        self.assertEqual(dev.cmd([0x08, 0x00, 232])[:3], [0xFF, 0x00, 232])
        self.assertLess(time.monotonic() - t0, 0.5)
        self.assertFalse(dev.is_custom())
        with self.assertRaises(PermissionError):
            dev.check([0x08, 0x00, 232])

    def test_refusal_that_does_not_echo_is_still_a_refusal(self) -> None:
        self.aplus.custom, self.aplus.mangle_refusal = False, True
        self.assertEqual(self.open().cmd([0x08, 0x00, 232], timeout_ms=150)[0], 0xFF)

    def test_commands_without_an_address_match_on_the_id(self) -> None:
        self.assertEqual(self.open().check([0x11])[:2], [0x11, 1])
        self.assertEqual(self.open().check([0x0D])[:3], [0x0D, MACRO_SIZE >> 8, MACRO_SIZE & 0xFF])

    def test_no_reply_times_out(self) -> None:
        self.aplus.silent = True
        with self.assertRaises(TimeoutError):
            self.open().cmd([0x12, 0, 0, 28], timeout_ms=100)
        self.aplus.silent, self.aplus.noise = False, [[0x12, 0x00, 0x1C, 28]]
        self.aplus.reply = lambda d: [0x12, 0x01, 0x00, 28] + [0] * 28  # only wrong-offset replies ever arrive
        with self.assertRaises(TimeoutError):
            self.open().cmd([0x12, 0, 0, 28], timeout_ms=100)


class ServerCase(FlashCase):
    TOKEN: str | None = "per-launch-secret"

    def setUp(self) -> None:
        super().setUp()
        self.srv = flash.make_server(0, token=self.TOKEN)
        self.port = self.srv.server_port
        self.assertNotEqual(self.port, flash.DEFAULT_PORT)
        self.origin = f"http://127.0.0.1:{self.port}"
        t = threading.Thread(target=self.srv.serve_forever, daemon=True)
        t.start()
        self.addCleanup(lambda: (self.srv.shutdown(), self.srv.server_close(), t.join(5)))
        self.enterContext(mock.patch.object(sys, "stderr", open(os.devnull, "w")))  # request log

    def call(self, method: str, path: str, body: bytes | dict | None = None, **headers: str):
        """One request. Header names use _ for -; Host and Content_Length can be overridden."""
        raw = json.dumps(body).encode() if isinstance(body, dict) else body or b""
        h = {k.replace("_", "-"): v for k, v in headers.items()}
        h.setdefault("Host", f"127.0.0.1:{self.port}")
        if method == "POST":
            h.setdefault("Content-Length", str(len(raw)))
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=10)
        self.addCleanup(conn.close)
        conn.putrequest(method, path, skip_host=True, skip_accept_encoding=True)
        for k, v in h.items():
            conn.putheader(k, v)
        conn.endheaders(raw)
        res = conn.getresponse()
        data = res.read()
        try:
            return res.status, json.loads(data), res
        except ValueError:
            return res.status, None, res

    def hid(self, cmd: list | None = None, **headers: str):
        return self.call("POST", "/hid", {"cmd": [0x01] if cmd is None else cmd}, **headers)


class OriginTests(ServerCase):
    def test_hosted_page_origin_is_rejected(self) -> None:
        status, _, res = self.hid(Origin="https://chowdhuryaj.github.io")
        self.assertEqual(status, 403)
        self.assertIsNone(res.getheader("Access-Control-Allow-Origin"))
        self.assertEqual(self.call("GET", "/status", Origin="https://chowdhuryaj.github.io")[0], 403)
        self.assertEqual(self.call("OPTIONS", "/hid", Origin="https://chowdhuryaj.github.io")[0], 403)
        self.assertEqual(self.aplus.opens, 0)

    def test_hosted_page_origin_is_rejected_even_with_the_token(self) -> None:
        self.assertEqual(self.hid(Origin="https://chowdhuryaj.github.io", Authorization=f"Bearer {self.TOKEN}")[0], 403)

    def test_missing_origin_is_rejected(self) -> None:
        self.assertEqual(self.hid()[0], 403)
        self.assertEqual(self.hid(Origin="null")[0], 403)
        self.assertEqual(self.aplus.opens, 0)

    def test_same_origin_is_accepted(self) -> None:
        status, body, res = self.hid(Origin=self.origin)
        self.assertEqual((status, body["ok"], body["res"][:3]), (200, True, [0x01, 0, 13]))
        self.assertIsNone(res.getheader("Access-Control-Allow-Origin"), "same-origin needs no CORS header")
        localhost = f"localhost:{self.port}"
        self.assertEqual(self.hid(Origin=f"http://{localhost}", Host=localhost)[0], 200)

    def test_other_local_origins_are_rejected(self) -> None:
        self.assertEqual(self.hid(Origin=f"http://localhost:{self.port}")[0], 403, "localhost page, 127.0.0.1 helper")
        self.assertEqual(self.hid(Origin="http://127.0.0.1:9")[0], 403, "another local server")
        self.assertEqual(self.hid(Origin=f"https://127.0.0.1:{self.port}")[0], 403)
        self.assertEqual(self.aplus.opens, 0)

    def test_only_the_page_itself_can_save_a_recording(self) -> None:
        with tempfile.TemporaryDirectory() as d, mock.patch.object(flash, "RECORD_DIR", Path(d) / "rec"):
            for headers in ({}, {"Origin": "https://chowdhuryaj.github.io"}, {"Origin": "http://127.0.0.1:9"}, {"Authorization": f"Bearer {self.TOKEN}"}):
                self.assertEqual(self.call("POST", "/record", {"session": "20261225-180000"}, **headers)[0], 403)
            self.assertFalse((Path(d) / "rec").exists())
            self.assertEqual(self.call("POST", "/record", {"session": "20261225-180000"}, Origin=self.origin)[0], 400)
            good = {"session": "20261225-180000", "dpi": 800, "profile": [], "tries": []}
            self.assertEqual(self.call("POST", "/record", good, Origin=self.origin)[0], 200)
        self.assertEqual(self.aplus.opens, 0)

    def test_bearer_token_is_accepted_without_an_origin(self) -> None:
        self.assertEqual(self.hid(Authorization=f"Bearer {self.TOKEN}")[0], 200)
        for wrong in ("Bearer nope", f"Bearer {self.TOKEN}x", self.TOKEN, "Bearer ", f"bearer {self.TOKEN} "):
            self.assertEqual(self.hid(Authorization=wrong)[0], 403, wrong)

    def test_foreign_host_header_is_rejected(self) -> None:  # DNS rebinding
        for host in (f"evil.example:{self.port}", "127.0.0.1", f"127.0.0.1:{self.port + 1}"):
            self.assertEqual(self.call("GET", "/status", Host=host)[0], 403, host)
            self.assertEqual(self.hid(Host=host, Origin=f"http://{host}")[0], 403, host)

    def test_flash_and_close_need_it_too(self) -> None:
        with mock.patch.object(flash, "flash_once") as flash_once:
            for path in ("/flash", "/hid/close"):
                self.assertEqual(self.call("POST", path, {})[0], 403, path)
                self.assertEqual(self.call("POST", path, {}, Origin="https://chowdhuryaj.github.io")[0], 403, path)
            flash_once.assert_not_called()
            self.assertEqual(self.call("POST", "/hid/close", {}, Origin=self.origin)[0], 200)
            self.assertEqual(self.call("POST", "/nope", {}, Origin=self.origin)[0], 404)

    def test_status_says_whether_the_token_matched(self) -> None:
        self.assertIs(self.call("GET", "/status")[1]["token_ok"], False)
        self.assertIs(self.call("GET", "/status", Authorization="Bearer nope")[1]["token_ok"], False)
        self.assertIs(self.call("GET", "/status", Authorization=f"Bearer {self.TOKEN}")[1]["token_ok"], True)

    def test_page_files_are_served(self) -> None:
        status, _, res = self.call("GET", "/")
        self.assertEqual((status, res.getheader("Content-Type")), (200, "text/html; charset=utf-8"))
        self.assertEqual(self.call("GET", "/via.js", Origin=self.origin)[0], 200)
        self.assertEqual(self.call("GET", "/firmware/flash.py")[0], 404)
        self.assertEqual(self.call("GET", "/../README.md")[0], 404)


class NoTokenTests(ServerCase):
    TOKEN = None  # ./flash.py --serve by hand: only the helper's own page may write

    def test_no_token_configured_means_no_token_works(self) -> None:
        for sent in ("Bearer ", "Bearer None", "Bearer"):
            self.assertEqual(self.hid(Authorization=sent)[0], 403, sent)
            self.assertIs(self.call("GET", "/status", Authorization=sent)[1]["token_ok"], False)
        self.assertEqual(self.hid(Origin=self.origin)[0], 200)


class BodyTests(ServerCase):
    def test_content_length_over_the_cap_is_413(self) -> None:
        over = str(flash.MAX_BODY + 1)
        for path in ("/hid", "/flash"):
            with mock.patch.object(flash, "flash_once") as flash_once:
                status, body, _ = self.call("POST", path, b"", Origin=self.origin, Content_Length=over)  # body never sent
                self.assertEqual((status, body["ok"]), (413, False), path)
                flash_once.assert_not_called()
        self.assertEqual(self.call("POST", "/hid", b"", Origin=self.origin, Content_Length="9" * 30)[0], 413)
        self.assertEqual(self.aplus.opens, 0)

    def test_body_at_the_cap_is_accepted(self) -> None:
        raw = json.dumps({"cmd": [0x01], "pad": ""}).encode()
        raw = raw.replace(b'""', b'"' + b"x" * (flash.MAX_BODY - len(raw)) + b'"')
        self.assertEqual(len(raw), flash.MAX_BODY)
        self.assertEqual(self.call("POST", "/hid", raw, Origin=self.origin)[0], 200)

    def test_bad_content_length_is_400(self) -> None:
        for bad in ("-1", "abc", "1.5"):
            self.assertEqual(self.call("POST", "/hid", b"", Origin=self.origin, Content_Length=bad)[0], 400, bad)

    def test_bad_bodies_are_400(self) -> None:
        for raw in (b"{", b"[1]", b'"cmd"', b"\xff\xfe", b"null"):
            self.assertEqual(self.call("POST", "/hid", raw, Origin=self.origin)[0], 400, raw)
            self.assertEqual(self.call("POST", "/flash", raw, Origin=self.origin)[0], 400, raw)
        for cmd in ([], [0] * 33, ["x"], [None], {"a": 1}, 7):
            self.assertEqual(self.hid(cmd, Origin=self.origin)[0], 400, repr(cmd))
        self.assertEqual(self.call("POST", "/flash", {"file": "evil.uf2"}, Origin=self.origin)[0], 400)
        self.assertEqual(self.call("POST", "/flash", {"file": ["aplus-viam.uf2"]}, Origin=self.origin)[0], 400)
        self.assertEqual(self.aplus.opens, 0)

    def test_bytes_are_masked_like_the_page_does(self) -> None:
        self.assertEqual(self.hid([0x101, 0, 0], Origin=self.origin)[1]["res"][:3], [0x01, 0, 13])

    def test_device_errors_are_500_with_the_reason(self) -> None:
        self.aplus.present = False
        status, body, _ = self.hid(Origin=self.origin)
        self.assertEqual(status, 500)
        self.assertIn("not found", body["error"])


class FlashLockTests(ServerCase):
    def test_hid_cannot_reopen_the_device_during_a_flash(self) -> None:
        started, finish, seen = threading.Event(), threading.Event(), {}

        def slow_flash(uf2: Path, **kw):
            seen.update(hid_locked=flash._hid_lock.locked(), conn_closed=flash._hid_conn is None, opens=self.aplus.opens)
            started.set()
            self.assertTrue(finish.wait(10))
            return {"ok": True, "steps": [], "restored": False, "elapsed_ms": 1, "file": uf2.name}

        self.assertEqual(self.hid(Origin=self.origin)[0], 200)  # the page is connected before the flash
        self.assertIsNotNone(flash._hid_conn)

        results: dict[str, object] = {}
        with mock.patch.object(flash, "flash_once", slow_flash):
            flasher = threading.Thread(target=lambda: results.update(flash=self.call("POST", "/flash", {}, Origin=self.origin)[:2]))
            flasher.start()
            self.assertTrue(started.wait(5))
            self.assertEqual(seen, {"hid_locked": True, "conn_closed": True, "opens": 1})

            self.assertTrue(flash._hid_lock.locked(), "held for the whole flash, not only while closing")
            self.assertIs(self.call("GET", "/status")[1]["busy"], True)
            self.assertEqual(self.hid(Origin=self.origin)[0], 409)
            self.assertEqual(self.call("POST", "/hid/close", {}, Origin=self.origin)[0], 409)
            self.assertEqual(self.call("POST", "/flash", {}, Origin=self.origin)[0], 409)

            # A /hid request that passed the busy check just before the flash began ends up here.
            late = threading.Thread(target=lambda: results.update(late=flash._hid_cmd([0x01])))
            late.start()
            late.join(0.3)
            self.assertTrue(late.is_alive(), "it waits for the flash")
            self.assertEqual(self.aplus.opens, 1, "and has not opened the A+")

            finish.set()
            flasher.join(5)
            late.join(5)

        self.assertEqual(results["flash"][0], 200)
        self.assertEqual(results["late"][:3], [0x01, 0, 13])
        self.assertEqual(self.aplus.opens, 2)
        self.assertFalse(flash._hid_lock.locked() or flash._flash_lock.locked())
        self.assertEqual(self.hid(Origin=self.origin)[0], 200)

    def test_locks_are_released_when_the_flash_fails(self) -> None:
        with mock.patch.object(flash, "flash_once", side_effect=RuntimeError("Ploopy A+ not found")):
            status, body, _ = self.call("POST", "/flash", {}, Origin=self.origin)
        self.assertEqual((status, body["error"]), (500, "Ploopy A+ not found"))
        self.assertFalse(flash._hid_lock.locked() or flash._flash_lock.locked())

    def test_parallel_hid_commands_share_one_connection(self) -> None:
        replies: list[int] = []
        threads = [threading.Thread(target=lambda: replies.append(self.hid([0x11], Origin=self.origin)[0])) for _ in range(12)]
        for t in threads:
            t.start()
        for t in threads:
            t.join(10)
        self.assertEqual(replies, [200] * 12)
        self.assertEqual(self.aplus.opens, 1)


class HelperProcessTests(unittest.TestCase):
    """The real `flash.py --serve` as the macOS app starts it, on a free port."""

    def start(self) -> tuple[subprocess.Popen, int]:
        proc = subprocess.Popen(
            [sys.executable, "-u", flash.__file__, "--serve", "--port", "0", "--exit-with-parent"],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
            env={**os.environ, "APLUS_TOKEN": "from-the-app"},
        )
        self.addCleanup(lambda: (proc.kill(), proc.wait(), proc.stdout.close(), proc.stdin.close()))
        port = int(re.search(r"127\.0\.0\.1:(\d+)", proc.stdout.readline()).group(1))
        self.assertNotEqual(port, flash.DEFAULT_PORT)
        return proc, port

    def status(self, port: int, **headers: str) -> dict:
        conn = http.client.HTTPConnection("127.0.0.1", port, timeout=10)
        self.addCleanup(conn.close)
        conn.request("GET", "/status", headers=headers)
        return json.loads(conn.getresponse().read())

    def test_token_comes_from_the_environment(self) -> None:
        _, port = self.start()
        self.assertIs(self.status(port, Authorization="Bearer from-the-app")["token_ok"], True)
        self.assertIs(self.status(port)["token_ok"], False)

    def test_stops_when_the_app_goes_away(self) -> None:
        proc, port = self.start()
        self.status(port)
        proc.stdin.close()  # what the helper sees when the app exits or crashes
        self.assertEqual(proc.wait(10), 0)

    def test_sigterm_is_a_clean_exit(self) -> None:
        proc, port = self.start()
        self.status(port)
        proc.send_signal(signal.SIGTERM)
        self.assertEqual(proc.wait(10), 0)


if __name__ == "__main__":
    unittest.main()
