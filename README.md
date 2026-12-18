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

- Keymap for all 8 layers, with the A+'s own keys named (flick gesture, drag scroll, DPI, hand toggle, knob modes).
- Modifier combos, mod-tap, layer keys, layer-tap, any QMK keycode by name or hex.
- 16 macros, button tester, VIA-compatible backup files, resets.
- Flash tab: installs the custom firmware below (or Ploopy's original) from the browser, with a keymap backup first.

## Custom firmware (`firmware/`)
Ploopy's A+ firmware plus [plodah's Via menus](https://github.com/plodah/ploopy_viamenus) (DPI presets, sniper, drag scroll options, acceleration, rotation), and:
- Per-layer knob turns and per-layer flick gestures: matrix rows 1-2 are virtual keys, so they edit like buttons. A knob key set to a wheel key scrolls smoothly.
- 16 tap dances with independent timing, 16 simultaneous physical-button combos, and 24 mouse-first Hold-Chords (hold a host button and press other buttons, turn either knob, or move the ball). Assign a tap dance to any button, combo, or Hold-Chord.
- Hold-Chords (v10) configure each host button as **Smart** (move-unblocks drag while staying armed for mid-drag chords), **Live** (instant pass-through), or **Deferred** (tap-on-release with zero stray clicks/menus and optional Drag Scroll or Flick ball actions). Key overrides were retired in v10.
- Custom firmware v8 and later lets each dance send Ploopy actions, VIA macros, Special commands, layer actions, one-shot modifiers and OS-aware keys. For example, tap for DPI cycle, hold for Sniper A Momentary, double-tap for a macro and tap-then-hold for drag scroll. Drag scroll (TD(0)), LT and MT use the dance’s tap or hold decision. Transparent and nested configurable dances are unavailable. Clear EEPROM erases saved settings when triggered.
- LED colour per layer plus flick and confirm-blink colours.
- A+ settings in Via menus: left-hand mode, LED brightness, knob speeds and directions, flick distance, 8- or 4-way flicks, toggled drag scroll idle exit.
- Scroll overhaul (v10): 4 ms knob polling (~250 Hz), tight `1°` rest deadband with instant reversal reset and 200 ms idle clear, burst-free discrete notches (max 1 notch per USB report), `macOS scroll pace` (Settings → A+ → Knobs, default 45 ms) to tame macOS wheel acceleration without helper apps, and `AP_SCROLL_MODE` (Scroll mode) to toggle Smooth vs Discrete on Windows/Linux.
- Drag scroll (TD(0)) toggles on tap and scrolls momentarily on hold. Firmware v9 consolidates the old drag keys into this action.
- In v9, Settings → A+ → App switching sets how long Command or Alt stays down after releasing Next app or Prev app. Repeat within that window to keep cycling. The range is 0–10,000 ms, with 0 for immediate release. Upgrades keep the saved Task Switch delay. New configurations start at 900 ms.
- OS-aware keys: Next/Prev app (Cmd+Tab on macOS, Alt+Tab elsewhere, Shift reverses direction) and Zoom in/out/reset (Cmd or Ctrl +/-/0). Per-layer flick presets on the page (arrows, zoom, app switch, browser, media).
- Toggled layers can return to base after idle time. Test tab has a live gesture tester.
- Device tab: one JSON backup with layers, macros and every setting.
- `aplus-viam.json` also works in usevia.app (Design tab, load the file).

Build: `firmware/build.sh <ploopyco/qmk_firmware checkout, branch ploopyco/a+, commit ed6bc423>` (needs the QMK CLI). `make_json.py` rebuilds the Via definition from plodah's Adept menus. `ploopy-stock.uf2` is Ploopy's release firmware. GPL-2.0-or-later, as QMK and plodah's code.

Files: `index.html` (page), `via.js` (keycodes, macros, protocol), `test.mjs` (`node test.mjs`), `aplus.json` (Ploopy's VIA definition).
