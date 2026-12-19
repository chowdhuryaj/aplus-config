# A+ Config

[Open A+ Config](https://chowdhuryaj.github.io/aplus-config/) in Chrome or Edge and click Connect A+. The web configurator uses WebHID for stock and custom firmware. Try the [custom demo](https://chowdhuryaj.github.io/aplus-config/?demo=custom) without a device.

The web and macOS apps share the root `index.html`, `via.js`, VIA definition and UF2 files. GitHub Pages automatically publishes the repository root on every push to `master`. Edit the shared files once, run `node test.mjs` (and `python3 -m pytest firmware/test_flash.py -q` after changing `firmware/flash.py`), and push. Reload the page after deployment. Local edits stay on your machine until pushed.

## macOS app

Install Python 3 with `hidapi` and the Xcode Command Line Tools. Run these commands from the repository root and keep the app in this checkout.

```sh
mkdir -p "A+ Config.app/Contents/MacOS"
swiftc -O -framework Cocoa -framework WebKit desktop/main.swift -o "A+ Config.app/Contents/MacOS/aplus-config"
open "A+ Config.app"
```

The wrapper starts the local USB helper. You can also run `./firmware/flash.py --serve` and open http://127.0.0.1:18427/. Only the helper's own page can use the helper: it refuses requests from any other site, the hosted page included, and scripts need the per-launch token the app sets in `APLUS_TOKEN`. The hosted page uses WebHID instead. One-click flashing uses the local firmware file. Export a full backup in Device before flashing because the helper backs up only the keymap and macros. It keeps its 10 newest backups in `firmware/backups/`, and `./firmware/flash.py --restore [file]` writes one back (the newest when no file is given).

## Features

- Custom firmware v11: 1 flat layer (`2×8` matrix: 8 buttons on row 0, 4 knob ticks on row 1), no flick/gesture layers. Stock firmware still shows all 8 layers.
- Modifier combos, any QMK keycode by name or hex, 16 macros, button tester, VIA-compatible backup files, resets.
- Flash tab: installs the custom firmware below (or Ploopy's original) from the browser, with a keymap backup first.

## Custom firmware (`firmware/`)
Ploopy's A+ firmware plus a trimmed set of [plodah's Via menus](https://github.com/plodah/ploopy_viamenus) (DPI presets, Sniper A, drag scroll options + straighten, sensor rotation):
- 1 flat layer with 24 mouse-first **Hold-Chords** (hold a host button and press other buttons, turn either knob, or drag-scroll the ball), 16 simultaneous physical-button **Combos**, and 16 **Tap Dances** with independent timing. Assign a tap dance to any button, combo, or Hold-Chord.
- Hold-Chords configure each host button as **Smart** (move-unblocks drag while staying armed for mid-drag chords), **Live** (instant pass-through), or **Deferred** (tap-on-release with optional Drag Scroll ball action).
- Tap dances support plain/mod keys, wheel notches, Ploopy actions (`DPI Config`, `Sniper A`, `Hand`, `LED`, `Scroll mode`), VIA macros, Special commands, one-shot modifiers, `TD(0)` Drag scroll, and OS-aware keys. Transparent, layer, LT/MT, and nested configurable dances are unavailable.
- Removed in v11 to eliminate duplicate systems: layers 1–7 and layer switch keys, all ball flicks/gestures (Row 1 flicks, Row 3 primary gestures, `AP_FLICK`, gesture tester), QMK Tap-Hold (`LT`/`MT`) settings, hardcoded QMK combos, Pointer Acceleration, Sniper B, duplicate DPI dropdown mode, rotation keycodes, Experience dummy menus, and lock/layer/permanent drag-scroll triggers.
- 8 LED colours (Base, confirm blink, right/left hand, drag scroll, Sniper, combo/Hold-Chord flash, sensor recovery alert) with 5 action-lighting flags.
- Scroll overhaul (v10+): 4 ms knob polling (~250 Hz), tight `1°` rest deadband with instant reversal reset and 200 ms idle clear, burst-free discrete notches (max 1 notch per USB report), `macOS scroll pace` (Settings → A+ → Knobs, default 45 ms), and `AP_SCROLL_MODE` (Scroll mode) to toggle Smooth vs Discrete on Windows/Linux.
- Drag scroll (`TD(0)`) toggles on tap and scrolls momentarily on hold, with configurable idle timeout and end-on-keypress.
- OS-aware keys: Next/Prev app (`Cmd+Tab` / `Alt+Tab` with configurable release delay), desktops, zoom, tabs, editing, word/line selection.
- Device tab: one JSON backup with keymap, macros, and every setting (imports older v6–v10 backups cleanly, mapping row-2 knobs to row 1 and skipping retired keys/settings).
- `aplus-viam.json` also works in usevia.app (Design tab, load the file).

Build: `firmware/build.sh <ploopyco/qmk_firmware checkout, branch ploopyco/a+, commit ed6bc423>` (needs the QMK CLI). `python3 firmware/make_json.py` rebuilds `firmware/aplus-viam.json` (self-contained). `ploopy-stock.uf2` is Ploopy's release firmware. GPL-2.0-or-later, as QMK and plodah's code.

Files: `index.html` (page), `via.js` (keycodes, macros, protocol), `test.mjs` (`node test.mjs`), `aplus.json` (Ploopy's VIA definition).
