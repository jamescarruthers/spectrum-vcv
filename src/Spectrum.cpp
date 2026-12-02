#include "plugin.hpp"
#include "SpectrumCore.hpp"

#include <atomic>

// Encoders are knobs with a large snapped range, so the knob can turn without
// end. The knob's value only sets its angle on screen: turns reach the module
// through `turns`, so typing a value, loading a patch or undo never act as turns.
static const float ENC_RANGE = 100000.f;
static const int ENC_DETENTS = 24;
static const float ENC_PIXELS_PER_DETENT = 8.f;

struct Spectrum : Module {
	enum ParamId {
		MODE_PARAM,
		ALT_PARAM,
		VALUE_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		CLOCK_INPUT,
		RESET_INPUT,
		CVA_INPUT,
		CVB_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		PITCH_OUTPUT,
		GATE_OUTPUT,
		AUXA_OUTPUT,
		AUXB_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		LIGHTS_LEN
	};

	struct EncoderQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			return "";
		}
		std::string getString() override {
			return getLabel();
		}
	};

	spectrum::Core core;
	dsp::SchmittTrigger clockTrigger;
	dsp::SchmittTrigger resetTrigger;

	// encoder events from the UI thread
	std::atomic<int> turns[3];
	std::atomic<int> pushes[3];

	// written by the audio thread, read by the display widget
	spectrum::CRGB display[spectrum::NUM_LEDS];
	float displayTimer = 0.f;

	Spectrum() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		const char* names[3] = {"Mode / stage", "Alt", "Value"};
		const char* descriptions[3] = {
			"Turn: choose mode (menu) or stage (editor)\nClick: open or close the editor; play/stop on the play mode",
			"Turn: second value (octave, gate position, slide mode, BPM x10)\nClick: play/stop",
			"Turn: change the value in the editor\nClick: reset to the first stage",
		};
		for (int i = 0; i < 3; i++) {
			ParamQuantity* pq = configParam<EncoderQuantity>(i, -ENC_RANGE, ENC_RANGE, 0.f, names[i]);
			pq->snapEnabled = true;
			pq->smoothEnabled = false;
			pq->randomizeEnabled = false;
			pq->resetEnabled = false;
			pq->description = descriptions[i];
			turns[i] = 0;
			pushes[i] = 0;
		}

		configInput(CLOCK_INPUT, "Clock");
		configInput(RESET_INPUT, "Reset");
		configInput(CVA_INPUT, "CV A (stage select, 0-10V)");
		configInput(CVB_INPUT, "CV B (gate length, ±5V)");

		configOutput(PITCH_OUTPUT, "Pitch (1V/oct)");
		configOutput(GATE_OUTPUT, "Gate / envelope");
		configOutput(AUXA_OUTPUT, "Aux A gate");
		configOutput(AUXB_OUTPUT, "Aux B gate");

		core.seed(random::u32());
		core.render(display);
	}

	void onReset() override {
		core.init();
	}

	void onRandomize() override {
		for (int i = 0; i < spectrum::NUM_STAGES; i++)
			core.stage[i].pitch = 36 + (int)(random::uniform() * 25.f);
	}

	void process(const ProcessArgs& args) override {
		// encoders
		for (int i = 0; i < 3; i++) {
			int d = turns[i].exchange(0);
			if (d != 0)
				core.turn(i, d);
			int p = pushes[i].exchange(0);
			while (p-- > 0)
				core.push(i);
		}

		spectrum::Inputs in;
		in.clockConnected = inputs[CLOCK_INPUT].isConnected();
		in.clock = clockTrigger.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 1.f);
		in.reset = resetTrigger.process(inputs[RESET_INPUT].getVoltage(), 0.1f, 1.f);
		in.cvAConnected = inputs[CVA_INPUT].isConnected();
		in.cvA = inputs[CVA_INPUT].getVoltage();
		in.cvBConnected = inputs[CVB_INPUT].isConnected();
		in.cvB = inputs[CVB_INPUT].getVoltage();

		spectrum::Outputs out = core.process(args.sampleTime, in);

		outputs[PITCH_OUTPUT].setVoltage(out.pitch);
		outputs[GATE_OUTPUT].setVoltage(out.gate);
		outputs[AUXA_OUTPUT].setVoltage(out.auxA);
		outputs[AUXB_OUTPUT].setVoltage(out.auxB);

		// display at 60 fps, animation at the firmware's 25 fps
		core.animate(args.sampleTime);
		displayTimer += args.sampleTime;
		if (displayTimer >= 1.f / 60.f) {
			displayTimer = 0.f;
			core.render(display);
		}
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();

		json_t* stagesJ = json_array();
		for (int i = 0; i < spectrum::NUM_STAGES; i++) {
			const spectrum::Stage& s = core.stage[i];
			json_t* sJ = json_object();
#define SAVE(field) json_object_set_new(sJ, #field, json_integer(s.field))
			SAVE(pitch);
			SAVE(uPitch);
			SAVE(steps);
			SAVE(ratchet);
			SAVE(ratchetMode);
			SAVE(jumpback);
			SAVE(loopback);
			SAVE(gateLen);
			SAVE(gatePos);
			SAVE(gateStyle);
			SAVE(stepdiv);
			SAVE(slideMode);
			SAVE(slide);
			SAVE(aux);
#undef SAVE
			json_array_append_new(stagesJ, sJ);
		}
		json_object_set_new(rootJ, "stages", stagesJ);

		json_object_set_new(rootJ, "length", json_integer(core.set.length));
		json_object_set_new(rootJ, "bpm", json_integer(core.set.realbpm));
		json_object_set_new(rootJ, "scale", json_integer(core.set.scale));
		json_object_set_new(rootJ, "key", json_integer(core.set.key));
		json_object_set_new(rootJ, "playMode", json_integer(core.set.masterPlayMode));
		json_object_set_new(rootJ, "play", json_boolean(core.set.play));
		json_object_set_new(rootJ, "editMode", json_integer(core.edit.mode));
		json_object_set_new(rootJ, "editStage", json_integer(core.edit.stage));
		json_object_set_new(rootJ, "editView", json_boolean(core.edit.view));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		json_t* stagesJ = json_object_get(rootJ, "stages");
		if (stagesJ) {
			for (int i = 0; i < spectrum::NUM_STAGES && i < (int)json_array_size(stagesJ); i++) {
				spectrum::Stage s;
				json_t* sJ = json_array_get(stagesJ, i);
#define LOAD(field, lo, hi) \
				if (json_t* j = json_object_get(sJ, #field)) \
					s.field = clamp((int)json_integer_value(j), lo, hi)
				LOAD(pitch, 0, 119);
				LOAD(uPitch, -4, 4);
				LOAD(steps, 0, 15);
				LOAD(ratchet, 0, 8);
				LOAD(ratchetMode, 0, 4);
				LOAD(jumpback, 0, 8);
				LOAD(loopback, 1, 8);
				LOAD(gateLen, 0, 8);
				LOAD(gatePos, 0, 7);
				LOAD(gateStyle, 0, 6);
				LOAD(stepdiv, -3, 16);
				LOAD(slideMode, 0, 1);
				LOAD(slide, 0, 8);
				LOAD(aux, 0, 3);
#undef LOAD
				s.stepdiv = std::min(s.stepdiv, s.steps + 1);
				s.gatePos = std::min(s.gatePos, std::max(8 - s.gateLen, 0));
				s.gateLenLast = s.gateLen;
				core.stage[i] = s;
			}
		}

		auto getInt = [&](const char* key, int lo, int hi, int& dst) {
			if (json_t* j = json_object_get(rootJ, key))
				dst = clamp((int)json_integer_value(j), lo, hi);
		};
		auto getBool = [&](const char* key, bool& dst) {
			if (json_t* j = json_object_get(rootJ, key))
				dst = json_is_true(j);
		};
		getInt("length", 0, 7, core.set.length);
		getInt("bpm", 1, 799, core.set.realbpm);
		getInt("scale", 0, spectrum::Core::NUM_SCALES - 1, core.set.scale);
		getInt("key", 0, 11, core.set.key);
		int playMode = core.set.masterPlayMode;
		getInt("playMode", 0, 5, core.set.masterPlayMode);
		getBool("play", core.set.play);
		getInt("editMode", 0, spectrum::NUM_MODES - 1, core.edit.mode);
		getInt("editStage", 0, spectrum::NUM_STAGES - 1, core.edit.stage);
		getBool("editView", core.edit.view);
		if (core.edit.mode == spectrum::MODE_UNUSED)
			core.edit.mode = 0;

		if (core.edit.view && core.edit.mode == spectrum::MODE_PLAY)
			core.edit.view = false;
		// keep the play direction unless the play mode itself changed
		if (core.set.masterPlayMode != playMode)
			core.setPlayMode();
	}
};


