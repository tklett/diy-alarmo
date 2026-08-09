# Roadmap

**Current phase: P0**

Update this line when a phase completes. Each phase has acceptance criteria — meet
them, demonstrate them, stop. Do not build ahead.

- [ ] P0 · Toolchain and bench check
- [ ] P1 · Timekeeping, no display
- [ ] P2 · Display hello
- [ ] P3 · Clock face
- [ ] P4 · Sound
- [ ] P5 · Alarm engine
- [ ] P6 · Set-alarm UI
- [ ] P7 · Hardening
- [ ] P8 · Live with it

---
### P0 — Toolchain and bench check
PlatformIO project, Arduino-ESP32 core, board `esp32-s3-devkitc-1`. Blink and serial
output on **both** boards.
**Done when:** both boards flash, blink, and print over serial.

> **Known trap:** TFT_eSPI is normally configured by editing `User_Setup.h`, which does
> not survive dependency reinstalls. In PlatformIO it must be configured entirely through
> `-D` flags in `build_flags` in `platformio.ini`. Set this up correctly in P0 and it will
> never bite us. Getting it wrong produces a white screen with no error message.

### P1 — Timekeeping, no display
WiFi connect, SNTP sync, DST-aware timezone (America/Chicago via POSIX TZ string), DS3231
read/write over I2C. All output to serial only. Include the fallback path: WiFi
unavailable → run from DS3231.
**Done when:** correct local time prints continuously; unplugging the router does not
change that; power-cycling the board recovers correct time from the RTC before WiFi
associates.

*This phase is first on purpose. Time-handling bugs are the subtle ones, and they must be
isolated from display bugs.*

### P2 — Display hello
Initialize the panel. Draw text and a filled rectangle. Verify orientation, color order
(the classic red/blue swap), and PWM backlight dimming across its range.
**Done when:** text renders right-side-up in correct colors, and backlight sweeps
smoothly from off to full.

### P3 — Clock face
Large readable time. Update on minute boundaries only, not in a busy loop. Redraw only
the changed region. Backlight at a low fixed level for now.
**Done when:** it reads as a clock from across a dark room, with no visible flicker or
tearing at the minute change.

### P4 — Sound
I2S output to the MAX98357A. Play a WAV from LittleFS. Software volume control. Handle
the SD-pin pop: enable the amp, wait, then start the stream; stop the stream, wait, then
disable.
**Done when:** a tone plays clearly at multiple volumes with no pop at start or end.

### P5 — Alarm engine
Alarm time and enabled-state persisted in NVS. Evaluation on the minute tick. Fires,
dismisses via the big button, snoozes via encoder press, auto-silences after 10 minutes.
No UI yet — set the alarm via a hardcoded value or serial command.
**Done when:** an alarm set for two minutes out fires, snoozes for 9, fires again, and
dismisses. State survives a reboot.

### P6 — Set-alarm UI
Encoder-driven. Set hour and minute, toggle alarm on/off. This is the fiddliest phase and
the one that matters most for the actual user — **design for a 10-year-old with no
manual.** Debounce the encoder properly (interrupt-driven state machine, not polling with
delays).
**Done when:** the child can set an alarm unaided on the first try.

### P7 — Hardening
Task watchdog. Daily NTP resync. Alarm state survives reboot mid-alarm. DST transition
verified by manually setting the clock forward. Graceful behavior on WiFi loss.
**Done when:** the alarm fires correctly with the router unplugged and after a
power-cycle 30 seconds before fire time.

### P8 — Live with it
Two weeks on the nightstand, breadboard and all. No new features. Log anything that goes
wrong.

**Only after P8:** the character work begins as v2, and the enclosure as v3.
---

## Notes for later versions

Recorded so they are not designed around now:

- **v2 — Character.** Child draws a character on paper. It is photographed, cleaned,
  quantized, and cut into sprite pieces (head, body, arm, eyelids, mouth shapes). Motion
  comes from runtime transforms in code, not from generated video — this preserves his
  linework exactly. Build a desktop preview harness (SDL/pygame) so animation iteration
  does not require a 45-second flash cycle.
- **v3 — Enclosure.** Child designs it in Tinkercad once the electronics are stable. One
  hard acoustic constraint: the speaker must be sealed into its own chamber with a grille
  opening, not left open-backed. An unbaffled driver lets the rear wave cancel the front
  wave, costing significant volume. This is the cheapest available fix if the alarm proves
  too quiet — pursue it before buying a larger speaker. The arcade button additionally
  requires a 30mm mounting hole in a panel roughly 1.5–5mm thick for its snap-in tabs to
  seat.
- **Maybe never — presence detection.** LD2410C mmWave. High tuning cost, invisible
  failure modes. Only worth it as a "remember when we made it detect you?" moment much
  later.
- **Sounds.** Record the child's own voice. This will outlive every technical decision in
  this document.
