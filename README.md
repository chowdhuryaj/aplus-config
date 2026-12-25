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

- Custom firmware v23: 1 flat layer (`2×8` matrix: 8 buttons on row 0, 4 knob ticks on row 1), no separate flick/gesture layers. 4-way ball gestures live directly inside Hold-Chords with configurable movement-rate-to-repeat-rate curves. Stock firmware still shows all 8 layers.
- Realistic CAD-derived Ploopy A+ SVG diagram with sculpted buttons, glossy trackball, live LED glow accents, fluted knobs, and an integrated twin-knob rotation dock.
- Context-aware **Auto-advance** (toggleable, saved in `localStorage`) moves automatically across main buttons (visual sweep order), knob ticks (`L↑ → L↓ → R↑ → R↓`), Tap Dance slots (`Tap → Hold → Double tap → Tap+Hold`), and Hold-Chord button/knob sequences.
- Modifier combos, any QMK keycode by name or hex, 16 macros, button tester, VIA-compatible backup files, resets.
- Flash tab: installs the custom firmware below (or Ploopy's original) from the browser, with a keymap backup first.

## Tune motion on v17+

Open **Motion** and select **Fingertip** or **PIP joint**. Both slots start at Linear with stability off and unchanged scroll speed. The A+ retains both profiles and one active grip. Switching the editor only selects a draft. Save & activate writes the selected slot and makes it active. Reopening the app reads the device again.

1. **Stability** — Keep your usual contact for five seconds. The firmware measures travel and maximum displacement before cursor filtering. Keep the same DPI and host acceleration throughout calibration. Leave Sniper and drag scroll off for pointer tests.
2. **Precision** — Pick your grip, click Start and hit 8 or 30 targets. Switching grips keeps Precision open and ends any current trial. A uses the saved active settings for either grip. **Try Steady PIP · 60s** starts a PIP trial directly from the test. If you already tuned PIP, **Try PIP draft · 60s** uses your draft. The first click starts timing. A slip counts a target entered and left before a hit. Overshoot measures how far you moved back from your closest approach after reaching the final 40% of the trip. Repeat with the same target count and window size.
3. **Speed** — Roll carefully, then quickly, for three seconds each. The suggested curve uses your measured peak speeds in counts per second. A change in sensor DPI can shift these transitions.
4. **Scrolling** — Use ball drag and a wheel-mapped knob separately. Stop inside the band for one second. The app measures page scroll events including host processing. Knob mappings for keys and media commands keep their existing behavior.
5. **Compare** — Load the suggestion into your draft or edit it manually. **A** restores the saved active grip, **B** tries the draft on the whole computer for up to 60 seconds. Repeat the aim test and compare slips, overshoot, time and accuracy. Esc or leaving Motion requests cancellation. Firmware expires the trial even if the app disconnects. Save only if the change helps. Leaving Motion clears the local drafts and scores.

Steady PIP uses 0.55× / 1× / 1.65× gain and stronger stabilization. Productivity uses 0.8× / 1× / 2.2×. FPS uses a flat 0.85× and Linear passes movement through at 1×. Presets also populate scroll controls. For an untouched Linear draft, rest or speed measurements suggest a grip-specific starting curve. Explicitly choosing Linear or FPS keeps the suggestion flat. Host acceleration can still affect the final cursor.

Advanced tuning controls the transition speeds, stability radius, speed window, ball and knob scaling and acceleration, adaptive axis lock and ball reversal guard. At zero adaptive lock, drag scroll uses the existing Straighten setting. A positive lock replaces Straighten with a short directional history that releases for deliberate diagonal motion. The v17 Straighten fix also discards the current rejected sample. The existing drag divisors, knob notch size and macOS pacing remain global.

Only aggregate sensor counts are queried during rest and speed tests. Aim and scroll use local page events. The custom demo simulates sensor samples and firmware changes. It cannot alter the system pointer.

## Record a macro

1. Open **Macros**, pick one of the 16 slots and give it a name.
2. Under **Record delays**, choose **Every keypress** for editable millisecond gaps, **Pauses ≥ 250 ms** for longer gaps only (the default, rounded to 50 ms and capped at 10 seconds), or **No delays**. Click **Record** and type, press shortcuts or click the mouse capture area.
3. Press **Esc** or click **Stop recording** to append the take. **Discard** leaves the draft alone. Switching windows stops capture. The recorder only sees input in its own window. Avoid recording secrets.
4. Drag steps, re-record a shortcut or choose **More → Build shortcut** for keys intercepted by the OS. **Clear steps** keeps the name and assignments. **Undo** and **Redo** change only the current draft. Use ⌘Z and ⇧⌘Z or Ctrl+Z and Ctrl+Y. **VIA text** opens the original syntax.
5. Select a button or knob on the trackball diagram in **Macros**. Check the current mapping, then click **Save & assign** (or **Assign** for a saved macro). This replaces that control's mapping immediately and leaves other drafts alone. **Save macros to A+** saves all drafts without changing assignments.

The **Keys** picker clears selected modifiers, right-side selection and hold mode after a successful modified key assignment. The next key starts plain.

The A+ stores VIA actions. Text uses QMK's US ASCII mapping. The device replays clicks at the current pointer position. Names stay in the app or browser by firmware type and travel with exported JSON backups. Save before reloading, reconnecting, switching demos or exporting. Demo saves last only for that demo session.

## Custom firmware (`firmware/`)
Ploopy's A+ firmware plus a trimmed set of [plodah's Via menus](https://github.com/plodah/ploopy_viamenus) (DPI presets, Sniper A, drag scroll options + straighten, sensor rotation):
- 1 flat layer with 128 mouse-first **Nested Hold-Chords** (zero-lag instant default `hc_hold_term = 0`, optional `0–500 ms` rollover delay; multi-level sub-host nesting like `Hold BL → Hold TL + TR`, dual-role sub-host fallback taps, knob turns including push-and-turn with settle/deadband wobble rejection, 4-way screen-space ball gestures `↑/↓/←/→` with configurable distance, Repeat/Once-per-hold mode, and movement-rate-to-repeat-rate curve, and Deferred ball drag scroll) and 16 **Tap Dances** with independent timing. Assign a tap dance to any button or Hold-Chord.
- **Right click (v19)** Hold a direct MB2 binding in either hand. Release without moving to right-click. Moving the ball first starts a right-drag on the first movement. A button or knob chord used before movement cancels the click for that hold.
- **Workstation drags** Direct MB3–5 still pass through immediately. All four buttons stay down during a drag until released. The first movement resolves a pending single Tap Dance press if its hold (or fallback tap) is MB2–5. Stationary double taps still work. Ball gestures and Hold-Chord drag scroll are suspended during these drags. Saved mappings remain intact. Button and knob chords can still fire with the mouse button held.
- For other bindings, Hold-Chords configure each host button as **Smart** (move-unblocks drag while staying armed for mid-drag chords), **Live** (instant pass-through), or **Deferred** (tap-on-release with optional Drag Scroll or 4-way ball gestures).
- Tap dances support plain/mod keys, wheel notches, Ploopy actions (`DPI Config`, `Sniper A`, `Hand`, `LED`, `Scroll mode`), VIA macros, Special commands, one-shot modifiers, `TD(0)` Drag scroll, and OS-aware keys. Transparent, layer, LT/MT, and nested configurable dances are unavailable.
- Removed in v11–v14 to eliminate duplicate systems: the old simultaneous Combos (v14, redesigned in v22), layers 1–7 and layer switch keys, standalone `AP_FLICK` / Row 1 flicks / Row 3 primary gestures / gesture tester (superseded in v15 by 4-way Hold-Chord ball gestures), QMK Tap-Hold (`LT`/`MT`) settings, hardcoded QMK combos, Pointer Acceleration, Sniper B, duplicate DPI dropdown mode, rotation keycodes, Experience dummy menus, and lock/layer/permanent drag-scroll triggers.
- 8 LED colours (Base, confirm blink, right/left hand, drag scroll, Sniper, Hold-Chord flash, sensor recovery alert) with 5 action-lighting flags.
- Scroll overhaul (v10+): 4 ms knob polling (~250 Hz), tight `1°` rest deadband with instant reversal reset and 200 ms idle clear, burst-free discrete notches (max 1 notch per USB report), `macOS scroll pace` (Settings → A+ → Knobs, default 45 ms), and `AP_SCROLL_MODE` (Scroll mode) to toggle Smooth vs Discrete on Windows/Linux.
- **Host OS (v21)** Settings → A+ → Computer: Auto, macOS or Windows / Linux. Choose macOS when the A+ sits behind a USB wireless adapter (SterlingKey), which QMK detects as Windows or Linux. The setting is stored on the A+, so switch back to Auto before wiring it to a Windows or Linux machine. Since v21, `Smooth scrolling = Never` sends 1-unit notches unless Host OS is Windows / Linux.
- **Click lock (v22)** `AP_CLICK_LOCK` on a button, Hold-Chord or tap dance. Hold MB1–5, press Click lock and let go: the button stays down. Press that button again to release it, or press Click lock with no mouse button held to release every lock. A Click lock key wins over any chord on the same two buttons. It needs a press: the editor refuses it on knob turns and ball rolls. The LEDs stay lit in the Hold-Chord colour while locked. Locks also drop on a hand switch, USB suspend, reboot and flashing. `./firmware/test_v22.sh` covers it.
- **Cruise scroll (v22)** `AP_CRUISE` on a button, Hold-Chord or tap dance turns it on at zero. Either knob then sets speed and direction, one step per 15°: 0.5, 1, 1.5, 2, 3, 4, 6, 8, 10, 13, 16, 20, 25 and 30 notches per second, back through zero to reverse. It always sends whole, evenly spaced wheel notches, whatever the smooth scrolling setting, because PACS viewers step one image per notch. On a Mac the `macOS scroll pace` caps the speed. Any A+ button stops it, and that press does nothing else except release a click lock it would release anyway. A hand switch, USB suspend, a reboot and a time limit (Settings → A+ → Cruise scroll, 60 s after the last speed change, 0 = off) stop it too. The LEDs use the drag scroll colour: blinking at zero, steady while scrolling.
- **Chord counter (v22)** Hold-Chords → Mappings shows how often each chord was used, most used first, with a reset. A knob or ball chord counts once per hold. Editing a chord restarts its count. Counts live in RAM and are saved when idle, at most every 30 minutes, and before a reboot, so unplugging can lose up to about half an hour. They take the last 288 bytes of storage. Backups do not include them. VIA 168 reads and resets them.
- **Combos (v22)** Hold-Chords → Combos: two buttons pressed together send one key, held until the first of the two is let go. There is room for all 28 pairs. They are decided in the same place as Hold-Chords, so timing never picks between them: two buttons that form a Hold-Chord in either order are never a combo (the editor refuses the clash, the firmware ignores it), and a button that is a chord of another held button is that chord. Otherwise two presses within the combo window (40 ms, 15–120) are the combo and neither button does anything else. Buttons in no combo are not delayed. A combo button acts when the window closes, on release, when another button goes down or after 12 counts of ball movement, whichever is first. Right click and buttons that host chords in Smart or Deferred mode already wait for release, so their clicks are not delayed. A tap dance on a combo button starts its timing after the window. A Click lock button cannot be in a combo.
- **Double and triple click (v22)** `AP_DBLCLK` and `AP_TPLCLK` send left clicks 60 ms apart (25 down, 35 up) from the main loop, so the ball and buttons keep working. If left is held or locked, it is let go first. A real left press or Click lock takes over from running clicks.
- **v23 fixes** A key or chord let go while the computer sleeps no longer stays down there after wake. A Reboot key waits until bottom left is released, because QMK reads bottom left at start-up as "erase every setting and open the bootloader". With Mirror off, switching hands while a button is held no longer mixes up two releases. Storage is unchanged from v22, so both directions keep every setting.
- Combos take 88 bytes in front of the chord counter. Together the two leave macros 2,591 bytes (2,967 in v20). Nothing else moved.
- Drag scroll (`TD(0)`) toggles on tap and scrolls momentarily on hold, with configurable idle timeout and end-on-keypress.
- OS-aware keys: Next/Prev app (`Cmd+Tab` / `Alt+Tab` with configurable release delay), desktops, zoom, tabs, editing, word/line selection.
- Device tab: one JSON backup with keymap, macros, and every setting (imports older v6–v10 backups cleanly, mapping row-2 knobs to row 1 and skipping retired keys/settings).
- `aplus-viam.json` also works in usevia.app (Design tab, load the file).

Build: `firmware/build.sh <ploopyco/qmk_firmware checkout, branch ploopyco/a+, commit ed6bc423>` (needs the QMK CLI). `python3 firmware/make_json.py` rebuilds `firmware/aplus-viam.json` (self-contained). `ploopy-stock.uf2` is Ploopy's release firmware. GPL-2.0-or-later, as QMK and plodah's code.

The two motion profiles use 32 bytes at user offset 1022 (446 before v20). v20 grew Hold-Chords from 32 to 128 slots, moves the profiles once on first boot and left 2,967 bytes for macros (was 3,543). v22 leaves 2,591. VIA 162 selects the active slot, 163 addresses a slot and field, 164 reads status or cancels, tries or commits a profile, and 165 collects temporary calibration data. Only 162 and 163 enter backups. Run `./firmware/test_motion.sh` with the sibling QMK tree and pinned Plodah module to replay motion and scroll tests on the host.

For the optional aim UI regression, run `node test-aim.cjs` with Playwright and Google Chrome installed. It uses the custom demo with local files and no device access.

Files: `index.html` (page), `via.js` (keycodes, macros, protocol), `test.mjs` (`node test.mjs`), `aplus.json` (Ploopy's VIA definition).
