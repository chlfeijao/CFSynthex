/* ------------------------------------------------------------
name: "flanger"
Code generated with Faust 2.79.3 (https://faust.grame.fr)
Compilation options: -lang cpp -light -ct 1 -cn Cf_flanger -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0
------------------------------------------------------------ */

#ifndef  __Cf_flanger_H__
#define  __Cf_flanger_H__

#ifndef FAUSTFLOAT
#define FAUSTFLOAT float
#endif 

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <math.h>

#ifndef FAUSTCLASS 
#define FAUSTCLASS Cf_flanger
#endif

#ifdef __APPLE__ 
#define exp10f __exp10f
#define exp10 __exp10
#endif

#if defined(_WIN32)
#define RESTRICT __restrict
#else
#define RESTRICT __restrict__
#endif

class Cf_flangerSIG0 {
	
  private:
	
	int iVec2[2];
	int iRec2[2];
	
  public:
	
	int getNumInputsCf_flangerSIG0() {
		return 0;
	}
	int getNumOutputsCf_flangerSIG0() {
		return 1;
	}
	
	void instanceInitCf_flangerSIG0(int sample_rate) {
		for (int l3 = 0; l3 < 2; l3 = l3 + 1) {
			iVec2[l3] = 0;
		}
		for (int l4 = 0; l4 < 2; l4 = l4 + 1) {
			iRec2[l4] = 0;
		}
	}
	
	void fillCf_flangerSIG0(int count, float* table) {
		for (int i1 = 0; i1 < count; i1 = i1 + 1) {
			iVec2[0] = 1;
			iRec2[0] = (iVec2[1] + iRec2[1]) % 65536;
			table[i1] = std::sin(9.58738e-05f * float(iRec2[0]));
			iVec2[1] = iVec2[0];
			iRec2[1] = iRec2[0];
		}
	}

};

static Cf_flangerSIG0* newCf_flangerSIG0() { return (Cf_flangerSIG0*)new Cf_flangerSIG0(); }
static void deleteCf_flangerSIG0(Cf_flangerSIG0* dsp) { delete dsp; }

static float ftbl0Cf_flangerSIG0[65536];

class Cf_flanger : public dsp {
	
 private:
	
	FAUSTFLOAT fCheckbox0;
	int iVec0[2];
	int fSampleRate;
	float fConst0;
	float fConst1;
	float fConst2;
	FAUSTFLOAT fHslider0;
	float fRec1[2];
	int IOTA0;
	float fVec1[2048];
	FAUSTFLOAT fHslider1;
	float fRec4[2];
	float fConst3;
	float fRec3[2];
	FAUSTFLOAT fHslider2;
	float fRec5[2];
	float fRec0[2];
	float fVec3[2048];
	float fRec6[2];
	
 public:
	Cf_flanger() {
	}
	
	void metadata(Meta* m) { 
		m->declare("basics.lib/name", "Faust Basic Element Library");
		m->declare("basics.lib/version", "1.21.0");
		m->declare("compile_options", "-lang cpp -light -ct 1 -cn Cf_flanger -es 1 -mcd 16 -mdd 1024 -mdy 33 -single -ftz 0");
		m->declare("delays.lib/name", "Faust Delay Library");
		m->declare("delays.lib/version", "1.1.0");
		m->declare("filename", "flanger.dsp");
		m->declare("maths.lib/author", "GRAME");
		m->declare("maths.lib/copyright", "GRAME");
		m->declare("maths.lib/license", "LGPL with exception");
		m->declare("maths.lib/name", "Faust Math Library");
		m->declare("maths.lib/version", "2.8.1");
		m->declare("name", "flanger");
		m->declare("oscillators.lib/name", "Faust Oscillator Library");
		m->declare("oscillators.lib/version", "1.6.0");
		m->declare("phaflangers.lib/name", "Faust Phaser and Flanger Library");
		m->declare("phaflangers.lib/version", "1.1.0");
		m->declare("platform.lib/name", "Generic Platform Library");
		m->declare("platform.lib/version", "1.3.0");
		m->declare("signals.lib/name", "Faust Signal Routing Library");
		m->declare("signals.lib/version", "1.6.0");
	}

	virtual int getNumInputs() {
		return 2;
	}
	virtual int getNumOutputs() {
		return 2;
	}
	
	static void classInit(int sample_rate) {
		Cf_flangerSIG0* sig0 = newCf_flangerSIG0();
		sig0->instanceInitCf_flangerSIG0(sample_rate);
		sig0->fillCf_flangerSIG0(65536, ftbl0Cf_flangerSIG0);
		deleteCf_flangerSIG0(sig0);
	}
	
	virtual void instanceConstants(int sample_rate) {
		fSampleRate = sample_rate;
		fConst0 = std::min<float>(1.92e+05f, std::max<float>(1.0f, float(fSampleRate)));
		fConst1 = 44.1f / fConst0;
		fConst2 = 1.0f - fConst1;
		fConst3 = 1.0f / fConst0;
	}
	
	virtual void instanceResetUserInterface() {
		fCheckbox0 = FAUSTFLOAT(0.0f);
		fHslider0 = FAUSTFLOAT(0.3f);
		fHslider1 = FAUSTFLOAT(0.25f);
		fHslider2 = FAUSTFLOAT(0.65f);
	}
	
