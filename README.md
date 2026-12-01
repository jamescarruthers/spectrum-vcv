# Spectrum for VCV Rack

An eight-stage sequencer for VCV Rack 2, ported from the Spectrum hardware
firmware (Teensy, 2015). The module has an 8x8 RGB LED matrix, three
encoders and eight jacks.

The original firmware is kept in `firmware/` for reference. The port lives in
`src/SpectrumCore.cpp`, which has no Rack dependencies; `src/Spectrum.cpp`
wraps it as a Rack module.

## Download

Builds for Windows, Mac and Linux are on the
[releases page](https://github.com/jamescarruthers/spectrum-vcv/releases).
Download the `.vcvplugin` file for your computer, put it in the Rack 2
plugins folder, and restart Rack:

| Computer | File | Folder |
| --- | --- | --- |
| Windows | `win-x64` | `%LOCALAPPDATA%\Rack2\plugins-win-x64` |
| Mac, Apple Silicon | `mac-arm64` | `~/Library/Application Support/Rack2/plugins-mac-arm64` |
| Mac, Intel | `mac-x64` | `~/Library/Application Support/Rack2/plugins-mac-x64` |
| Linux | `lin-x64` | `~/.local/share/Rack2/plugins-lin-x64` |

GitHub Actions builds every push (`.github/workflows/build.yml`). Pushing a
tag that starts with `v` publishes a release.

## Panel

| Control | Turn | Click |
| --- | --- | --- |
| MODE | Menu: choose a mode. Editor: choose a stage. | Open or close the editor. On the play mode, play or stop. |
| ALT | Editor: change the second value of the mode (see below). | Play or stop. |
| VALUE | Editor: change the value for the selected stage. | Reset to the first stage. |

Drag a knob up or down to turn it. Hold Ctrl while dragging for finer
movement. Click without dragging to press it. The scroll wheel turns the knobs
only when "Scroll wheel knob control" is on in Rack's View menu.

Edits made with ALT and VALUE can be undone with Rack's undo. The encoders
cannot be MIDI-mapped.

| Jack | Function |
| --- | --- |
| CLK | Clock in. When patched, each rising edge is one step. When not patched, the internal clock runs at the BPM setting (four steps per beat). The module learns the clock's rate from the time between pulses, so the first gate after you patch a clock stays open until the second pulse. |
| RST | Reset in. The next clock plays the first stage. A reset up to 2 ms after a clock counts as arriving with it. |
| CV A | Stage select, 0 to 10V across the active stages. Overrides the play mode while patched. |
| CV B | Gate length offset, ±5V = ±8 eighths. |
| PITCH | 1V/octave. MIDI note 60 (C4) = 0V. While stopped, it follows the stage selected in the editor, so you can tune by ear. |
| GATE | Gate or envelope, 0 to 10V. |
| AUX A, AUX B | Gates, 0 or 10V, for stages assigned to them. |

## Modes

The panel has an icon for each mode printed around the matrix: modes 0 to 6
down the left side, 7 to 13 along the bottom, and 14 to 19 up the right side.
In the menu, the LED beside the current mode's icon pulses and the matrix
shows the icon large. The top row flashes the playing stage. In the
editor, each column is a stage, left to right, and the selected stage is lit
white.

| # | Mode | VALUE | ALT |
| --- | --- | --- | --- |
| 0 | Pitch | Next note in the scale | Octave up or down |
| 1 | Pulses | Steps in the stage, 1 to 16 | |
| 2 | Pulse mode | Rest, hold, single last, single first, every step, or groups of 2 or more steps | |
| 3 | Gate length | Length, 1 to 8 eighths of a step | Gate position (delay) |
| 4 | Slide | Glide to the next stage's pitch, 0 to 8 | Slide over the gate or over the whole stage (orange) |
| 5 | Ratchet | Gates per step, 0 to 8 | |
| 6 | Ratchet mode | All, even, odd, first or last steps | |
| 7 | Micro-pitch | Quarter-tone offset, -4 to +4 | |
| 8 | Jump back | Jump back this many stages after this one | |
| 9 | Loop back | How many times to jump back | |
| 10 | Envelope | Square, saw, inverted saw, sine, inverted sine, theakwap, inverted theakwap | |
| 11 | Aux out | Off, aux A, aux B, both | |
| 13 | Scale | 30 scales; the name scrolls across the matrix | |
| 14 | Key | C to B | |
| 15 | BPM | 1 to 799 | Steps of 10 |
| 16 | Shift | Rotate all stages left or right | |
| 17 | Play length | Number of stages played, 1 to 8 | |
| 18 | Play mode | Forwards, backwards, ping-pong, random, brownian forwards, brownian backwards | |
| 19 | Play | Click MODE to play or stop | |

Mode 12 had no function in the firmware, so the menu skips it.

## Changes from the firmware

The port keeps the firmware's behaviour and display, with these changes:

- The second encoder had no function in the firmware. It now edits a second
  value per mode, as listed above, and its switch starts and stops the
  sequence.
- The CV inputs were read only in commented-out code. CV A now selects the
  stage (the firmware's unfinished "auxa" mode) and CV B offsets the gate
  length (the grey bar in the gate length view shows the result).
- After a reset, and on start-up, the next clock plays the first stage. The
  firmware advanced first, so it skipped that stage.
- An external clock is used whenever CLK is patched, instead of setting BPM
  to 0.
- Pitch output is standard 1V/octave. The firmware's DAC curve was not
  linear within the octave.
- Gate and aux outputs are 0 to 10V, the Rack standard, rather than 0 to 5V.
- Ratchets only repeat on the steps their ratchet mode selects, and keep a
  short gap so each one retriggers. The ratchet mode display now matches the
  steps that ratchet.
- Hold mode plays one gate across the stage instead of restarting it on every
  step.
- Slides stop at the target pitch instead of overshooting.
- A slide heads for the stage that will actually play next, whatever the play
  mode and length. The firmware always slid towards the next stage by number.
- A slide over the gate holds the stage's own pitch until its gate opens.
- Every gate retriggers. At gate length 8 the firmware joined steps into one
  long gate; now there is a 1 ms gap before each new gate, and the same for
  the aux outputs.
- The pitch display shows the note that plays after the scale and key are
  applied, and turning the pitch starts from that note.
- Pitch stops at C-1 and B8 instead of wrapping round.
- Cutting the number of steps also cuts a pulse group that no longer fits.
- Shortening the sequence or rotating the stages during a jump-back cancels
  the jump, which otherwise blocked jump-backs until a reset.
- The gate length view shows the gate position.
- The 30th scale (Enigmatic) can be selected.

## Building

Install the [VCV Rack 2 SDK](https://vcvrack.com/manual/Building#Building-Rack-plugins), then:

```
make RACK_DIR=<path to Rack-SDK>
make RACK_DIR=<path to Rack-SDK> install
```

`make dist` needs `zstd`.

The panel, `res/Spectrum.svg`, is generated. Its labels use the firmware's ZX
Spectrum font. After changing the layout, run:

```
python3 tools/make_panel.py
```

and keep the positions in `SpectrumWidget` (`src/Spectrum.cpp`) in step.
