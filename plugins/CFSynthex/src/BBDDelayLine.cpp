// ChowDSP BBDDelay. BSD-3-Clause. Adapted for MPC.
#include "fx/BBDDelayLine.hpp"

template<size_t STAGES>
void BBDDelayLine<STAGES>::prepare (double sampleRate)
{
    evenOn = true;
    FS = (float) sampleRate;
    Ts = 1.0f / FS;

    bufferPtr = 0;
    std::fill (buffer.begin(), buffer.end(), 0.0f);

    inputFilters.clear();
    outputFilters.clear();
    yBBD_old = 0.0f;
    using namespace FilterSpec;
    H0 = 0.0f;
    for (size_t i = 0; i < N_filt; ++i)
    {
        inputFilters.push_back  (InputFilter  (iFiltRoot[i], iFiltPole[i], Ts, &xIn[i]));
        outputFilters.push_back (OutputFilter (oFiltRoot[i], oFiltPole[i], Ts, &xOut[i]));
        H0 -= std::real (outputFilters.back().getGCoef());
    }

    tn = 0.0f;
    evenOn = true;


}

template<size_t STAGES>
void BBDDelayLine<STAGES>::setParameters (float delayMs, float freq)
{
    delayMs = std::max (delayMs, 0.1f); // don't divide by zero!
    auto delaySec = 0.001f * delayMs;
    auto clock_rate_hz = (2.0f * (float) STAGES) / delaySec;
    tn_delta = clock_rate_hz * Ts;
    Ts_bbd = 1.0f / clock_rate_hz;

    for (auto& iFilt : inputFilters)
        iFilt.set_freq (freq, 2 * Ts_bbd, tn);

    for (auto& oFilt : outputFilters)
        oFilt.set_freq (freq, 2 * Ts_bbd, tn);
}

template class BBDDelayLine<1024>;
