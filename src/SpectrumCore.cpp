#include "SpectrumCore.hpp"
#include "Glyphs.hpp"

#include <cmath>
#include <cstring>
#include <algorithm>

namespace spectrum {

// ---------------------------------------------------------------------------
// CRGB helpers (FastLED equivalents)
// ---------------------------------------------------------------------------

static inline uint8_t scale8(uint8_t v, uint8_t scale) {
	return (uint8_t)(((uint16_t)v * (1 + (uint16_t)scale)) >> 8);
}

static inline uint8_t qadd8(uint8_t a, uint8_t b) {
	int s = a + b;
	return (uint8_t)(s > 255 ? 255 : s);
}

CRGB& CRGB::fadeLightBy(uint8_t amount) {
	uint8_t s = 255 - amount;
	r = scale8(r, s);
	g = scale8(g, s);
	b = scale8(b, s);
	return *this;
}

CRGB& CRGB::maximizeBrightness() {
	uint8_t m = std::max(r, std::max(g, b));
	if (m == 0)
		return *this;
	uint16_t factor = (uint16_t)((255u * 256u) / m);
	r = (uint8_t)std::min(255u, ((unsigned)r * factor) / 256u);
	g = (uint8_t)std::min(255u, ((unsigned)g * factor) / 256u);
	b = (uint8_t)std::min(255u, ((unsigned)b * factor) / 256u);
	return *this;
}

CRGB& CRGB::operator+=(const CRGB& o) {
	r = qadd8(r, o.r);
	g = qadd8(g, o.g);
	b = qadd8(b, o.b);
	return *this;
}

CRGB CRGB::hsv(uint8_t h, uint8_t s, uint8_t v) {
	if (s == 0)
		return CRGB(v, v, v);
	float hf = h / 256.f * 6.f;
	int i = (int)hf;
	float f = hf - i;
	float vf = v / 255.f, sf = s / 255.f;
	float p = vf * (1 - sf), q = vf * (1 - sf * f), t = vf * (1 - sf * (1 - f));
	float rr, gg, bb;
	switch (i % 6) {
		case 0: rr = vf; gg = t; bb = p; break;
		case 1: rr = q; gg = vf; bb = p; break;
		case 2: rr = p; gg = vf; bb = t; break;
		case 3: rr = p; gg = q; bb = vf; break;
		case 4: rr = t; gg = p; bb = vf; break;
		default: rr = vf; gg = p; bb = q; break;
	}
	return CRGB((uint8_t)(rr * 255), (uint8_t)(gg * 255), (uint8_t)(bb * 255));
}

static uint8_t cubicwave8(uint8_t in) {
	// triwave8
	if (in & 0x80)
		in = 255 - in;
	uint8_t i = in << 1;
	// ease8InOutCubic
	uint8_t ii = scale8(i, i);
	uint8_t iii = scale8(ii, i);
	uint16_t r1 = (3 * (uint16_t)ii) - (2 * (uint16_t)iii);
	if (r1 & 0x100)
		return 255;
	return (uint8_t)r1;
}

static inline int wrap(int v, int n) {
	return ((v % n) + n) % n;
}

static inline int clampi(int v, int lo, int hi) {
	return v < lo ? lo : (v > hi ? hi : v);
}

// ---------------------------------------------------------------------------
// Scales (seq.h)
// ---------------------------------------------------------------------------

const bool Core::scales[30][12] = {
	{1,1,1,1,1,1,1,1,1,1,1,1},
	{1,0,1,0,1,1,0,1,0,1,0,1},
	{1,0,1,1,0,1,0,1,1,0,1,0},
	{1,0,1,1,0,1,0,1,0,1,1,0},
	{1,0,1,0,1,1,0,1,0,1,1,0},
	{1,0,1,0,1,0,1,1,0,1,0,1},
	{1,1,0,1,0,1,0,1,1,0,1,0},
	{1,1,0,1,1,0,0,1,1,0,1,0},
	{1,1,0,1,1,0,1,1,0,1,1,0},
	{1,0,1,1,0,1,1,0,1,1,0,1},
	{1,0,1,0,1,0,1,0,1,0,1,0},
	{1,0,0,1,0,1,1,1,0,0,1,0},
	{1,0,0,1,0,1,0,1,0,0,1,0},
	{1,0,1,0,1,0,0,1,0,1,0,0},
	{1,0,1,1,0,1,0,1,1,0,0,1},
	{1,0,1,1,0,1,0,1,0,1,0,1},
	{1,1,0,1,1,0,1,0,1,0,1,0},
	{1,1,0,0,1,1,0,1,1,0,0,1},
	{1,0,1,1,0,0,1,1,1,0,0,1},
	{1,1,0,0,1,1,0,1,1,0,1,0},
	{1,0,1,1,0,0,0,1,1,0,0,0},
	{1,1,0,0,0,1,0,1,0,0,1,0},
	{1,1,0,0,0,1,1,0,0,0,1,0},
	{1,0,1,1,0,0,0,1,0,1,0,0},
	{1,1,0,1,1,0,0,1,1,0,0,0},
	{1,1,0,1,1,1,1,0,1,0,1,0},
	{1,1,0,0,1,0,1,1,0,0,1,0},
	{1,0,1,0,1,0,1,0,0,1,1,0},
	{1,0,0,1,1,0,0,1,1,0,0,1},
	{1,1,0,0,1,0,1,0,1,0,1,1},
};

const char* Core::scalesName[30] = {
	"Chromatic ", "Major ", "Minor ", "Dorian ", "Mixolydian ", "Lydian ",
	"Phrygian ", "Locrian ", "Diminished ", "WholeHalf ", "WholeTone ",
	"BluesMinor ", "PentaMinor ", "PentaMajor ", "HarmMinor ", "MelodicMinor ",
	"SuperLocrian ", "ArabicBhairav ", "HungarianMinor ", "GypsyMinor ",
	"Hirojoshi ", "InSen ", "JapaneseIwato ", "Kumoi ", "Pelog ", "Spanish ",
	"Tritone ", "Prometheus ", "Augmented ", "Enigmatic ",
};

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------

Core::Core() {
	setPlayMode();
}

void Core::init() {
	uint32_t s = play.rng;
	*this = Core();
	play.rng = s;
}

int Core::random(uint32_t& state, int lo, int hi) {
	// xorshift32
	uint32_t x = state;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	state = x;
	if (hi <= lo)
		return lo;
	return lo + (int)(x % (uint32_t)(hi - lo));
}

// ---------------------------------------------------------------------------
// Per-sample processing (io.cpp IOprocess + main loop)
// ---------------------------------------------------------------------------

// Gap forced before a gate that starts while the previous one is still high,
// so every step retriggers.
static const double RETRIGGER = 0.001;
// A reset this soon after a clock counts as arriving with that clock.
static const double RESET_WINDOW = 0.002;
static const double FOREVER = 1e300;

Outputs Core::process(double dt, const Inputs& inputs) {
	in = inputs;
	now += dt;

	// reset has priority over clocking
	if (in.reset)
		doReset();

	if (in.clockConnected) {
		if (in.clock) {
			havePeriod = lastClock >= 0.0;
			if (havePeriod) {
				stepDur = std::min(std::max(now - lastClock, 0.001), 10.0);
				if (openEnded)
					closeOpenGate(stepDur);
			}
			lastClock = now;
			stepStep();
		}
	}
	else {
		if (openEnded)
			closeOpenGate(stepDur);
		lastClock = -1.0;
		havePeriod = false;
		double internal = 60.0 / (set.realbpm * set.npb);
		clockPhase += dt / internal;
		if (clockPhase >= 1.0) {
			clockPhase -= 1.0;
			if (clockPhase >= 1.0)
				clockPhase = 0.0;
			stepDur = internal;
			stepStep();
		}
	}

	if (set.play)
		pitchUpdate();
	else
		// stopped: follow the stage being edited, so it can be tuned by ear
		out.pitch = stagePitchVoltage(edit.view ? edit.stage : play.stage);
	gateUpdate();

	return out;
}

void Core::doReset() {
	armed = true;
	play.jumpback = 0;
	play.jumpbackstage = -1;
	setPlayMode();
	// with the internal clock, play the first step straight away
	clockPhase = 1.0;
	// a clock that arrived just before the reset belongs to it: replay that
	// step from the first stage
	if (in.clockConnected && lastStepTime >= 0.0 && now - lastStepTime < RESET_WINDOW)
		stepStep();
}

// The open gate from the first clock now gets its real length.
void Core::closeOpenGate(double period) {
	openEnded = false;
	double end = gateStart + period * openDur * (openLen / 8.0);
	if (auxAEnd == FOREVER)
		auxAEnd = end;
	if (auxBEnd == FOREVER)
		auxBEnd = end;
	gateEnd = std::max(end, gateStart);
}

// ---------------------------------------------------------------------------
// Sequencing (seq.cpp)
// ---------------------------------------------------------------------------

void Core::stepStep() {
	if (!set.play)
		return;
	lastStepTime = now;

	if (armed) {
		armed = false;
		if (in.cvAConnected || rand == 1) {
			stepStage();
		}
		else {
			play.stage = (play.dir == 0) ? set.start : set.start + set.length;
			onStageChange();
		}
	}
	else if (stepDir == 0) {
		if (step + 1 > stage[play.stage].steps)
			stepStage();
		else
			step++;
	}
	else {
		if (step - 1 < 0)
			stepStage();
		else
			step--;
	}

	playStep();
}

void Core::stepStage() {
	if (advance(play))
		onSeqChange();
	onStageChange();
}

int Core::predictNext() const {
	Play p = play;
	advance(p);
	return p.stage;
}

// Moves p to the next stage. Reads the settings, stages and inputs but changes
// nothing else, so it can run on a copy to look ahead.
bool Core::advance(Play& p) const {
	const int first = set.start;
	const int last = set.start + set.length;
	bool wrapped = false;

	// CV A addresses the stage directly (the firmware's "auxa" mode)
	if (in.cvAConnected) {
		int n = set.length + 1;
		float v = std::min(std::max(in.cvA, 0.f), 10.f);
		int s = std::min((int)(v / 10.f * n), n - 1);
		p.stage = first + s;
		return false;
	}

	if (rand == 1) {
		p.stage = random(p.rng, first, last + 1);
		return false;
	}

	if (p.stage < first)
		p.stage = first - 1;
	if (p.stage > last)
		p.stage = last + 1;

	// a jump back to a stage that no longer plays can never finish
	if (p.jumpback && (p.jumpbackstage < first || p.jumpbackstage > last)) {
		p.jumpback = 0;
		p.jumpbackstage = -1;
	}

	// brownian: two-thirds forward, one third backward (or the reverse)
	if (rand == 2 || rand == 3) {
		int r = random(p.rng, 0, 3);
		p.dir = (r == 2) ? 1 : 0;
		if (rand == 3)
			p.dir = !p.dir;
	}

	if (p.dir == 0) {
		if (p.stage + 1 > last) {
			if (pingpong && set.length > 0) {
				p.dir = 1;
				p.stage = last - 1;
			}
			else {
				p.stage = first;
			}
			wrapped = true;
		}
		else {
			const int length = set.length + 1;
			const int jump = stage[p.stage].jumpback;
			if (!p.jumpback) {
				if (jump) {
					// enter jump-back mode
					p.jumpback = 1;
					p.loopbackcount = stage[p.stage].loopback;
					p.jumpbackstage = p.stage;
					p.stage = wrap(p.stage - jump, length);
				}
				else {
					p.stage++;
				}
			}
			else if (p.stage == p.jumpbackstage) {
				p.loopbackcount--;
				if (p.loopbackcount <= 0 || jump == 0) {
					p.jumpback = 0;
					p.jumpbackstage = -1;
					p.stage++;
				}
				else {
					p.stage = wrap(p.stage - jump, length);
				}
			}
			else {
				p.stage++;
			}
		}
	}
	else {
		if (p.stage - 1 < first) {
			if (pingpong && set.length > 0) {
				p.dir = 0;
				p.stage = first + 1;
			}
			else {
				p.stage = last;
			}
			wrapped = true;
		}
		else {
			p.stage--;
		}
	}

	p.stage = clampi(p.stage, 0, NUM_STAGES - 1);
	return wrapped;
}

void Core::onSeqChange() {
	if (!loop)
		set.play = false;
}

void Core::onStageChange() {
	if (single)
		set.play = false;
	if (stepFollowDir)
		stepDir = play.dir;

	step = (stepDir == 0) ? 0 : stage[play.stage].steps;
	gateFired = false;

	stageStart = now;
	stageEnd = stageStart + (stage[play.stage].steps + 1) * stepDur;
}

void Core::playStep() {
	const Stage& s = stage[play.stage];

	switch (s.stepdiv) {
		case 0:  // single first
			if (step == 0)
				playGate(1);
			return;
		case -1:  // single last
			if (step == s.steps)
				playGate(1);
			return;
		case -2:  // hold
			if (step == (stepDir ? s.steps : 0))
				playGate(s.steps + 1);
			return;
		case -3:  // rest
			return;
		case 1:  // repeat
			playGate(1);
			return;
		default:
			break;
	}

	if (s.stepdiv > 1) {
		int priPulse = (s.steps + 1) / s.stepdiv;
		int secPulse = (s.steps + 1) - (priPulse * s.stepdiv);
		int secPulsePos = (s.steps + 1) - secPulse;

		if (!stepDir) {
			if (step < secPulsePos && step % s.stepdiv == 0)
				playGate(s.stepdiv);
			if (step >= secPulsePos)
				playGate(1);
		}
		else {
			if (step < priPulse * s.stepdiv && wrap(step - (s.stepdiv - 1), s.stepdiv) == 0)
				playGate(s.stepdiv);
			if (step >= priPulse * s.stepdiv)
				playGate(1);
		}
	}
}

// ---------------------------------------------------------------------------
// Outputs (io.cpp)
// ---------------------------------------------------------------------------

static bool ratchetOnStep(const Stage& s, int step) {
	if (!s.ratchet)
		return false;
	switch (s.ratchetMode) {
		case 0: return true;               // all
		case 1: return step % 2;           // even (counting from 1)
		case 2: return !(step % 2);        // odd (counting from 1)
		case 3: return step == 0;          // first
		case 4: return step == s.steps;    // last
	}
	return false;
}

void Core::playGate(int dur) {
	Stage& s = stage[play.stage];

	int gateLen = s.gateLen;
	if (in.cvBConnected)
		gateLen = clampi(gateLen + (int)std::lround(in.cvB * 8.f / 5.f), 0, 8);
	s.gateLenLast = gateLen;

	const double span = stepDur * dur;
	// with an external clock, the first gate's period is not known yet
	const bool unknownPeriod = in.clockConnected && !havePeriod;

	if (!ratchetOnStep(s, step) || unknownPeriod) {
		gateDur = span * (gateLen / 8.0);
		gateStart = now + span * (s.gatePos / 8.0);
		gateEnd = gateStart + gateDur;
		ratchetsLeft = 0;
	}
	else {
		double sub = span / s.ratchet;
		gateDur = sub * (gateLen / 8.0);
		// keep a short gap so each ratchet retriggers
		if (s.ratchet > 1)
			gateDur = std::min(gateDur, sub - std::min(0.002, sub * 0.25));
		gateHead = sub * (s.gatePos / 8.0);
		gateTail = std::max(0.0, sub - gateDur - gateHead);
		gateStart = now + gateHead;
		gateEnd = gateStart + gateDur;
		ratchetsLeft = s.ratchet - 1;
	}

	// a gate starting while the last one is still high gets a short gap first
	if (gateOnOff && gateStart < now + RETRIGGER)
		gateStart = now + RETRIGGER;

	openEnded = unknownPeriod && gateLen > 0;
	if (openEnded) {
		openDur = dur;
		openLen = gateLen;
		gateEnd = FOREVER;
	}
	gateEnd = std::max(gateEnd, gateStart);
	gateFired = true;

	switch (s.aux) {
		case 1:
			auxAStart = now + (out.auxA > 0.f ? RETRIGGER : 0.0);
			auxAEnd = gateEnd;
			break;
		case 2:
			auxBStart = now + (out.auxB > 0.f ? RETRIGGER : 0.0);
			auxBEnd = gateEnd;
			break;
		case 3:
			auxAStart = now + (out.auxA > 0.f ? RETRIGGER : 0.0);
			auxBStart = now + (out.auxB > 0.f ? RETRIGGER : 0.0);
			auxAEnd = auxBEnd = gateEnd;
			break;
	}

	if (set.play)
		pitchUpdate();
	gateUpdate();
}

void Core::pitchUpdate() {
	const Stage& s = stage[play.stage];
	float base = stagePitchVoltage(play.stage);

	if (s.slide == 0) {
		out.pitch = base;
		return;
	}

	// glide towards the stage that will actually play next
	float target = stagePitchVoltage(predictNext());
	double f;
	if (s.slideMode == 0) {
		// over the gate; hold the stage's own pitch until its gate opens
		if (!gateFired || openEnded)
			f = 0.0;
		else
			f = (gateEnd > gateStart) ? (now - gateStart) / (gateEnd - gateStart) : 1.0;
	}
	else {
		f = (stageEnd > stageStart) ? (now - stageStart) / (stageEnd - stageStart) : 1.0;
	}
	f = std::min(std::max(f, 0.0), 1.0);
	out.pitch = base + (target - base) * (s.slide / 8.f) * (float)f;
}

void Core::gateUpdate() {
	if (now >= gateStart && now <= gateEnd && gateEnd > gateStart) {
		gateOnOff = true;
		if (set.play) {
			// an open-ended gate shapes its envelope over the estimated length
			double len = openEnded ? gateDur : (gateEnd - gateStart);
			float frac = (len > 0.0) ? (float)std::min((now - gateStart) / len, 1.0) : 1.f;
			float v = 1.f;
			switch (stage[play.stage].gateStyle) {
				case 0: v = 1.f; break;                                          // square
				case 1: v = 1.f - frac; break;                                   // saw
				case 2: v = frac; break;                                         // inverted saw
				case 3: v = std::sin((float)M_PI * frac); break;                 // sine
				case 4: v = 1.f - std::sin((float)M_PI * frac); break;           // inverted sine
				case 5: v = 1.f - std::sin((float)M_PI_2 * frac); break;         // theakwap
				case 6: v = 1.f - std::cos((float)M_PI_2 * frac); break;         // inverted theakwap
			}
			out.gate = 10.f * v;
		}
		else {
			out.gate = 0.f;
		}
	}
	else {
		gateOnOff = false;
		out.gate = 0.f;
		if (now > gateEnd && ratchetsLeft > 0) {
			ratchetsLeft--;
			gateStart = gateEnd + gateTail + gateHead;
			gateEnd = gateStart + gateDur;
		}
	}

	out.auxA = (set.play && now > auxAStart && now < auxAEnd) ? 10.f : 0.f;
	out.auxB = (set.play && now > auxBStart && now < auxBEnd) ? 10.f : 0.f;
}

int Core::quantise(int note, int scale, int root) const {
	if (scales[scale][wrap(note - root, 12)])
		return note;
	int diffDown = 0, diffUp = 0;
	for (int i = 1; i < 12; i++) {
		if (scales[scale][wrap(note - i - root, 12)]) {
			diffDown = i;
			break;
		}
	}
	for (int i = 1; i < 12; i++) {
		if (scales[scale][wrap(note + i - root, 12)]) {
			diffUp = i;
			break;
		}
	}
	return (diffDown <= diffUp) ? note - diffDown : note + diffUp;
}

int Core::quantisedPitch(int s) const {
	return clampi(quantise(stage[s].pitch, set.scale, set.key), 0, 119);
}

float Core::stagePitchVoltage(int s) const {
	float val = quantisedPitch(s);
	val += stage[s].uPitch / 4.f;
	// pitch is a MIDI note number: 60 (C4) = 0V
	return (val - 60.f) / 12.f;
}

// ---------------------------------------------------------------------------
// Controls (io.cpp)
// ---------------------------------------------------------------------------

void Core::turn(int encoder, int delta) {
	int dir = delta > 0 ? 1 : -1;
	for (int n = 0; n < std::abs(delta); n++) {
		switch (encoder) {
			case 0:
				if (!edit.view)
					changeMode(dir);
				else
					edit.stage = wrap(edit.stage + dir, NUM_STAGES);
				break;
			case 1:
				if (edit.view)
					altValue(dir);
				break;
			case 2:
				if (edit.view) {
					if (dir > 0)
						incValue();
					else
						decValue();
				}
				break;
		}
	}
}

void Core::push(int encoder) {
	switch (encoder) {
		case 0:
			if (edit.mode != MODE_PLAY)
				edit.view = !edit.view;
			else
				set.play = !set.play;
			animFrame = 0;
			break;
		case 1:
			set.play = !set.play;
			break;
		case 2:
			doReset();
			break;
	}
}

void Core::changeMode(int dir) {
	edit.mode = wrap(edit.mode + dir, NUM_MODES);
	// mode 12 has no function in the firmware, so skip over it
	if (edit.mode == MODE_UNUSED)
		edit.mode = wrap(edit.mode + dir, NUM_MODES);
}

void Core::incValue() {
	Stage& s = stage[edit.stage];
	switch (edit.mode) {
		case MODE_PITCH: incPitch(); break;
		case MODE_PULSES: s.steps = std::min(s.steps + 1, 15); break;
		case MODE_PULSE_MODE: s.stepdiv = std::min(s.stepdiv + 1, s.steps + 1); break;
		case MODE_GATE_LEN:
			s.gateLen = std::min(s.gateLen + 1, 8);
			s.gateLenLast = s.gateLen;
			if (s.gatePos + s.gateLen > 8)
				s.gatePos = std::max(s.gatePos - 1, 0);
			break;
		case MODE_SLIDE: s.slide = std::min(s.slide + 1, 8); break;
		case MODE_RATCHET: s.ratchet = std::min(s.ratchet + 1, 8); break;
		case MODE_RATCHET_MODE: s.ratchetMode = std::min(s.ratchetMode + 1, 4); break;
		case MODE_MICRO_PITCH: s.uPitch = std::min(s.uPitch + 1, 4); break;
		case MODE_JUMP_BACK: s.jumpback = std::min(s.jumpback + 1, 8); break;
		case MODE_LOOP_BACK: s.loopback = std::min(s.loopback + 1, 8); break;
		case MODE_ENVELOPE: s.gateStyle = std::min(s.gateStyle + 1, 6); break;
		case MODE_AUX_OUT: s.aux = std::min(s.aux + 1, 3); break;
		case MODE_SCALE:
			set.scale = std::min(set.scale + 1, NUM_SCALES - 1);
			animFrame = 0;
			break;
		case MODE_KEY: set.key = wrap(set.key + 1, 12); break;
		case MODE_BPM: incBPM(1); break;
		case MODE_SHIFT: shift(1); break;
		case MODE_PLAY_LEN: set.length = std::min(set.length + 1, 7); break;
		case MODE_PLAY_MODE:
			set.masterPlayMode = std::min(set.masterPlayMode + 1, 5);
			setPlayMode();
			break;
	}
}

void Core::decValue() {
	Stage& s = stage[edit.stage];
	switch (edit.mode) {
		case MODE_PITCH: decPitch(); break;
		case MODE_PULSES:
			s.steps = std::max(s.steps - 1, 0);
			s.stepdiv = std::min(s.stepdiv, s.steps + 1);
			break;
		case MODE_PULSE_MODE: s.stepdiv = std::max(s.stepdiv - 1, -3); break;
		case MODE_GATE_LEN:
			s.gateLen = std::max(s.gateLen - 1, 1);
			s.gateLenLast = s.gateLen;
			break;
		case MODE_SLIDE: s.slide = std::max(s.slide - 1, 0); break;
		case MODE_RATCHET: s.ratchet = std::max(s.ratchet - 1, 0); break;
		case MODE_RATCHET_MODE: s.ratchetMode = std::max(s.ratchetMode - 1, 0); break;
		case MODE_MICRO_PITCH: s.uPitch = std::max(s.uPitch - 1, -4); break;
		case MODE_JUMP_BACK: s.jumpback = std::max(s.jumpback - 1, 0); break;
		case MODE_LOOP_BACK: s.loopback = std::max(s.loopback - 1, 1); break;
		case MODE_ENVELOPE: s.gateStyle = std::max(s.gateStyle - 1, 0); break;
		case MODE_AUX_OUT: s.aux = std::max(s.aux - 1, 0); break;
		case MODE_SCALE:
			set.scale = std::max(set.scale - 1, 0);
			animFrame = 0;
			break;
		case MODE_KEY: set.key = wrap(set.key - 1, 12); break;
		case MODE_BPM: incBPM(-1); break;
		case MODE_SHIFT: shift(-1); break;
		case MODE_PLAY_LEN: set.length = std::max(set.length - 1, 0); break;
		case MODE_PLAY_MODE:
			set.masterPlayMode = std::max(set.masterPlayMode - 1, 0);
			setPlayMode();
			break;
	}
}

// The second encoder is not used by the firmware. Here it edits the setting
// that sits beside the main value of the current mode.
void Core::altValue(int dir) {
	Stage& s = stage[edit.stage];
	switch (edit.mode) {
		case MODE_PITCH: {
			int p = s.pitch + 12 * dir;
			if (p >= 0 && p < 120)
				s.pitch = p;
		} break;
		case MODE_GATE_LEN:
			if (dir > 0) {
				if (s.gatePos + s.gateLen < 8)
					s.gatePos = std::min(s.gatePos + 1, 7);
			}
			else {
				s.gatePos = std::max(s.gatePos - 1, 0);
			}
			break;
		case MODE_SLIDE: s.slideMode = dir > 0 ? 1 : 0; break;
		case MODE_BPM: incBPM(10 * dir); break;
	}
}

void Core::incPitch() {
	Stage& s = stage[edit.stage];
	int p = quantisedPitch(edit.stage);
	for (int i = 1; i < 12 && p + i < 120; i++) {
		if (scales[set.scale][wrap(p + i - set.key, 12)]) {
			s.pitch = p + i;
			return;
		}
	}
	s.pitch = p;
}

void Core::decPitch() {
	Stage& s = stage[edit.stage];
	int p = quantisedPitch(edit.stage);
	for (int i = 1; i < 12 && p - i >= 0; i++) {
		if (scales[set.scale][wrap(p - i - set.key, 12)]) {
			s.pitch = p - i;
			return;
		}
	}
	s.pitch = p;
}

void Core::incBPM(int amount) {
	set.realbpm = clampi(set.realbpm + amount, 1, 799);
}

void Core::shift(int dir) {
	play.jumpback = 0;
	play.jumpbackstage = -1;
	Stage temp[NUM_STAGES];
	std::copy(stage, stage + NUM_STAGES, temp);
	for (int i = 0; i < NUM_STAGES; i++)
		stage[i] = temp[wrap(i - dir, NUM_STAGES)];
}

void Core::setPlayMode() {
	pingpong = 0;
	play.dir = 0;
	loop = 1;
	rand = 0;
	stepDir = 0;
	stepFollowDir = 0;
	single = 0;
	switch (set.masterPlayMode) {
		case 1: play.dir = 1; break;   // backwards
		case 2: pingpong = 1; break;   // pingpong
		case 3: rand = 1; break;       // random
		case 4: rand = 2; break;       // brownian forwards
		case 5: rand = 3; break;       // brownian backwards
	}
}

// ---------------------------------------------------------------------------
// Display (display.cpp)
// ---------------------------------------------------------------------------

void Core::animate(double dt) {
	animTime += dt;
	while (animTime >= 0.04) {  // 25 fps
		animTime -= 0.04;
		animFrame++;
	}
}

void Core::render(CRGB dst[NUM_LEDS]) {
	if (!edit.view)
		drawMenu();
	else
		drawEditor();
	std::copy(leds, leds + NUM_LEDS, dst);
}

void Core::setLed(int index, CRGB c) {
	if (index >= 0 && index < NUM_LEDS)
		leds[index] = c;
}

void Core::addLed(int index, CRGB c) {
	if (index >= 0 && index < NUM_LEDS)
		leds[index] += c;
}

void Core::fadeLed(int index, uint8_t amount) {
	if (index >= 0 && index < NUM_LEDS)
		leds[index].fadeLightBy(amount);
}

void Core::cell(int col, int row, CRGB c) {
	if (col >= 0 && col < 8 && row >= 0 && row < 8)
		leds[row + col * 8] = c;
}

void Core::clearDisplay() {
	for (int i = 0; i < NUM_LEDS; i++)
		leds[i] = CRGB();
}

void Core::drawBitmap(const uint8_t icon[8], int xPos, int yPos, CRGB colour) {
	for (int x = 7; x >= 0; x--)
		for (int y = 7; y >= 0; y--)
			if ((icon[x] >> (7 - y)) & 1)
				setLed((x + yPos) + (y + xPos) * 8, colour);
}

void Core::drawChar(const uint8_t character[6], int xPos, int yPos, CRGB colour) {
	for (int x = 0; x < 6; x++)
		for (int y = 0; y < 8; y++)
			if ((character[x] >> (7 - y)) & 1)
				setLed((x + xPos) + (y + yPos) * 8, colour);
}

void Core::drawChars(char c, int xPos, int yPos, CRGB colour) {
	int idx = (int)(unsigned char)c - 32;
	if (idx < 0 || idx >= 96)
		return;
	drawBitmap(zxChars[idx], xPos, yPos, colour);
}

void Core::drawBar(int col, int count, CRGB c) {
	for (int i = 0; i < count; i++)
		cell(col, 7 - i, c);
}

void Core::drawMenu() {
	clearDisplay();

	int fader = cubicwave8((uint8_t)(animFrame * 20)) + 100;
	if (fader > 255)
		fader = 255;
	CRGB mode = CRGB::hsv(0, 0, (uint8_t)fader);

	if (gateOnOff)
		setLed(play.stage * 8, CRGB(CRGB::Grey));

	switch (edit.mode) {
		case MODE_PITCH:
			drawBitmap(iconPitch, 0, 0, CRGB(CRGB::Purple));
			leds[1] = mode;
			break;
		case MODE_PULSES:
			drawBitmap(iconPulses, 0, 0, CRGB(CRGB::Red));
			leds[2] = mode;
			break;
		case MODE_PULSE_MODE:
			drawBitmap(iconPulses, 0, 0, CRGB(CRGB::Red));
			drawBitmap(iconPulsesMode, 0, 0, CRGB(CRGB::DarkRed));
			leds[3] = mode;
			break;
		case MODE_GATE_LEN:
			drawBitmap(iconGateLen, 0, 0, CRGB(CRGB::Green));
			leds[4] = mode;
			break;
		case MODE_SLIDE:
			drawBitmap(iconSlide, 0, 0, CRGB(CRGB::Yellow));
			leds[5] = mode;
			break;
		case MODE_RATCHET:
			drawBitmap(iconRatchet, 0, 0, CRGB(CRGB::Red));
			leds[6] = mode;
			break;
		case MODE_RATCHET_MODE:
			drawBitmap(iconPulsesMode, 0, 0, CRGB(CRGB::DarkRed));
			drawBitmap(iconRatchet, 0, 0, CRGB(CRGB::Red));
			leds[7] = mode;
			break;
		case MODE_MICRO_PITCH:
			drawBitmap(iconuPitch, 0, 0, CRGB(CRGB::Purple));
			leds[15] = mode;
			break;
		case MODE_JUMP_BACK:
			drawBitmap(iconJumpBack, 0, 0, CRGB(CRGB::Red));
			leds[23] = mode;
			break;
		case MODE_LOOP_BACK:
			drawBitmap(iconJumpLoop, 0, 0, CRGB(CRGB::Red));
			leds[31] = mode;
			break;
		case MODE_ENVELOPE:
			drawBitmap(iconEnvelope, 0, 0, CRGB(CRGB::Green));
			leds[39] = mode;
			break;
		case MODE_AUX_OUT:
			drawBitmap(iconGate, 0, 0, CRGB(CRGB::DarkBlue));
			leds[47] = mode;
			break;
		case MODE_UNUSED:
			leds[55] = mode;
			break;
		case MODE_SCALE:
			drawBitmap(iconScale, 0, 0, CRGB(CRGB::White));
			leds[63] = mode;
			break;
		case MODE_KEY:
			drawBitmap(iconKey, 0, 0, CRGB(CRGB::White));
			leds[62] = mode;
			break;
		case MODE_BPM:
			drawBitmap(iconClock, 0, 0, CRGB(CRGB::White));
			leds[61] = mode;
			break;
		case MODE_SHIFT:
			drawBitmap(iconRotate, 0, 0, CRGB(CRGB::White));
			leds[60] = mode;
			break;
		case MODE_PLAY_LEN:
			drawBitmap(iconGateLen, 0, 0, CRGB(CRGB::White));
			leds[59] = mode;
			break;
		case MODE_PLAY_MODE:
			drawBitmap(iconPlayMode, 0, 0, CRGB(CRGB::White));
			leds[58] = mode;
			break;
		case MODE_PLAY:
			leds[57] = mode;
			drawPlayStop();
			break;
	}
}

void Core::drawEditor() {
	clearDisplay();

	switch (edit.mode) {
		case MODE_PITCH:
			drawPitch();
			drawPlayLen();
			drawEditCursor();
			break;
		case MODE_PULSES:
		case MODE_PULSE_MODE:
			drawPulsesMode();
			drawEditCursor();
			break;
		case MODE_GATE_LEN:
			drawGateLen();
			drawEditCursor();
			break;
		case MODE_SLIDE:
			drawSlide();
			drawEditCursor();
			break;
		case MODE_RATCHET:
			drawRatchet();
			drawEditCursor();
			break;
		case MODE_RATCHET_MODE:
			drawRatchetMode();
			drawEditCursor();
			break;
		case MODE_MICRO_PITCH:
			drawuPitch();
			drawEditCursor();
			break;
		case MODE_JUMP_BACK:
			drawJumpBack();
			drawEditCursor();
			break;
		case MODE_LOOP_BACK:
			drawLoopBack();
			drawEditCursor();
			break;
		case MODE_ENVELOPE:
			drawEnvelope();
			drawEditCursor();
			break;
		case MODE_AUX_OUT:
			drawAuxOut();
			drawEditCursor();
			break;
		case MODE_SCALE:
			drawScale();
			break;
		case MODE_KEY:
			drawKey();
			break;
		case MODE_BPM:
			drawBPM();
			break;
		case MODE_SHIFT:
		case MODE_PLAY_LEN:
			drawPitch();
			drawPlayLen();
			break;
		case MODE_PLAY_MODE:
			drawPlayMode();
			break;
		default:
			break;
	}
}

void Core::drawPitch() {
	CRGB oct(CRGB::Purple);
	oct.fadeLightBy(220);

	for (int o = 0; o < 8; o++) {
		CRGB note(CRGB::Purple);
		if (o == play.stage && gateOnOff)
			note.maximizeBrightness();

		const int pitch = quantisedPitch(o);
		int octave = (pitch / 12) - 1;
		if (octave >= 0 && octave <= 7)
			cell(o, 7 - octave, oct);

		// one row per natural note, sharps light the two rows either side
		static const int rowsA[12] = {7, 7, 6, 6, 5, 4, 4, 3, 3, 2, 2, 1};
		static const int rowsB[12] = {-1, 6, -1, 5, -1, -1, 3, -1, 2, -1, 1, -1};
		int n = pitch % 12;
		cell(o, rowsA[n], note);
		if (rowsB[n] >= 0)
			cell(o, rowsB[n], note);
	}
}

void Core::drawPulsesMode() {
	for (int o = 0; o < 8; o++) {
		const Stage& s = stage[o];

		auto put = [&](int i, CRGB c) {
			if (i < 8)
				cell(o, 7 - i, c);
			else
				addLed((7 - (i - 8)) + o * 8, CRGB(60, 60, 60));  // second lap of 8
		};

		if (s.stepdiv > 0) {
			int groups = (s.steps + 1) / s.stepdiv;
			for (int i = 0; i < s.steps + 1; i++) {
				CRGB pri(CRGB::DarkRed), sec(CRGB::Teal);
				if (i < s.stepdiv * groups) {
					if (play.stage == o && i / s.stepdiv == step / s.stepdiv && gateOnOff) {
						pri.maximizeBrightness();
						sec.maximizeBrightness();
					}
					put(i, ((i / s.stepdiv) % 2) ? sec : pri);
				}
				else {
					if (play.stage == o && i == step && gateOnOff) {
						pri.maximizeBrightness();
						sec.maximizeBrightness();
					}
					if (groups % 2)
						put(i, ((s.stepdiv + i) % 2) ? pri : sec);
					else
						put(i, (i % 2) ? sec : pri);
				}
			}
		}
		else {
			CRGB pri(CRGB::DarkRed);
			switch (s.stepdiv) {
				case 0:  // single first
					put(0, pri);
					break;
				case -1:  // single last
					put(s.steps, pri);
					break;
				case -2:  // hold
					for (int i = 0; i < s.steps + 1; i++)
						put(i, pri);
					break;
				case -3:  // rest
					break;
			}
		}
	}
}

void Core::drawGateLen() {
	CRGB sec(CRGB::White);
	sec.fadeLightBy(230);

	for (int o = 0; o < 8; o++) {
		CRGB main(CRGB::DarkGreen);
		if (o == play.stage && gateOnOff)
			main.maximizeBrightness();

		int base = 7 - stage[o].gatePos;
		// gate length after CV modulation, then the set length on top
		for (int i = 0; i < stage[o].gateLenLast; i++)
			cell(o, base - i, sec);
		for (int i = 0; i < stage[o].gateLen; i++) {
			int row = base - i;
			if (row >= 0)
				leds[row + o * 8] += main;
		}
	}
}

void Core::drawSlide() {
	for (int o = 0; o < 8; o++) {
		CRGB main(stage[o].slideMode ? CRGB::Orange : CRGB::Gold);
		if (o == play.stage && gateOnOff)
			main = CRGB(CRGB::Yellow);
		drawBar(o, stage[o].slide, main);
	}
}

void Core::drawRatchet() {
	for (int o = 0; o < 8; o++) {
		CRGB main(CRGB::DarkRed);
		if (o == play.stage && gateOnOff)
			main.maximizeBrightness();
		drawBar(o, stage[o].ratchet, main);
	}
}

void Core::drawRatchetMode() {
	for (int o = 0; o < 8; o++) {
		CRGB main(CRGB::DarkRed);
		if (o == play.stage && gateOnOff)
			main.maximizeBrightness();

		// light the steps that will ratchet, top to bottom
		Stage s = stage[o];
		s.ratchet = 1;
		for (int i = 0; i < std::min(s.steps + 1, 8); i++)
			if (ratchetOnStep(s, i))
				cell(o, i, main);
	}
}

void Core::drawuPitch() {
	for (int o = 0; o < 8; o++) {
		CRGB main(CRGB::Purple);
		CRGB sec(CRGB::Purple);
		sec.fadeLightBy(220);
		if (o == play.stage && gateOnOff) {
			main.maximizeBrightness();
			sec = CRGB(CRGB::Purple);
			sec.fadeLightBy(100);
		}

		int u = stage[o].uPitch;
		if (u == 0) {
			cell(o, 3, sec);
			cell(o, 4, sec);
		}
		for (int i = 0; i < u; i++)
			cell(o, 3 - i, main);
		for (int i = 0; i < -u; i++)
			cell(o, 4 + i, main);
	}
}

void Core::drawJumpBack() {
	for (int o = 0; o < 8; o++) {
		CRGB main(CRGB::Red);
		if (o == play.stage && gateOnOff)
			main.maximizeBrightness();
		drawBar(o, stage[o].jumpback, main);
	}
}

void Core::drawLoopBack() {
	for (int o = 0; o < 8; o++) {
		CRGB main(CRGB::Red);
		if (o == play.stage && gateOnOff)
			main.maximizeBrightness();
		drawBar(o, stage[o].loopback, main);
	}
}

void Core::drawEnvelope() {
	for (int o = 0; o < 8; o++) {
		CRGB main(CRGB::Green);
		if (o == play.stage && gateOnOff)
			main.maximizeBrightness();

		CRGB temp = main;
		switch (stage[o].gateStyle) {
			case 0:
				for (int i = 0; i < 8; i++)
					cell(o, i, main);
				break;
			case 1:
				for (int i = 0; i < 8; i++) {
					cell(o, i, temp);
					temp.fadeLightBy(60);
				}
				break;
			case 2:
				for (int i = 7; i >= 0; i--) {
					cell(o, i, temp);
					temp.fadeLightBy(60);
				}
				break;
			case 3:
				for (int i = 3; i >= 0; i--) {
					cell(o, i, temp);
					temp.fadeLightBy(60);
				}
				temp = main;
				for (int i = 4; i < 8; i++) {
					cell(o, i, temp);
					temp.fadeLightBy(60);
				}
				break;
			case 4:
				for (int i = 0; i < 4; i++) {
					cell(o, i, temp);
					temp.fadeLightBy(60);
				}
				temp = main;
				for (int i = 7; i >= 4; i--) {
					cell(o, i, temp);
					temp.fadeLightBy(60);
				}
				break;
			case 5:
				for (int i = 1; i < 7; i++) {
					cell(o, i, temp);
					temp.fadeLightBy(80);
				}
				break;
			case 6:
				for (int i = 6; i >= 1; i--) {
					cell(o, i, temp);
					temp.fadeLightBy(80);
				}
				break;
		}
		addLed(o * 8 + stage[o].gateStyle, CRGB::hsv(0, 0, 100));
	}
}

void Core::drawAuxOut() {
	for (int o = 0; o < 8; o++) {
		CRGB main(CRGB::DarkBlue);
		if (o == play.stage && gateOnOff)
			main.maximizeBrightness();

		switch (stage[o].aux) {
			case 1:
				for (int i = 0; i < 4; i++)
					cell(o, i, main);
				break;
			case 2:
				for (int i = 4; i < 8; i++)
					cell(o, i, main);
				break;
			case 3:
				for (int i = 0; i < 8; i++)
					cell(o, i, main);
				break;
		}
	}
}

void Core::drawKey() {
	CRGB pri(CRGB::White);
	CRGB sec(CRGB::Grey);
	const int noteX = 1, noteY = 0, sharpX = 2, sharpY = 3;

	static const uint8_t* notes[12] = {
		charCnormal, charCnormal, charDnormal, charDnormal, charEnormal, charFnormal,
		charFnormal, charGnormal, charGnormal, charAnormal, charAnormal, charBnormal,
	};
	static const bool sharps[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};

	drawChar(notes[set.key], noteX, noteY, pri);
	if (sharps[set.key])
		drawChar(sharp, sharpX, sharpY, sec);
}

void Core::drawBPM() {
	if (gateOnOff)
		setLed(play.stage * 8, CRGB(CRGB::Grey));

	if (in.clockConnected) {
		drawBitmap(iconCLK, 0, 0, CRGB(CRGB::Grey));
		return;
	}

	int unit = set.realbpm % 10;
	int tens = (set.realbpm / 10) % 10;
	int huns = (set.realbpm / 100) % 100;

	drawBitmap(smNums[unit], 5, 3, CRGB(CRGB::Grey));
	drawBitmap(smNums[tens], 1, 3, CRGB(CRGB::Grey));

	// hundreds as a row of dots along the second row
	for (int h = 0; h < std::min(huns, 7); h++)
		leds[9 + h * 8] = CRGB(CRGB::Grey);
}

void Core::drawScale() {
	const char* name = scalesName[set.scale];
	char c = name[(animFrame / 6) % std::strlen(name)];
	drawChars(c, 0, 0, CRGB(CRGB::White));

	CRGB mark = CRGB::hsv((uint8_t)(30 * (set.scale / 8)), 255, 255);
	leds[set.scale % 8] = mark;
	leds[56 + (set.scale % 8)] = mark;
}

void Core::drawPlayStop() {
	drawBitmap(set.play ? iconPause : iconPlay, 0, 0, CRGB(CRGB::White));
}

void Core::drawPlayLen() {
	for (int i = (set.length + 1) * 8; i < 64; i++)
		fadeLed(i, 200);
}

void Core::drawEditCursor() {
	for (int i = edit.stage * 8; i < edit.stage * 8 + 8; i++)
		addLed(i, CRGB::hsv(0, 0, 100));
}

void Core::drawPlayMode() {
	if (gateOnOff)
		setLed(play.stage * 8, CRGB(CRGB::Grey));
	drawBitmap(playModes[set.masterPlayMode], 0, 0, CRGB(CRGB::White));
}

} // namespace spectrum
