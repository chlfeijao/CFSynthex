// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <memory>

struct EffectSettings
{
    int tapeMix = 0, tapeTime = 44564, tapeRegen = 36045, tapeTone = 32768;
    int tapeRes = 29491, tapeFlutter = 6554;
    int bbdMix = 0, bbdTime = 180, bbdFeedback = 18350, bbdTone = 3600;
    int greyMix = 0, greyTime = 360, greySize = 78643, greyDamp = 22938;
    int greyDiffusion = 39322, greyFeedback = 39322;
    int flangeMix = 0, flangeRate = 16384, flangeDepth = 42598, flangeFeedback = 19661;
    int flangeInvert = 0;
    int phaserMix = 0, phaserRate = 19661, phaserDepth = 52429;
    int phaserFeedback = 19661, phaserStages = 8;
    int diffuseMix = 0, diffuseTime = 320, diffuseFeedback = 45056, diffuseSpread = 29491;
    int spaceMix = 0, spaceRate = 16384, spaceDepth = 39322, spaceFeedback = 13107, spaceMode = 0;
};

class Effects
{
public:
    Effects();
    ~Effects();
    void prepare(int sampleRate);
    void reset();
    void process(const EffectSettings&, float* left, float* right, int count);
private:
    struct State;
    std::unique_ptr<State> state_;
};