// An endless encoder with a push switch. Dragging turns it one detent per few
// pixels; clicking without dragging presses the switch.
struct SpectrumEncoder : RoundBlackKnob {
	float dragAccum = 0.f;
	float dragDistance = 0.f;

	SpectrumEncoder() {
		minAngle = -ENC_RANGE * (2.f * M_PI / ENC_DETENTS);
		maxAngle = ENC_RANGE * (2.f * M_PI / ENC_DETENTS);
		smooth = false;
		snap = true;
		// Nobots-style knob: white cap and pointer turn over a black skirt
		setSvg(Svg::load(asset::plugin(pluginInstance, "res/Encoder.svg")));
		bg->setSvg(Svg::load(asset::plugin(pluginInstance, "res/Encoder_bg.svg")));
	}

	void nudge(int delta);

	void onDragStart(const DragStartEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		dragAccum = 0.f;
		dragDistance = 0.f;
		if (settings::allowCursorLock)
			APP->window->cursorLock();
	}

	void onDragMove(const DragMoveEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		float d = -e.mouseDelta.y;
		dragDistance += std::fabs(e.mouseDelta.x) + std::fabs(e.mouseDelta.y);
		float perDetent = ENC_PIXELS_PER_DETENT;
		if ((APP->window->getMods() & RACK_MOD_MASK) == RACK_MOD_CTRL)
			perDetent *= 4.f;
		dragAccum += d;
		while (dragAccum >= perDetent) {
			dragAccum -= perDetent;
			nudge(1);
		}
		while (dragAccum <= -perDetent) {
			dragAccum += perDetent;
			nudge(-1);
		}
	}