	virtual void instanceClear() {
		for (int l0 = 0; l0 < 2; l0 = l0 + 1) {
			iVec0[l0] = 0;
		}
		for (int l1 = 0; l1 < 2; l1 = l1 + 1) {
			fRec1[l1] = 0.0f;
		}
		IOTA0 = 0;
		for (int l2 = 0; l2 < 2048; l2 = l2 + 1) {
			fVec1[l2] = 0.0f;
		}
		for (int l5 = 0; l5 < 2; l5 = l5 + 1) {
			fRec4[l5] = 0.0f;
		}
		for (int l6 = 0; l6 < 2; l6 = l6 + 1) {
			fRec3[l6] = 0.0f;
		}
		for (int l7 = 0; l7 < 2; l7 = l7 + 1) {
			fRec5[l7] = 0.0f;
		}
		for (int l8 = 0; l8 < 2; l8 = l8 + 1) {
			fRec0[l8] = 0.0f;
		}
		for (int l9 = 0; l9 < 2048; l9 = l9 + 1) {
			fVec3[l9] = 0.0f;
		}
		for (int l10 = 0; l10 < 2; l10 = l10 + 1) {
			fRec6[l10] = 0.0f;
		}
	}
	
	virtual void init(int sample_rate) {
		classInit(sample_rate);
		instanceInit(sample_rate);
	}
	
	virtual void instanceInit(int sample_rate) {
		instanceConstants(sample_rate);
		instanceResetUserInterface();
		instanceClear();
	}
	
	virtual Cf_flanger* clone() {
		return new Cf_flanger();
	}
	
	virtual int getSampleRate() {
		return fSampleRate;
	}
	
	virtual void buildUserInterface(UI* ui_interface) {
		ui_interface->openVerticalBox("flanger");
		ui_interface->addHorizontalSlider("Depth", &fHslider2, FAUSTFLOAT(0.65f), FAUSTFLOAT(0.0f), FAUSTFLOAT(1.0f), FAUSTFLOAT(0.001f));
		ui_interface->addHorizontalSlider("Feedback", &fHslider0, FAUSTFLOAT(0.3f), FAUSTFLOAT(0.0f), FAUSTFLOAT(0.9f), FAUSTFLOAT(0.001f));
		ui_interface->addCheckButton("Invert", &fCheckbox0);
		ui_interface->addHorizontalSlider("Rate", &fHslider1, FAUSTFLOAT(0.25f), FAUSTFLOAT(0.02f), FAUSTFLOAT(6.0f), FAUSTFLOAT(0.001f));
		ui_interface->closeBox();
	}
	
	virtual void compute(int count, FAUSTFLOAT** RESTRICT inputs, FAUSTFLOAT** RESTRICT outputs) {
		FAUSTFLOAT* input0 = inputs[0];
		FAUSTFLOAT* input1 = inputs[1];
		FAUSTFLOAT* output0 = outputs[0];
		FAUSTFLOAT* output1 = outputs[1];
		float fSlow0 = ((int(float(fCheckbox0))) ? -0.9f : 0.9f);
		float fSlow1 = fConst1 * float(fHslider0);
		float fSlow2 = fConst1 * float(fHslider1);
		float fSlow3 = fConst1 * float(fHslider2);
		for (int i0 = 0; i0 < count; i0 = i0 + 1) {
			float fTemp0 = float(input0[i0]);
			iVec0[0] = 1;
			fRec1[0] = fSlow1 + fConst2 * fRec1[1];
			float fTemp1 = fRec1[0] * fRec0[1] - fTemp0;
			fVec1[IOTA0 & 2047] = fTemp1;
			fRec4[0] = fSlow2 + fConst2 * fRec4[1];
			float fTemp2 = ((1 - iVec0[1]) ? 0.0f : fRec3[1] + fConst3 * fRec4[0]);
			fRec3[0] = fTemp2 - std::floor(fTemp2);
			float fTemp3 = ftbl0Cf_flangerSIG0[std::max<int>(0, std::min<int>(int(65536.0f * fRec3[0]), 65535))];
			fRec5[0] = fSlow3 + fConst2 * fRec5[1];
			float fTemp4 = fConst0 * (0.003f * fRec5[0] * (fTemp3 + 1.0f) + 0.0007f);
			int iTemp5 = int(fTemp4);
			float fTemp6 = std::floor(fTemp4);
			fRec0[0] = fVec1[(IOTA0 - std::min<int>(1025, std::max<int>(0, iTemp5))) & 2047] * (fTemp6 + (1.0f - fTemp4)) + (fTemp4 - fTemp6) * fVec1[(IOTA0 - std::min<int>(1025, std::max<int>(0, iTemp5 + 1))) & 2047];
			output0[i0] = FAUSTFLOAT(0.5f * (fTemp0 + fRec0[0] * fSlow0));
			float fTemp7 = float(input1[i0]);
			float fTemp8 = fRec1[0] * fRec6[1] - fTemp7;
			fVec3[IOTA0 & 2047] = fTemp8;
			float fTemp9 = fConst0 * (0.003f * fRec5[0] * (1.0f - fTemp3) + 0.0007f);
			int iTemp10 = int(fTemp9);
			float fTemp11 = std::floor(fTemp9);
			fRec6[0] = fVec3[(IOTA0 - std::min<int>(1025, std::max<int>(0, iTemp10))) & 2047] * (fTemp11 + (1.0f - fTemp9)) + (fTemp9 - fTemp11) * fVec3[(IOTA0 - std::min<int>(1025, std::max<int>(0, iTemp10 + 1))) & 2047];
			output1[i0] = FAUSTFLOAT(0.5f * (fTemp7 + fRec6[0] * fSlow0));
			iVec0[1] = iVec0[0];
			fRec1[1] = fRec1[0];
			IOTA0 = IOTA0 + 1;
			fRec4[1] = fRec4[0];
			fRec3[1] = fRec3[0];
			fRec5[1] = fRec5[0];
			fRec0[1] = fRec0[0];
			fRec6[1] = fRec6[0];
		}
	}

};

#endif
