# LogicFlow: A Digital Logic and Analog Signal Simulator

CS/CE 224/272 Object-Oriented Programming and Design Methodologies, Fall 2026, Habib University.
Option 2 (Application), C++17 with SFML 3 and TGUI 1.x (the two libraries the course manual allows).

| Member | Name | Student ID | GitHub |
|--------|------|------------|--------|
| A | Arsheel Abbas | aa11163 | arsheelabbas9 |
| B | Hatim Shabbir | hs11045 | hatim1947 |
| C | Rushan Ali | ra11855 | rushan855 |

Build circuits by dragging parts onto a canvas and drawing wires between their pins with the mouse.
The circuit runs live: click a switch and watch the signal travel along glowing wires to the LEDs,
put probes on wires to plot their voltage over time, and open the truth table of any circuit.

## Browser version

The `web/` folder contains a browser-based circuit editor deployed on Vercel. It supports switches,
clocks, DC and sine sources, all seven logic gates, voltage dividers, RC filters, LEDs, analog
simulation, probes and live waveform plots, truth tables, CSV exports, undo/redo, speed control,
sound effects, a persistent user-selectable light/dark theme, and the desktop app's `.lfc` circuit format. Open desktop `.lfc` examples or browser
`.json` exports; Save downloads an `.lfc` file. The browser interface is a web reimplementation of
the desktop GUI and simulator, not the native SFML/TGUI executable.
The browser editor now uses the same component sprites and DejaVu Sans font files as the desktop
build, served locally with the app (no Google Fonts dependency). Image/font license notices are in
`web/assets/licenses/`; asset credits are listed in `CREDITS.md`.

Live site: <https://logicflow-ten.vercel.app/>

To run it locally, serve this repository with any static file server and open the site root configured
to use `web/` as its output directory. For example, with Vercel CLI:

```
npm install --global vercel
vercel
```

The included `vercel.json` publishes the static files in `web/`. To deploy a production version, run
`vercel --prod` from the repository root.

## Install and run (macOS)

```
brew install sfml tgui
```

Then, from this folder, compile and run with one command:

```
clang++ -std=c++17 -O2 -Isrc/model -Isrc/gui src/main.cpp src/model/*.cpp src/gui/*.cpp -I$(brew --prefix)/include -L$(brew --prefix)/lib -ltgui -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system -o LogicFlow && ./LogicFlow
```

Run it from this folder so it finds `assets/` and `examples/`. To open a circuit straight away: `./LogicFlow examples/2_full_adder.lfc`.

Model tests (no window, no libraries needed):

```
clang++ -std=c++17 -Isrc/model tests/model_tests.cpp src/model/*.cpp -o model_tests && ./model_tests
```

## Using it

| Action | How |
|--------|-----|
| Add a part | Drag it from the palette on the left onto the canvas (or click it, then click the canvas) |
| Wire two parts | Drag from an output pin to an input pin (or the other way). Free target pins get a yellow ring |
| Re-route a wire | Drag the input end of a wire to another input; drop it on empty space to delete it |
| Move a part | Drag it (it snaps to the grid) |
| Flip a switch | Click it |
| Rename, change values | Select the part; edit in the panel on the right (`4.7k`, `10u`, `2m` work), then Enter |
| Watch a signal | Click a wire and press **P** (or turn on **Probe tool** and click wires). The waveform panel plots it |
| Truth table | **Truth table** button or Ctrl+T. Switches are the inputs, LEDs the outputs; the live row is highlighted |
| Time | **Pause / Run** (Space), **Step** (.), **Reset** (R), and the **Speed** slider (x0.001 to x100) |
| View | Mouse wheel zooms, right-drag or drag empty space pans, **F** fits the circuit |
| Undo | Ctrl+Z, redo Ctrl+Y or Ctrl+Shift+Z (Cmd on a Mac) |
| Files | New / Open / Save / Save as, File > Open example, CSV export of truth tables and waveforms |

Wiring rules are enforced with a red flash, a sound and a reason in the status bar: one wire per input,
outputs to inputs only, nothing into a switch, nothing out of an LED, no wire to itself, no feedback loops.

### Parts

| Group | Parts |
|-------|-------|
| Inputs | Switch (click for 0/1), Clock (square wave), DC source, Sine source |
| Gates | AND, OR, NOT, XOR, NAND, NOR, XNOR |
| Analog | Voltage divider (R1, R2), RC low-pass filter (R, C) |
| Outputs | LED (lights above 2.5 V) |

### Examples (`examples/`)

1. Half adder 2. Full adder 3. 2-to-1 multiplexer 4. Clock into NOT into RC filter (proposal 1.7)
5. Voltage divider (proposal 1.7; set R2 to 330 to drop under the 2.5 V threshold) 6. Sine into a low-pass filter
7. The full adder file saved by the interim console demo, still loads (its outputs become LEDs)

## Project layout

```
src/model/   the simulator: no SFML or TGUI here, it can be tested on its own
src/gui/     the window: views, panels and the canvas editor
src/main.cpp finds the asset folder and starts the app
assets/      sprites, sounds, font, GUI theme and their licences (see CREDITS.md)
examples/    ready-made circuits
tests/       83 automated checks for the model, including every proposal 1.7 test case
docs/        design notes and class diagram source
```

## Design and grading checklist

See `docs/DESIGN.md` for the class diagram (Mermaid source for the draw.io version), the OOP checklist,
SOLID and the design patterns, with the file each one is in.

## Known limitations

No feedback loops (latches and flip-flops), ideal parts with no loading effects, one time step of delay
per part, at most 6 switches and 10 LEDs per truth table, at most 6 probes at a time.
Undo restarts the probe recordings (the circuit is rebuilt from a snapshot).
