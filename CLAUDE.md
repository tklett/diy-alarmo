# Nightstand Alarm Clock

An ESP32-S3 alarm clock, built by a father and son for a 10-year-old. The child cannot
have the commercial device that inspired it, so this one is being built instead — which
means it has to genuinely work every morning, and it has to be visibly *his*.

Phase roadmap and current progress: **`ROADMAP.md`**. Read it before starting work.

## Success criteria

1. Correct time always, including after a power cut and across a DST change.
2. An alarm can be set and turned off by a 10-year-old without help or instructions.
3. The alarm fires. Every time. Including with the router unplugged.
4. It has run on an actual nightstand for two weeks without intervention.

## Explicit non-goals

- Character graphics, sprites, animation of any kind
- The mmWave presence sensor
- Battery power
- Enclosure design
- Web UI, app, phone pairing, cloud anything

---

## Working agreement

These constraints exist because the owner is new to embedded development and is
deliberately managing how much of this codebase he does not understand.

**Do not build ahead of the current phase in `ROADMAP.md`.** If we are on P2, do not
scaffold P5. Do not create empty modules "for later." Do not add abstraction layers in
anticipation of non-goals. When a phase's acceptance criteria are met, stop and say so.

**Firmware is read, not accepted.** For anything touching hardware — SPI setup, I2S
clocking, interrupt handlers, timer configuration — write the code and then explain what
each configuration value does and why, in plain language. The owner needs to debug this
himself at 6 a.m. with no debugger and printf over serial. Prefer obvious code over
clever code, always.

**Tooling is free.** Build scripts, asset converters, test harnesses, throwaway utilities
— write these without ceremony. Their output is immediately verifiable and nothing
depends on understanding the internals.

**One hardware component at a time.** Never introduce two new pieces of hardware in a
single step. When something doesn't work, the cause must be unambiguous.

**Ask before assuming.** If a phase is ambiguous, ask rather than picking a
reasonable-seeming default.

---
## Hardware manifest

| Component | Part | Interface |
|---|---|---|
| MCU board | ESP32-S3-DevKitC-1, N16R8 (16MB flash, 8MB octal PSRAM) | USB-C |
| Display | 2.8" ILI9341, 320×240, 3.3V logic | SPI |
| Real-time clock | DS3231 "ZS-042" module + **LIR2032** rechargeable cell | I2C |
| Audio amp | MAX98357A, mono class-D | I2S |
| Speaker | 3W 4Ω, ~40mm | — |
| Input (nav) | KY-040 rotary encoder with push switch | GPIO |
| Input (dismiss) | 30mm arcade button | GPIO |
| Power | 5V 2A USB-C, mains | — |

Assembly is on a breadboard with jumper wires. No soldering in this build beyond
pre-soldering header pins.

### Hardware notes that will cause bugs if ignored

- The display is the red **"2.8 TFT SPI 240X320 V1.2"** board, 14-pin single-row header,
  ILI9341 driver, XPT2046 resistive touch controller.
- **Power the display at 3.3V, not 5V.** This board revision may have no onboard
  regulator and no level shifters despite vendor claims of 5V tolerance. 3.3V is correct
  and carries no downside.
- The **microSD socket is on a separate 4-pad header** (`SD_CS`, `SD_MOSI`, `SD_MISO`,
  `SD_SCK`) at the board's bottom edge, electrically independent of the display SPI
  lines. Leave unwired. No bus contention.
- **Touch is unused.** Leave `T_CLK`, `T_CS`, `T_DIN`, `T_DO`, `T_IRQ` unconnected.
  Resistive touch requires firm stylus pressure and is unsuitable for the actual user.
- **All pin labels are silkscreened on the board's back**, so the order is mirrored when
  wiring from the front. Verify VCC and GND with a multimeter before first power-on.
- **Backlight current is unverified.** `Q1` appears to be a driver transistor, which would
  mean the `LED` pin can be PWM'd directly from GPIO. Confirm by measuring current in
  series on the LED line at full brightness: under 10mA is safe; 40mA+ requires an
  external NPN (2N2222, 1kΩ base resistor) between GPIO 15 and the LED pin.
- **RTC battery: use a LIR2032, never a CR2032.** The ZS-042 module has an onboard
  trickle-charging circuit intended for a rechargeable LIR2032. Fitting a
  non-rechargeable CR2032 causes the board to continuously attempt to charge a primary
  lithium cell — a leakage and venting risk, unacceptable in a device that sits beside a
  sleeping child. The LIR2032 recharges from mains power and holds timekeeping for well
  over a year unpowered, far exceeding what a power blip requires.
- **Power the board from a USB-A source, not USB-C-to-USB-C.** A USB-C source only
  supplies 5V when the sink presents 5.1kΩ pull-downs on its CC pins. Clone DevKitC-1
  boards frequently omit these, in which case a USB-C charger delivers nothing with no
  diagnostic indication. A USB-A charger (5V 2A or better) with a USB-A-to-C cable has no
  such negotiation. Use a thick cable — voltage drop across thin conductors during alarm
  playback causes brownout resets that present as firmware crashes.
