// ChowDSP BBDDelay linear delay core. BSD-3-Clause. WDF stage removed.
#pragma once

#include "BBDFilters.hpp"
#include <algorithm>
#include <array>
#include <numeric>
#include <vector>

template<size_t STAGES>
class BBDDelayLine
{
public:
    BBDDelayLine() { inputFilters.reserve(FilterSpec::N_filt); outputFilters.reserve(FilterSpec::N_filt); }

    void prepare (double sampleRate);
    void setParameters (float delayMs, float freq);

    inline float process (float u, bool reconstruct)
    {
        std::array<std::complex<float>, FilterSpec::N_filt> xOutAccum;
        std::fill (xOutAccum.begin(), xOutAccum.end(), std::complex<float>());

        float ogOutput = yBBD_old;
        while (tn < Ts)
        {
            if (evenOn)
            {
                std::array<std::complex<float>, FilterSpec::N_filt> gIn;
                for (size_t i = 0; i < FilterSpec::N_filt; ++i)
                    gIn[i] = inputFilters[i].calcGUp();
                buffer[bufferPtr++] = std::real (std::inner_product (xIn.begin(), xIn.end(), gIn.begin(), std::complex<float>()));
                bufferPtr = (bufferPtr < STAGES) ? bufferPtr : 0;
            }
            else
            {
                auto yBBD = buffer[bufferPtr];
                auto delta = yBBD - yBBD_old;
                yBBD_old = yBBD;
                ogOutput = yBBD;
                for (size_t i = 0; i < FilterSpec::N_filt; ++i)
                    xOutAccum[i] += outputFilters[i].calcGUp() * delta;
            }

            evenOn = ! evenOn;
            tn += Ts_bbd;
        }
        tn -= Ts;

        for (size_t i = 0; i < FilterSpec::N_filt; ++i)
        {
            inputFilters[i].calcGDown();
            outputFilters[i].calcGDown();
        }

        for (auto& iFilt : inputFilters)
            iFilt.process (u);

        for (size_t i = 0; i < FilterSpec::N_filt; ++i)
            outputFilters[i].process (xOutAccum[i]);

        float output = ogOutput;
        if (reconstruct)
            output = H0 * yBBD_old + std::real (std::accumulate (xOut.begin(), xOut.end(), std::complex<float>()));

        return output;
    }

private:
    float FS = 48000.0f;
    float Ts = 1.0f / FS;
    float Ts_bbd = Ts;

    std::vector<InputFilter> inputFilters;
    std::vector<OutputFilter> outputFilters;
    float H0 = 1.0f;

    std::array<std::complex<float>, FilterSpec::N_filt> xIn;
    std::array<std::complex<float>, FilterSpec::N_filt> xOut;

    std::array<float, STAGES> buffer;
    size_t bufferPtr = 0;

    float yBBD_old = 0.0f;
    float tn = 0.0f;
    float tn_delta = 0.0f;
    bool evenOn = true;

    BBDDelayLine(const BBDDelayLine&) = delete;
    BBDDelayLine& operator=(const BBDDelayLine&) = delete;
};
