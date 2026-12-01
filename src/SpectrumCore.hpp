// SpectrumCore - the Spectrum sequencer firmware, ported from Teensy/Arduino
// to plain C++ so it can run inside a VCV Rack module.
//
// Original firmware: seq.cpp, io.cpp, display.cpp by James Carruthers (2015).
// Hardware timing (micros(), Metro, Bounce, Rotary, SPI DAC, FastLED) is
// replaced by a per-sample tick, explicit clock/reset edges, encoder events
// and an RGB frame buffer.
#pragma once
#include <cstdint>

namespace spectrum {

// Minimal stand-in for FastLED's CRGB, with the operations the firmware uses.
struct CRGB {
	uint8_t r = 0, g = 0, b = 0;

	CRGB() {}
	CRGB(uint8_t r, uint8_t g, uint8_t b) : r(r), g(g), b(b) {}
	CRGB(uint32_t hex) : r((hex >> 16) & 0xff), g((hex >> 8) & 0xff), b(hex & 0xff) {}

	CRGB& fadeLightBy(uint8_t amount);
	CRGB& maximizeBrightness();
	CRGB& operator+=(const CRGB& o);

	static CRGB hsv(uint8_t h, uint8_t s, uint8_t v);

	enum : uint32_t {
		Black = 0x000000,
		White = 0xFFFFFF,
		Grey = 0x808080,
		Red = 0xFF0000,
		DarkRed = 0x8B0000,
		Green = 0x008000,
		DarkGreen = 0x006400,
		DarkBlue = 0x00008B,
		Purple = 0x800080,
		Yellow = 0xFFFF00,
		Gold = 0xFFD700,
		Orange = 0xFFA500,
		Teal = 0x008080,
	};
};

static const int NUM_STAGES = 8;
static const int NUM_LEDS = 64;
static const int NUM_MODES = 20;

enum Mode {
	MODE_PITCH = 0,
	MODE_PULSES,
	MODE_PULSE_MODE,
	MODE_GATE_LEN,
	MODE_SLIDE,
	MODE_RATCHET,
	MODE_RATCHET_MODE,
	MODE_MICRO_PITCH,
	MODE_JUMP_BACK,
	MODE_LOOP_BACK,
	MODE_ENVELOPE,
	MODE_AUX_OUT,
	MODE_UNUSED,
	MODE_SCALE,
	MODE_KEY,
	MODE_BPM,
	MODE_SHIFT,
	MODE_PLAY_LEN,
	MODE_PLAY_MODE,
	MODE_PLAY,
};

struct Stage {
	int pitch = 36;       // MIDI note number, 0 to 119
	int uPitch = 0;       // quarter-tone offset, -4 to +4
	int steps = 0;        // 0 to 15 = 1 to 16 clock steps
	int ratchet = 0;      // 0 = off, 1 to 8 sub-gates
	int ratchetMode = 0;  // 0 all, 1 even, 2 odd, 3 first, 4 last
	int jumpback = 0;     // how far to jump back, 0 to 8
	int loopback = 1;     // how many times to repeat the jump, 1 to 8
	int gateLen = 6;      // 0 to 8 eighths of a step
	int gateLenLast = 6;  // gate length after CV modulation (for display)
	int gatePos = 0;      // 0 to 7 eighths of a step
	int gateStyle = 0;    // 0 square, 1 saw, 2 inv saw, 3 sine, 4 inv sine, 5 theakwap, 6 inv theakwap
	int stepdiv = 1;      // -3 rest, -2 hold, -1 single last, 0 single first, 1 repeat, >1 grouped
	int slideMode = 0;    // 0 over gate, 1 over stage
	int slide = 0;        // 0 to 8
	int aux = 0;          // 0 off, 1 aux A, 2 aux B, 3 both
};

struct Inputs {
	bool clock = false;          // rising edge this sample
	bool reset = false;          // rising edge this sample
	bool clockConnected = false;
	bool cvAConnected = false;
	float cvA = 0.f;             // volts
	bool cvBConnected = false;
	float cvB = 0.f;             // volts
};

struct Outputs {
	float pitch = 0.f;  // 1V/oct, C4 = 0V
	float gate = 0.f;   // 0 to 10V, shaped by the envelope style
	float auxA = 0.f;   // 0 or 10V
	float auxB = 0.f;   // 0 or 10V
};

class Core {
public:
	Core();

	void init();
	void seed(uint32_t s) { play.rng = s ? s : 1; }

	// Called once per sample.
	Outputs process(double dt, const Inputs& in);

	// Encoder events. Encoder 0 = mode/stage, 1 = alt, 2 = value.
	void turn(int encoder, int delta);
	void push(int encoder);

