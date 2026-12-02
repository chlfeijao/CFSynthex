// Airwindows TapeDelay2 DSP by Chris Johnson. MIT. MPC wrapper.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

class TapeDelay2 {
public:
    void reset();
    void processReplacing(float** inputs, float** outputs, int sampleFrames);
    double sampleRate = 44100;
    float A = 0.68f, B = 0.55f, C = 0.5f, D = 0.45f, E = 0.1f, F = 1.0f;
private:
    double getSampleRate() const { return sampleRate; }
	double dL[88211];
	double prevSampleL;
	double delayL;
	double sweepL;
	double regenFilterL[9];
	double outFilterL[9];
	double lastRefL[10];
	
	double dR[88211];
	double prevSampleR;
	double delayR;
	double sweepR;
	double regenFilterR[9];
	double outFilterR[9];
	double lastRefR[10];
	
	int cycle;
	
	uint32_t fpdL;
	uint32_t fpdR;
};
