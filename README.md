# Nobots Spectrum for VCV Rack

<img src="docs/images/hero.png" alt="The Spectrum module: an 8x8 LED matrix with icons around it, three encoders and eight jacks" width="260" align="right">

An eight-stage sequencer for VCV Rack 2, ported from the Spectrum hardware
(Teensy, 2015). An 8x8 RGB LED matrix shows the sequence and the menu, three
encoders edit it, and eight jacks connect it to the rest of the rack.

Each stage has its own pitch, number of steps, gate length and position,
slide, ratchets, envelope shape and aux outputs. Stages can jump back and
repeat, and the sequence can play forwards, backwards, ping-pong, at random
or in a random walk. Pitches are quantised to one of 30 scales.

The panel follows the Nobots panel style. The images on this page are
rendered from the module's own panel, display code and Rack's jack and screw
graphics (see [`tools/screenshots`](tools/screenshots)). They are not screen
captures from Rack.

<br clear="right">

## Install

Download the `.vcvplugin` file for your computer from the
[releases page](https://github.com/jamescarruthers/spectrum-vcv/releases),
put it in the Rack 2 plugins folder, and restart Rack:

| Computer | File | Folder |
| --- | --- | --- |
| Windows | `win-x64` | `%LOCALAPPDATA%\Rack2\plugins-win-x64` |
| Mac, Apple Silicon | `mac-arm64` | `~/Library/Application Support/Rack2/plugins-mac-arm64` |
| Mac, Intel | `mac-x64` | `~/Library/Application Support/Rack2/plugins-mac-x64` |
| Linux | `lin-x64` | `~/.local/share/Rack2/plugins-lin-x64` |

## Quick start

1. Add Spectrum to a patch. It starts playing at once, on its own clock at
   120 BPM.
2. Patch PITCH to an oscillator's V/oct input and GATE to an envelope or a
   VCA.
3. Click MODE to open the pitch editor. Turn MODE to choose a stage, turn
   VALUE to change its note, and turn ALT to move it up or down an octave.
4. Click MODE again to go back to the menu, turn MODE to choose another mode,
   and click to edit it.

## Controls

| Encoder | Turn | Click |
| --- | --- | --- |
| MODE | Menu: choose a mode. Editor: choose a stage. | Open or close the editor. On the play mode, play or stop. |
| ALT | Editor: change the mode's second value (see [Modes](#modes)). | Play or stop. |
| VALUE | Editor: change the value for the selected stage. | Reset to the first stage. |

Drag an encoder up or down to turn it; hold Ctrl (Cmd on a Mac) for finer movement. Click
without dragging to press it. The scroll wheel turns the encoders only when
"Scroll wheel knob control" is on in Rack's View menu. Edits made with ALT and
VALUE can be undone with Rack's undo. The encoders cannot be MIDI-mapped.

| Jack | Function |
| --- | --- |
| CLK | Clock in. Each rising edge is one step. Unpatched, the internal clock runs at the BPM setting, four steps to the beat. The module learns the clock's rate from the time between pulses, so the first gate after you patch a clock stays open until the second pulse. |
| RST | Reset in. The next clock plays the first stage. A reset up to 2 ms after a clock counts as arriving with it. |
| CV A | Stage select: 0 to 10V spread across the stages that play. Overrides the play mode while patched. |
| CV B | Gate length offset: ±5V adds or removes up to 8 eighths. |
| PITCH | 1V/octave, with C4 (MIDI note 60) at 0V. While stopped, it follows the stage selected in the editor, so you can tune by ear. |
| GATE | Gate or envelope, 0 to 10V, shaped by the stage's envelope setting. |
| AUX A, AUX B | Gates, 0 or 10V, on the stages assigned to them. |

## The menu

The matrix has two views: the menu, where you choose a mode, and the editor,
where you change it.

In the menu, an icon for each mode is printed around the matrix: modes 0 to 6
down the left side, 7 to 13 along the bottom, and 14 to 19 up the right side.
The LED beside the chosen mode's icon pulses, and the matrix draws the icon
large. The top row flashes the stage that is playing.

<table>
<tr>
<td><img src="docs/images/menu_pitch.png" alt="Menu with the pitch mode chosen" width="260"></td>
<td><img src="docs/images/menu_bpm.png" alt="Menu with the BPM mode chosen" width="260"></td>
<td><img src="docs/images/menu_play.png" alt="Menu with the play mode chosen" width="260"></td>
</tr>
<tr>
<td>Pitch: the LED beside the note icon, top left, is lit.</td>
<td>BPM: a clock, with the LED beside it on the right.</td>
<td>Play: the pause sign shows that the sequence is running. Click MODE to stop it.</td>
</tr>
</table>

## The editor

Click MODE in the menu to open the editor for that mode. In the stage modes,
each column is a stage, left to right. The stage you are editing has a white
overlay; turn MODE to move it. The stage that is playing lights brighter.

In the images below, the editor is on stage 2 and stage 3 is playing.

<table>
<tr>
<td><img src="docs/images/edit_pitch.png" alt="Pitch editor" width="260"></td>
<td><img src="docs/images/edit_pulses.png" alt="Pulses editor" width="260"></td>
<td><img src="docs/images/edit_gate.png" alt="Gate length editor" width="260"></td>
</tr>
<tr>
<td><b>Pitch.</b> The bright LED is the note: C at the bottom up to B at the top, with sharps lighting the two rows either side. The dim LED marks the octave.</td>
<td><b>Pulses and pulse mode.</b> The column's height is the number of steps. Each gate's steps share a colour, alternating red and teal. Past 8 steps, the count starts again from the bottom with brighter LEDs.</td>
<td><b>Gate length.</b> The green bar is the gate length, raised off the bottom by the gate position. Grey shows the length after CV B.</td>
</tr>
<tr>
<td><img src="docs/images/edit_slide.png" alt="Slide editor" width="260"></td>
<td><img src="docs/images/edit_ratchet.png" alt="Ratchet editor" width="260"></td>
<td><img src="docs/images/edit_ratchet_mode.png" alt="Ratchet mode editor" width="260"></td>
</tr>
<tr>
<td><b>Slide.</b> The bar's height is how far the pitch glides towards the next stage. Gold slides over the gate, orange over the whole stage.</td>
<td><b>Ratchet.</b> The bar's height is the number of gates in each step.</td>
<td><b>Ratchet mode.</b> Lights the steps that ratchet, from the top: all, even, odd, first or last.</td>
</tr>
<tr>
<td><img src="docs/images/edit_micro.png" alt="Micro-pitch editor" width="260"></td>
<td><img src="docs/images/edit_jump.png" alt="Jump back editor" width="260"></td>
<td><img src="docs/images/edit_loop.png" alt="Loop back editor" width="260"></td>
</tr>
<tr>
<td><b>Micro-pitch.</b> Quarter tones up from the middle, or down. Two dim LEDs mean no offset.</td>
<td><b>Jump back.</b> After this stage, jump back this many stages.</td>
<td><b>Loop back.</b> How many times the jump back repeats before the sequence moves on.</td>
</tr>
<tr>
<td><img src="docs/images/edit_envelope.png" alt="Envelope editor" width="260"></td>
<td><img src="docs/images/edit_aux.png" alt="Aux out editor" width="260"></td>
<td><img src="docs/images/edit_length.png" alt="Play length editor" width="260"></td>
</tr>
<tr>
<td><b>Envelope.</b> The shading sketches the shape of the GATE output, and the brighter LED gives its number.</td>
<td><b>Aux out.</b> Top half: aux A. Bottom half: aux B. Full column: both.</td>
<td><b>Play length.</b> Stages past the end of the sequence are dimmed. Shift looks the same.</td>
</tr>
</table>

The global modes fill the matrix with one setting:

<table>
<tr>
<td><img src="docs/images/edit_scale.png" alt="Scale editor" width="190"></td>
<td><img src="docs/images/edit_key.png" alt="Key editor" width="190"></td>
<td><img src="docs/images/edit_bpm.png" alt="BPM editor" width="190"></td>
<td><img src="docs/images/edit_play_mode.png" alt="Play mode editor" width="190"></td>
</tr>
<tr>
<td><b>Scale.</b> The name scrolls past a letter at a time (D for Dorian). The coloured marks at the sides give the scale's number.</td>
<td><b>Key.</b> The root note, here F#.</td>
<td><b>BPM.</b> The last two digits, with a dot for each hundred along the second row: 128 here. A patched clock shows CLK.</td>
<td><b>Play mode.</b> An arrow for the direction, here ping-pong.</td>
</tr>
</table>

## Modes

| # | Mode | VALUE | ALT |
| --- | --- | --- | --- |
| 0 | Pitch | Next note in the scale | Octave up or down |
| 1 | Pulses | Steps in the stage, 1 to 16 | |
| 2 | Pulse mode | Rest, hold, single last, single first, every step, or groups of 2 or more steps | |
| 3 | Gate length | Length, 1 to 8 eighths of a step | Gate position (delay) |
| 4 | Slide | Glide towards the next stage's pitch, 0 to 8 | Slide over the gate or over the whole stage |
| 5 | Ratchet | Gates per step, 0 to 8 | |
| 6 | Ratchet mode | All, even, odd, first or last steps | |
| 7 | Micro-pitch | Quarter-tone offset, -4 to +4 | |
| 8 | Jump back | Jump back this many stages after this one | |
| 9 | Loop back | How many times to jump back | |
| 10 | Envelope | Square, saw, inverted saw, sine, inverted sine, theakwap, inverted theakwap | |
| 11 | Aux out | Off, aux A, aux B, both | |
| 13 | Scale | 30 scales | |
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
  length.
- After a reset, and on start-up, the next clock plays the first stage. The
  firmware advanced first, so it skipped that stage.
- An external clock is used whenever CLK is patched, instead of setting BPM
  to 0.
- Pitch output is standard 1V/octave. The firmware's DAC curve was not
  linear within the octave.
- Gate and aux outputs are 0 to 10V, the Rack standard, rather than 0 to 5V.
- Every gate retriggers. At gate length 8 the firmware joined steps into one
  long gate; now there is a 1 ms gap before each new gate, and the same for
  the aux outputs.
- Ratchets only repeat on the steps their ratchet mode selects, and keep a
  short gap so each one retriggers. The ratchet mode display matches the
  steps that ratchet.
- Hold mode plays one gate across the stage instead of restarting it on every
  step.
- A slide heads for the stage that will actually play next, whatever the play
  mode and length, and stops at the target pitch. The firmware slid towards
  the next stage by number and overshot.
- A slide over the gate holds the stage's own pitch until its gate opens.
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

`make dist` needs `zstd`. GitHub Actions builds every push for Windows, Mac
and Linux (`.github/workflows/build.yml`), and a tag that starts with `v`
publishes a release.

The port lives in `src/SpectrumCore.cpp`, which has no Rack dependencies;
`src/Spectrum.cpp` wraps it as a Rack module. The original firmware is in
`firmware/` for reference.

The panel (`res/Spectrum.svg`) and the encoder graphics (`res/Encoder*.svg`)
are generated by `tools/make_panel.py`, which needs fontTools
(`pip install fonttools`). The panel follows the Nobots style: dotted band,
hatching behind the outputs, zigzag band and the compact N logo
(`tools/art/nobots_n_logo.svg`, from the Octopodes panel artwork). Labels use
Jost (`tools/fonts`, SIL Open Font License) in place of the house typeface
Brother 1816. The mode icons around the matrix come from the firmware's
bitmaps. After changing the layout, run `python3 tools/make_panel.py`, keep
the positions in `SpectrumWidget` (`src/Spectrum.cpp`) in step, and render the
images again ([`tools/screenshots`](tools/screenshots)).