	void onDragEnd(const DragEndEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		if (settings::allowCursorLock)
			APP->window->cursorUnlock();
		if (dragDistance < 2.f) {
			Spectrum* m = dynamic_cast<Spectrum*>(module);
			if (m)
				m->pushes[paramId]++;
		}
	}

	void onHoverScroll(const HoverScrollEvent& e) override {
		// like Rack's knobs, only take the wheel when knob scrolling is on;
		// otherwise let it scroll the rack
		if (!settings::knobScroll)
			return;
		float y = e.scrollDelta.y;
		if (y != 0.f) {
			nudge(y > 0.f ? 1 : -1);
			e.consume(this);
		}
	}

	void onDoubleClick(const DoubleClickEvent& e) override {
		// no reset: the second click already counts as a push
	}
};


// The 8x8 RGB LED matrix.
struct MatrixDisplay : widget::Widget {
	Spectrum* module = nullptr;
	float pitch = 0.f;  // px between LEDs
	uint8_t gamma[256];

	MatrixDisplay() {
		// LEDs are linear light; the screen is gamma encoded
		for (int i = 0; i < 256; i++)
			gamma[i] = (uint8_t)std::round(255.f * std::pow(i / 255.f, 1.f / 2.2f));
	}

	void getFrame(spectrum::CRGB leds[spectrum::NUM_LEDS]) {
		if (module) {
			std::copy(module->display, module->display + spectrum::NUM_LEDS, leds);
			return;
		}
		// module browser preview
		static spectrum::Core preview;
		preview.render(leds);
	}

	void cellRect(int i, float inset, float& x, float& y, float& s) {
		int col = i / 8, row = i % 8;
		x = col * pitch + inset;
		y = row * pitch + inset;
		s = pitch - 2 * inset;
	}

	void draw(const DrawArgs& args) override {
		// unlit LEDs
		for (int i = 0; i < spectrum::NUM_LEDS; i++) {
			float x, y, s;
			cellRect(i, pitch * 0.1f, x, y, s);
			nvgBeginPath(args.vg);
			nvgRoundedRect(args.vg, x, y, s, s, s * 0.12f);
			nvgFillColor(args.vg, nvgRGB(0x1c, 0x1c, 0x20));
			nvgFill(args.vg);
		}
		Widget::draw(args);
	}

	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1) {
			spectrum::CRGB leds[spectrum::NUM_LEDS];
			getFrame(leds);
			for (int i = 0; i < spectrum::NUM_LEDS; i++) {
				const spectrum::CRGB& c = leds[i];
				if (!c.r && !c.g && !c.b)
					continue;
				NVGcolor col = nvgRGB(gamma[c.r], gamma[c.g], gamma[c.b]);
				float x, y, s;

				// glow
				cellRect(i, 0.f, x, y, s);
				NVGcolor glow = col;
				glow.a = 0.35f;
				NVGcolor clear = col;
				clear.a = 0.f;
				nvgBeginPath(args.vg);
				nvgRect(args.vg, x - pitch * 0.3f, y - pitch * 0.3f, s + pitch * 0.6f, s + pitch * 0.6f);
				nvgFillPaint(args.vg, nvgBoxGradient(args.vg, x + pitch * 0.1f, y + pitch * 0.1f, s - pitch * 0.2f, s - pitch * 0.2f, pitch * 0.15f, pitch * 0.5f, glow, clear));
				nvgFill(args.vg);

				// LED
				cellRect(i, pitch * 0.1f, x, y, s);
				nvgBeginPath(args.vg);
				nvgRoundedRect(args.vg, x, y, s, s, s * 0.12f);
				nvgFillColor(args.vg, col);
				nvgFill(args.vg);
			}
		}
		Widget::drawLayer(args, layer);
	}
};


