# README images

The images in `docs/images` are rendered, not captured from Rack.
`scenes.cpp` runs the module's sequencer and display code on a demo sequence
and prints each view's LEDs as JSON. `render.js` lays those LEDs over the
panel and encoder SVGs with Rack's jack and screw graphics, and saves each
view with Chromium.

You need a C++ compiler, Node.js with Playwright, and a copy of VCV Rack 2
(for its `res/ComponentLibrary` graphics). From the repository root:

```
g++ -std=c++17 -Isrc tools/screenshots/scenes.cpp src/SpectrumCore.cpp -o scenes
./scenes > scenes.json
node tools/screenshots/render.js scenes.json <Rack>/res/ComponentLibrary docs/images
```

The jack and screw graphics are VCV Rack's component library, used under its
licence.