	// Renders the 8x8 display. Index = row + column * 8, row 0 at the top.
	void render(CRGB out[NUM_LEDS]);
	// Advances the 25 fps animation clock.
	void animate(double dt);

	// State, public so the module can save and load it.
	Stage stage[NUM_STAGES];

	struct Settings {
		int start = 0;
		int length = 7;           // last stage played, 0 to 7
		int realbpm = 120;
		int npb = 4;              // steps per beat
		int scale = 0;
		int key = 0;
		int masterPlayMode = 0;   // 0 fwd, 1 back, 2 pingpong, 3 random, 4 brownian fwd, 5 brownian back
		bool play = true;
	} set;

	struct Edit {
		int stage = 0;
		int mode = 0;
		bool view = false;        // false = menu, true = editor
	} edit;

	static const bool scales[30][12];
	static const char* scalesName[30];
	static const int NUM_SCALES = 30;

	float stagePitchVoltage(int s) const;
	int quantisedPitch(int s) const;
	void setPlayMode();
	// Stage that will play after the current one, without changing anything.
	int predictNext() const;
	int currentStage() const { return play.stage; }
	bool gateIsOpen() const { return gateOnOff; }

private:
	// play state (from the firmware's `set` struct)
	int pingpong = 0;
	int stageDir = 0;
	int loop = 1;
	int rand = 0;
	int stepDir = 0;
	int stepFollowDir = 0;
	int single = 0;

	// Where the sequence is. Grouped so the next stage can be predicted on a copy.
	struct Play {
		int stage = 0;
		int dir = 0;               // 0 forwards, 1 backwards
		int jumpback = 0;          // in jump-back mode
		int loopbackcount = 0;
		int jumpbackstage = -1;
		uint32_t rng = 0x12345678;
	} play;

	int step = 0;
	bool gateOnOff = false;
	bool gateFired = false;     // this stage has opened a gate
	bool armed = true;          // next clock plays the first step without advancing

	double now = 0.0;
	double stepDur = 0.125;     // seconds per step
	double lastClock = -1.0;
	bool havePeriod = false;    // an external clock period has been measured
	double lastStepTime = -1.0;
	double clockPhase = 1.0;
	double gateStart = -1, gateEnd = -1, gateDur = 0, gateHead = 0, gateTail = 0;
	double stageStart = 0, stageEnd = 0;
	double auxAStart = -1, auxAEnd = -1, auxBStart = -1, auxBEnd = -1;
	int ratchetsLeft = 0;

	// The first gate after a clock is patched has no known period, so it stays
	// open until the second clock gives the period.
	bool openEnded = false;
	int openDur = 1;
	int openLen = 8;

	Inputs in;
	Outputs out;

	// display
	CRGB leds[NUM_LEDS];
	double animTime = 0.0;
	unsigned long animFrame = 0;

	static int random(uint32_t& state, int lo, int hi);  // [lo, hi)

	// sequencing (seq.cpp)
	void stepStep();
	void stepStage();
	bool advance(Play& p) const;  // returns true when the sequence wrapped
	void closeOpenGate(double period);
	void onSeqChange();
	void onStageChange();
	void playStep();
	void doReset();

	// output (io.cpp)
	void playGate(int dur);
	void pitchUpdate();
	void gateUpdate();

	// editing
	void incValue();
	void decValue();
	void altValue(int dir);
	void changeMode(int dir);

	void incPitch();
	void decPitch();
	void incBPM(int amount);
	void shift(int dir);
	int quantise(int note, int scale, int root) const;

	// display (display.cpp)
	void setLed(int index, CRGB c);
	void addLed(int index, CRGB c);
	void fadeLed(int index, uint8_t amount);
	void cell(int col, int row, CRGB c);
	void clearDisplay();
	void drawBitmap(const uint8_t icon[8], int xPos, int yPos, CRGB colour);
	void drawChar(const uint8_t character[6], int xPos, int yPos, CRGB colour);
	void drawChars(char c, int xPos, int yPos, CRGB colour);
	void drawMenu();
	void drawEditor();
	void drawPitch();
	void drawPulsesMode();
	void drawGateLen();
	void drawSlide();
	void drawRatchet();
	void drawRatchetMode();
	void drawuPitch();
	void drawJumpBack();
	void drawLoopBack();
	void drawEnvelope();
	void drawAuxOut();
	void drawKey();
	void drawBPM();
	void drawScale();
	void drawPlayStop();
	void drawPlayLen();
	void drawEditCursor();
	void drawPlayMode();
	void drawBar(int col, int count, CRGB c);
};

} // namespace spectrum
