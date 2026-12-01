// Prints the LED matrix for each README image as JSON, using the module's own
// sequencer and display code. Used by render.js; see README.md in this folder.
#include "SpectrumCore.hpp"

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

using namespace spectrum;

static const double DT = 1.0 / 48000.0;

// A short demo sequence that gives every view something to show.
static void demo(Core& c) {
	const int pitch[8] = {48, 55, 60, 63, 58, 67, 62, 51};
	const int gateLen[8] = {6, 3, 8, 4, 2, 7, 5, 6};
	const int gatePos[8] = {0, 2, 0, 1, 3, 0, 2, 0};
	const int steps[8] = {0, 1, 3, 0, 2, 0, 5, 1};
	const int stepdiv[8] = {1, 1, 2, -2, 1, 0, 3, -1};
	const int slide[8] = {0, 3, 0, 8, 0, 5, 0, 2};
	const int ratchet[8] = {0, 2, 0, 4, 0, 0, 3, 0};
	const int ratchetMode[8] = {0, 0, 1, 0, 3, 0, 4, 2};
	const int uPitch[8] = {0, 2, -1, 0, 4, -3, 1, 0};
	const int jumpback[8] = {0, 0, 0, 0, 3, 0, 0, 0};
	const int loopback[8] = {1, 1, 1, 1, 2, 1, 1, 1};
	const int style[8] = {0, 1, 2, 3, 4, 5, 6, 0};
	const int aux[8] = {1, 0, 2, 3, 0, 1, 2, 0};
	for (int i = 0; i < NUM_STAGES; i++) {
		Stage& s = c.stage[i];
		s.pitch = pitch[i];
		s.gateLen = s.gateLenLast = gateLen[i];
		s.gatePos = gatePos[i];
		s.steps = steps[i];
		s.stepdiv = stepdiv[i];
		s.slide = slide[i];
		s.ratchet = ratchet[i];
		s.ratchetMode = ratchetMode[i];
		s.uPitch = uPitch[i];
		s.jumpback = jumpback[i];
		s.loopback = loopback[i];
		s.gateStyle = style[i];
		s.aux = aux[i];
	}
	c.set.scale = 0;
	c.set.realbpm = 120;
}

// Run until `stage` is playing with its gate open, so the playhead shows.
static void playTo(Core& c, int stage) {
	Inputs in;
	for (int i = 0; i < 48000 * 20; i++) {
		c.process(DT, in);
		if (c.currentStage() == stage && c.gateIsOpen())
			return;
	}
}

struct Scene {
	std::string name;
	std::function<void(Core&)> setup;
};

int main() {
	std::vector<Scene> scenes = {
		{"hero", [](Core& c) { c.edit = {2, MODE_PITCH, true}; }},
		{"menu_pitch", [](Core& c) { c.edit = {0, MODE_PITCH, false}; }},
		{"menu_bpm", [](Core& c) { c.edit = {0, MODE_BPM, false}; }},
		{"menu_play", [](Core& c) { c.edit = {0, MODE_PLAY, false}; }},
		{"edit_pitch", [](Core& c) { c.edit = {2, MODE_PITCH, true}; }},
		{"edit_pulses", [](Core& c) { c.edit = {2, MODE_PULSES, true}; }},
		{"edit_gate", [](Core& c) { c.edit = {2, MODE_GATE_LEN, true}; }},
		{"edit_slide", [](Core& c) { c.edit = {2, MODE_SLIDE, true}; }},
		{"edit_ratchet", [](Core& c) { c.edit = {2, MODE_RATCHET, true}; }},
		{"edit_ratchet_mode", [](Core& c) { c.edit = {2, MODE_RATCHET_MODE, true}; }},
		{"edit_micro", [](Core& c) { c.edit = {2, MODE_MICRO_PITCH, true}; }},
		{"edit_jump", [](Core& c) { c.edit = {2, MODE_JUMP_BACK, true}; }},
		{"edit_loop", [](Core& c) { c.edit = {2, MODE_LOOP_BACK, true}; }},
		{"edit_envelope", [](Core& c) { c.edit = {2, MODE_ENVELOPE, true}; }},
		{"edit_aux", [](Core& c) { c.edit = {2, MODE_AUX_OUT, true}; }},
		{"edit_scale", [](Core& c) { c.set.scale = 3; c.edit = {0, MODE_SCALE, true}; }},
		{"edit_key", [](Core& c) { c.set.key = 6; c.edit = {0, MODE_KEY, true}; }},
		{"edit_bpm", [](Core& c) { c.set.realbpm = 128; c.edit = {0, MODE_BPM, true}; }},
		{"edit_length", [](Core& c) { c.set.length = 5; c.edit = {0, MODE_PLAY_LEN, true}; }},
		{"edit_play_mode", [](Core& c) { c.set.masterPlayMode = 2; c.setPlayMode(); c.edit = {0, MODE_PLAY_MODE, true}; }},
	};

	printf("{\n");
	for (size_t k = 0; k < scenes.size(); k++) {
		Core c;
		demo(c);
		scenes[k].setup(c);
		playTo(c, 3);
		c.animate(0.2);  // a moment into the menu's pulse animation
		CRGB leds[NUM_LEDS];
		c.render(leds);
		printf("  \"%s\": [", scenes[k].name.c_str());
		for (int i = 0; i < NUM_LEDS; i++)
			printf("\"#%02x%02x%02x\"%s", leds[i].r, leds[i].g, leds[i].b, i < NUM_LEDS - 1 ? "," : "");
		printf("]%s\n", k < scenes.size() - 1 ? "," : "");
	}
	printf("}\n");
	return 0;
}
