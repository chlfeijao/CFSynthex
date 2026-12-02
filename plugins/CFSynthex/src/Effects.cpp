// SPDX-License-Identifier: GPL-3.0-only
#include "fx/Effects.hpp"
#include "fx/TapeDelay2.hpp"
#include "fx/BBDDelayLine.hpp"
#include "fx/PhaseSection.hpp"
#include "fx/FBSection.hpp"

#include <array>
#include <cstring>
#include <mutex>

// Minimal host adapter for the two Faust-generated processors.
struct dsp { virtual ~dsp() = default; };
struct Meta { void declare(const char*, const char*) {} };
struct UI {
    struct Control { const char* name; float* zone; };
    std::array<Control, 8> controls{};
    unsigned count = 0;

    void openVerticalBox(const char*) {}
    void closeBox() {}
    void declare(float*, const char*, const char*) {}
    void addHorizontalSlider(const char* name, float* zone, float, float, float, float)
    { controls[count++] = {name, zone}; }
    void addCheckButton(const char* name, float* zone)
    { addHorizontalSlider(name, zone, 0, 0, 1, 1); }
    void set(const char* name, float value) const {
        for (unsigned i = 0; i < count; ++i)
            if (std::strcmp(name, controls[i].name) == 0) {
                *controls[i].zone = value;
                return;
            }
    }
};
#include "fx/flanger.hpp"
#include "fx/greyhole.hpp"

namespace {
constexpr float pi = 3.14159265358979323846f;
float plain(int v) { return float(v) / 65536.0f; }
float mix(float dry, float wet, float weight) { return dry + weight * (wet - dry); }
float sat(float x) { return std::clamp(x, -2.0f, 2.0f); }

template<unsigned N>
struct Line {
    static_assert((N & (N - 1)) == 0);
    std::array<float, N> cells{};
    unsigned writePos = 0;
    void clear() { cells.fill(0); writePos = 0; }
    void push(float value) {
        cells[writePos] = value;
        writePos = (writePos + 1) & (N - 1);
    }
    float tap(float delay) const {
        delay = std::clamp(delay, 1.0f, float(N - 2));
        const auto offset = static_cast<unsigned>(delay);
        return mix(cells[(writePos - offset) & (N - 1)],
                   cells[(writePos - offset - 1) & (N - 1)], delay - offset);
    }
};

struct Phase {
    PhaseSection stage;
    FBSection filter;
    float pos = 0;
    void reset(int sr, float offset) { stage.reset(sr); filter.reset(sr); pos = offset; }
    float tick(float input, float rate, float depth, float feedback, int stages, int sr) {
        const float light = 20.1f - 20.0f * std::sin(2 * pi * pos) * depth;
        pos += rate / sr;
        if (pos >= 1) pos -= 1;
        const float resistance = 100000.0f * std::pow(light / 0.1f, -0.75f);
        filter.calcCoefs(resistance, -feedback);
        stage.calcCoefs(resistance);
        const float filtered = filter.processSampleTanh(input, 1, 1, 1);
        return 0.5f * (filtered + stage.processSample(filtered, float(stages)));
    }
};
}

struct Effects::State
{
    int sr = 44100;
    bool prepared = false;
    TapeDelay2 tape;
    Cf_greyhole grey;
    Cf_flanger flange;
    UI greyUI, flangeUI;
    BBDDelayLine<1024> bbd[2];
    float bbdLast[2]{};
    int bbdTime = 0, bbdTone = 0;
    Phase phase[2];
    std::array<Line<65536>, 4> diffuse;
    std::array<Line<4096>, 2> space;
    float spacePhase = 0;

    std::array<float, 256> wetL{}, wetR{};
    unsigned active = 0;

    State() {
        grey.buildUserInterface(&greyUI);
        flange.buildUserInterface(&flangeUI);
        static std::once_flag tables;
        std::call_once(tables, [] {
            Cf_greyhole::classInit(44100);
            Cf_flanger::classInit(44100);
        });
    }
};

Effects::Effects() : state_(std::make_unique<State>()) {}
Effects::~Effects() = default;

void Effects::prepare(int sampleRate)
{
    auto& s = *state_;
    s.sr = std::clamp(sampleRate, 8000, 192000);
    s.tape.sampleRate = s.sr;
    s.grey.instanceInit(s.sr);
    s.flange.instanceInit(s.sr);
    s.prepared = true;
    s.active = 127;
    reset();
}

void Effects::reset()
{
    auto& s = *state_;
    if (!s.prepared) return;
    if (s.active & 1) s.tape.reset();
    if (s.active & 2) {
        for (auto& line : s.bbd) line.prepare(s.sr);
        s.bbdLast[0] = s.bbdLast[1] = 0;
        s.bbdTime = s.bbdTone = 0;
    }
    if (s.active & 4) s.grey.instanceClear();
    if (s.active & 8) s.flange.instanceClear();
    if (s.active & 16) {
        s.phase[0].reset(s.sr, 0);
        s.phase[1].reset(s.sr, 0.25f);
    }
    if (s.active & 32) for (auto& line : s.diffuse) line.clear();
    if (s.active & 64) {
        for (auto& line : s.space) line.clear();
        s.spacePhase = 0;
    }
    s.active = 0;
}

