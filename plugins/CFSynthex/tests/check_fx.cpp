// SPDX-License-Identifier: GPL-3.0-only
#include "fx/Effects.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

int main()
{
    Effects fx;
    fx.prepare(44100);
    constexpr int Frames = 256;
    std::array<float, Frames> left{}, right{};
    constexpr const char* names[] = {
        "TapeDelay2", "BBDDelay", "Greyhole", "Faust flanger", "ChowPhaser", "Diffuse Echo", "Space Mod"
    };
    constexpr int EffectSettings::* mixes[] = {
        &EffectSettings::tapeMix, &EffectSettings::bbdMix, &EffectSettings::greyMix,
        &EffectSettings::flangeMix, &EffectSettings::phaserMix, &EffectSettings::diffuseMix,
        &EffectSettings::spaceMix
    };
    for (size_t effect = 0; effect < std::size(mixes); ++effect) {
        EffectSettings config;
        config.*mixes[effect] = 65536;
        float difference = 0;
        for (int block = 0; block < 420; ++block) {
            left.fill(0);
            right.fill(0);
            if (block == 0) left[0] = right[0] = 0.4f;
            fx.process(config, left.data(), right.data(), Frames);
            for (int i = 0; i < Frames; ++i) {
                if (!std::isfinite(left[i]) || !std::isfinite(right[i]) ||
                    std::abs(left[i]) > 4 || std::abs(right[i]) > 4) {
                    std::fprintf(stderr, "Unstable output: %s\n", names[effect]);
                    return 1;
                }
                const float dry = block == 0 && i == 0 ? 0.4f : 0;
                difference += std::abs(left[i] - dry) + std::abs(right[i] - dry);
            }
        }
        if (difference < 0.001f) return 2;
        std::printf("%s: impulse response finite and distinct from bypass (%.3f)\n", names[effect], difference);
        fx.reset();
    }

    left.fill(0.1f);
    right.fill(-0.1f);
    fx.process({}, left.data(), right.data(), Frames);
    if (!std::all_of(left.begin(), left.end(), [](float x) { return x == 0.1f; }) ||
        !std::all_of(right.begin(), right.end(), [](float x) { return x == -0.1f; }))
        return 3;
}