struct SpectrumWidget : ModuleWidget {
	// Undo: an edit with ALT or VALUE is recorded as one history step once the
	// encoder has been still for a moment.
	json_t* editOldJ = nullptr;
	double lastEditTime = 0.0;

	void noteEdit(int encoder) {
		if (!module || encoder == Spectrum::MODE_PARAM)
			return;
		if (!editOldJ)
			editOldJ = module->toJson();
		lastEditTime = system::getTime();
	}

	void step() override {
		ModuleWidget::step();
		Spectrum* m = dynamic_cast<Spectrum*>(module);
		if (!editOldJ || !m)
			return;
		if (m->turns[Spectrum::ALT_PARAM] != 0 || m->turns[Spectrum::VALUE_PARAM] != 0)
			return;
		if (system::getTime() - lastEditTime < 0.4)
			return;
		json_t* newJ = m->toJson();
		if (json_equal(json_object_get(editOldJ, "data"), json_object_get(newJ, "data"))) {
			json_decref(editOldJ);
			json_decref(newJ);
		}
		else {
			history::ModuleChange* h = new history::ModuleChange;
			h->name = "edit Spectrum";
			h->moduleId = m->id;
			h->oldModuleJ = editOldJ;
			h->newModuleJ = newJ;
			APP->history->push(h);
		}
		editOldJ = nullptr;
	}

	~SpectrumWidget() {
		if (editOldJ)
			json_decref(editOldJ);
	}

	SpectrumWidget(Spectrum* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Spectrum.svg")));

		addChild(createWidget<ScrewBlack>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewBlack>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewBlack>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewBlack>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// matrix: 8 x 5.4mm cells, top-left at (8.88, 13.6) mm, matching res/Spectrum.svg
		MatrixDisplay* matrix = createWidget<MatrixDisplay>(mm2px(Vec(8.88f, 13.6f)));
		matrix->module = module;
		matrix->box.size = mm2px(Vec(43.2f, 43.2f));
		matrix->pitch = mm2px(5.4f);
		addChild(matrix);

		addParam(createParamCentered<SpectrumEncoder>(mm2px(Vec(12.0f, 73.0f)), module, Spectrum::MODE_PARAM));
		addParam(createParamCentered<SpectrumEncoder>(mm2px(Vec(30.48f, 73.0f)), module, Spectrum::ALT_PARAM));
		addParam(createParamCentered<SpectrumEncoder>(mm2px(Vec(48.96f, 73.0f)), module, Spectrum::VALUE_PARAM));

		const float jx[4] = {9.0f, 23.32f, 37.64f, 51.96f};
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(jx[0], 90.6f)), module, Spectrum::CLOCK_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(jx[1], 90.6f)), module, Spectrum::RESET_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(jx[2], 90.6f)), module, Spectrum::CVA_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(jx[3], 90.6f)), module, Spectrum::CVB_INPUT));

		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(jx[0], 111.0f)), module, Spectrum::PITCH_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(jx[1], 111.0f)), module, Spectrum::GATE_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(jx[2], 111.0f)), module, Spectrum::AUXA_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(jx[3], 111.0f)), module, Spectrum::AUXB_OUTPUT));
	}
};


void SpectrumEncoder::nudge(int delta) {
	Spectrum* m = dynamic_cast<Spectrum*>(module);
	if (!m)
		return;
	if (SpectrumWidget* mw = getAncestorOfType<SpectrumWidget>())
		mw->noteEdit(paramId);
	m->turns[paramId] += delta;
	// the knob's value only turns it on screen
	ParamQuantity* pq = getParamQuantity();
	if (pq)
		pq->setValue(clamp(pq->getValue() + delta, -ENC_RANGE, ENC_RANGE));
}


Model* modelSpectrum = createModel<Spectrum, SpectrumWidget>("Spectrum");