void Effects::process(const EffectSettings& x, float* left, float* right, int count)
{
    auto& s = *state_;
    if (!s.prepared) return;
    float* input[] = {left, right};
    float* wet[] = {s.wetL.data(), s.wetR.data()};
    auto blend = [&](float amount) {
        for (int c = 0; c < 2; ++c)
            for (int n = 0; n < count; ++n)
                input[c][n] = mix(input[c][n], wet[c][n], amount);
    };

    if (x.phaserMix) {
        s.active |= 16;
        for (int c = 0; c < 2; ++c)
            for (int n = 0; n < count; ++n)
                wet[c][n] = s.phase[c].tick(input[c][n], plain(x.phaserRate), plain(x.phaserDepth),
                                            plain(x.phaserFeedback), x.phaserStages, s.sr);
        blend(plain(x.phaserMix));
    }
    if (x.flangeMix) {
        s.active |= 8;
        s.flangeUI.set("Rate", plain(x.flangeRate));
        s.flangeUI.set("Depth", plain(x.flangeDepth));
        s.flangeUI.set("Feedback", plain(x.flangeFeedback));
        s.flangeUI.set("Invert", float(x.flangeInvert));
        s.flange.compute(count, input, wet);
        blend(plain(x.flangeMix));
    }
    if (x.spaceMix) {
        s.active |= 64;
        constexpr float base[] = {0.003f, 0.019f, 0.011f, 0.031f};
        constexpr float sweep[] = {0.002f, 0.007f, 0.008f, 0.012f};
        const int mode = x.spaceMode;
        const float speed = plain(x.spaceRate) / s.sr;
        for (int n = 0; n < count; ++n) {
            for (int c = 0; c < 2; ++c) {
                const float osc = std::sin(2 * pi * (s.spacePhase + 0.25f * c));
                const float delay = (base[mode] + osc * sweep[mode] * plain(x.spaceDepth)) * s.sr;
                const float y = s.space[c].tap(delay);
                s.space[c].push(sat(input[c][n] + y * plain(x.spaceFeedback)));
                wet[c][n] = mode == 2 ? y : 0.5f * (input[c][n] + y);
            }
            s.spacePhase += speed;
            if (s.spacePhase >= 1) s.spacePhase -= 1;
        }
        blend(plain(x.spaceMix));
    }
    if (x.tapeMix) {
        s.active |= 1;
        s.tape.A = plain(x.tapeTime);
        s.tape.B = plain(x.tapeRegen);
        s.tape.C = plain(x.tapeTone);
        s.tape.D = plain(x.tapeRes);
        s.tape.E = plain(x.tapeFlutter);
        s.tape.processReplacing(input, wet, count);
        blend(plain(x.tapeMix));
    }
    if (x.bbdMix) {
        s.active |= 2;
        if (x.bbdTime != s.bbdTime || x.bbdTone != s.bbdTone) {
            s.bbdTime = x.bbdTime;
            s.bbdTone = x.bbdTone;
            for (auto& line : s.bbd) line.setParameters(float(x.bbdTime), float(x.bbdTone));
        }
        for (int c = 0; c < 2; ++c)
            for (int n = 0; n < count; ++n) {
                const float chipIn = sat(input[c][n] + s.bbdLast[c] * plain(x.bbdFeedback));
                s.bbdLast[c] = sat(s.bbd[c].process(chipIn, true));
                wet[c][n] = s.bbdLast[c];
            }
        blend(plain(x.bbdMix));
    }
    if (x.diffuseMix) {
        s.active |= 32;
        const float time = x.diffuseTime * (0.001f * s.sr);
        const float spread = plain(x.diffuseSpread);
        const float feedback = plain(x.diffuseFeedback);
        for (int n = 0; n < count; ++n) {
            const float a = s.diffuse[0].tap(time * 0.79f);
            const float b = s.diffuse[1].tap(time * (0.94f + 0.19f * spread));
            const float c = s.diffuse[2].tap(time * (1.08f + 0.29f * spread));
            const float d = s.diffuse[3].tap(time * (1.21f + 0.38f * spread));
            s.diffuse[0].push(sat(0.5f * left[n] + (a+b+c+d) * (0.5f * feedback)));
            s.diffuse[1].push(sat(0.5f * right[n] + (a-b+c-d) * (0.5f * feedback)));
            s.diffuse[2].push(sat(0.5f * left[n] + (a+b-c-d) * (0.5f * feedback)));
            s.diffuse[3].push(sat(0.5f * right[n] + (a-b-c+d) * (0.5f * feedback)));
            wet[0][n] = 0.5f * (a + c);
            wet[1][n] = 0.5f * (b + d);
        }
        blend(plain(x.diffuseMix));
    }
    if (x.greyMix) {
        s.active |= 4;
        s.greyUI.set("Time", x.greyTime * 0.001f);
        s.greyUI.set("Size", plain(x.greySize));
        s.greyUI.set("Diffusion", plain(x.greyDiffusion));
        s.greyUI.set("Damp", plain(x.greyDamp));
        s.greyUI.set("Feedback", plain(x.greyFeedback));
        s.grey.compute(count, input, wet);
        blend(plain(x.greyMix));
    }
}