- **Arcade button uses 0.110" (2.8mm) spade tabs, not Dupont-compatible pins.** A wire
  harness with .110" female quick-disconnects is required. Dupont connectors pushed onto
  spade tabs make intermittent contact, producing failures that present as software bugs.
- **Wire the button's COM and NO terminals, not NC.** The microswitch is SPDT. With the
  ESP32 internal pullup enabled on GPIO 41, COM+NO reads LOW when pressed. Using NC
  inverts this and the alarm will dismiss continuously.
- **KY-040 encoder supply is 3.3V, not 5V.** The module's onboard 10kΩ pullups on CLK and
  DT are tied to its `+` pin; supplying 5V would place 5V on GPIO 1 and GPIO 2. Most
  revisions have no pullup on `SW` — enable the ESP32 internal pullup on GPIO 42 in
  software.
- **Fit 100nF ceramic capacitors from CLK→GND, DT→GND, and SW→GND on the encoder.** The
  KY-040's reputation for erratic counting is largely absent hardware debouncing. Install
  these before writing P6 logic so software is not being debugged against a lying input.
- **The KY-040 produces four quadrature state changes per physical detent.** Count
  complete cycles, not edges, or one click will advance the value by four.
- **Amp supply is 5V, display supply is 3.3V.** These differ deliberately. The MAX98357A's
  output power scales with supply voltage; at 3.3V it delivers roughly a third the volume.
  Wire amp `VIN` to the DevKitC 5V pin. I2S logic remains 3.3V in both cases.
- **Generate mono audio by writing identical samples to both L and R channels.** The
  MAX98357A's `SD` pin selects channel by voltage threshold as well as controlling
  shutdown, and driving it to 3.3V yields left-channel-only on most modules. Writing
  identical L/R data makes channel selection irrelevant, freeing `SD` to be used purely
  as an enable line.
- **Speaker output is bridge-tied.** Neither speaker terminal connects to ground, and the
  output must not feed another amplifier — it is a ~300kHz PWM waveform averaged by the
  speaker coil.
- **Amp `GAIN` pin left floating = 9dB.** If alarm volume proves insufficient, tie to GND
  for 12dB or through 100kΩ to GND for 15dB. Prefer software volume and headroom over
  maximum hardware gain.
- **Fit a 470µF electrolytic across amp VIN/GND.** Class-D current spikes without local
  bulk capacitance cause clicking, brownout resets, and display corruption at high volume
  — symptoms that mimic software bugs.
- The **MAX98357A pops audibly** when its SD (shutdown) pin is enabled. Manage this
  explicitly — see P4.
- The N16R8 uses **octal PSRAM**, which consumes GPIO 26–37. Those pins do not exist for
  our purposes.
- **GPIO 38 and 48** drive the onboard RGB LED depending on board revision. Avoid both.
- **GPIO 19/20** are USB D−/D+. **GPIO 43/44** are UART0 (serial monitor). **GPIO 0, 3,
  45, 46** are strapping pins. All avoided in the pin map.

---

## Pin map

This is fixed. Do not reassign without asking.

```
DISPLAY (ILI9341, SPI)  -- labels as silkscreened on the module
  VCC ........ 3V3        (NOT 5V)
  GND ........ GND
  SCK ........ GPIO 12
  SDI(MOSI) .. GPIO 11
  SDO(MISO) .. GPIO 13     (optional; omit if unused)
  CS ......... GPIO 10
  DC ......... GPIO  9
  RESET ...... GPIO 14
  LED ........ GPIO 15     (LEDC PWM — must be dimmable)

  T_CLK, T_CS, T_DIN, T_DO, T_IRQ ...... unconnected
  SD_CS, SD_MOSI, SD_MISO, SD_SCK ...... unconnected

AUDIO (MAX98357A, I2S)
  BCLK ....... GPIO  5
  LRCLK/WS ... GPIO  4
  DIN ........ GPIO  6
  SD (shdn) .. GPIO  7     (pop suppression)

RTC (DS3231, I2C)
  SDA ........ GPIO  8
  SCL ........ GPIO 17

INPUT
  ENC_A ...... GPIO  1
  ENC_B ...... GPIO  2
  ENC_SW ..... GPIO 42
  BIG_BUTTON . GPIO 41
```

Encoder and button lines use internal pull-ups; wire the common side to GND.

---

## Technical decisions

**Framework:** Arduino-ESP32 under PlatformIO. Chosen for documentation density over
ESP-IDF's superior architecture — when something breaks, answers must be findable.

**Display library:** TFT_eSPI, used directly. **Do not introduce LVGL in this build.**
LVGL is the right choice for v2's character animation and menu polish, but it is a large
dependency that obscures what the hardware is doing, and P0–P8 do not need it. Keep
rendering code isolated enough that a later migration is not painful.

**Persistence:** NVS (Preferences) for settings. LittleFS for audio assets.

**Structure:** Keep timekeeping, display, audio, input, and alarm logic in separate
translation units with narrow interfaces. Not for architectural elegance — so that a
failure can be localized to one file.

