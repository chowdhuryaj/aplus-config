# A+ Config

Browser configurator for the Ploopy A+ trackball, no flashing. It talks the VIA protocol over WebHID to the stock A+ firmware.

Open: https://chowdhuryaj.github.io/aplus-config/ in Chrome or Edge, click Connect A+. `?demo` opens a fake device.

- Keymap for all 8 layers, with the A+'s own keys named (flick gesture, drag scroll, DPI, hand toggle, knob modes).
- Modifier combos, mod-tap, layer keys, layer-tap, any QMK keycode by name or hex.
- 16 macros, button tester, VIA-compatible backup files, resets.
- Not reachable without new firmware: gesture commands, knob behaviour, DPI steps, LED colours.

Files: `index.html` (page), `via.js` (keycodes, macros, protocol), `test.mjs` (`node test.mjs`), `aplus.json` (Ploopy's VIA definition).
