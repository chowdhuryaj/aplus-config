# A+ Config

Browser configurator for the Ploopy A+ trackball, no flashing. It talks the VIA protocol over WebHID to the stock A+ firmware.

Open: https://chowdhuryaj.github.io/aplus-config/ in Chrome or Edge, click Connect A+. `?demo` opens a fake device.

- Keymap for all 8 layers, with the A+'s own keys named (flick gesture, drag scroll, DPI, hand toggle, knob modes).
- Modifier combos, mod-tap, layer keys, layer-tap, any QMK keycode by name or hex.
- 16 macros, button tester, VIA-compatible backup files, resets.
- Flash tab: installs the custom firmware below (or Ploopy's original) from the browser, with a keymap backup first.

## Custom firmware (`firmware/`)
Ploopy's A+ firmware plus [plodah's Via menus](https://github.com/plodah/ploopy_viamenus) (DPI presets, sniper, drag scroll options, acceleration, rotation, drag actions, task switcher, turbo fire, Morse, wiggle gestures; no mouse jiggler), and:
- Per-layer knob turns and per-layer flick gestures: matrix rows 1-2 are virtual keys, so they edit like buttons. A knob key set to a wheel key scrolls smoothly.
- 8 tap dances (tap, hold, double tap, tap-then-hold, own timing) and 8 combos, edited in Settings; put TD(1)..TD(8) on a button.
- LED colour per layer plus flick and confirm-blink colours.
- A+ settings in Via menus: left-hand mode, LED brightness, knob speeds and directions, flick distance.
- `aplus-viam.json` also works in usevia.app (Design tab, load the file).

Build: `firmware/build.sh <ploopyco/qmk_firmware checkout, branch ploopyco/a+, commit ed6bc423>` (needs the QMK CLI). `make_json.py` rebuilds the Via definition from plodah's Adept menus. `ploopy-stock.uf2` is Ploopy's release firmware. GPL-2.0-or-later, as QMK and plodah's code.

Files: `index.html` (page), `via.js` (keycodes, macros, protocol), `test.mjs` (`node test.mjs`), `aplus.json` (Ploopy's VIA definition).
