// SPDX-License-Identifier: GPL-3.0-only
#include "DistrhoPlugin.hpp"
#define CFSYNTHEX_DESKTOP
#include "ScintillaMPC.cpp"

START_NAMESPACE_DISTRHO

class CFSynthexVST3 final : public Plugin
{
public:
    CFSynthexVST3() : Plugin(parameterCount() + 2, SC_N_PRESETS + UserBank::Slots, 2), synth_(storage())
    {
        for (auto& target : ccTargets_) target.store(-1, std::memory_order_relaxed);
    }

protected:
    const char* getLabel() const override { return "CFSynthex"; }
    const char* getDescription() const override { return "Synthex-inspired synthesizer and four-track sequencer"; }
    const char* getMaker() const override { return "Synth Patch Vault"; }
    const char* getLicense() const override { return "GPL-3.0-only"; }
    uint32_t getVersion() const override { return d_version(1, 1, 4); }

    void initParameter(uint32_t index, Parameter& parameter) override
    {
        if (index >= parameterCount()) {
            const bool learn = index == parameterCount();
            parameter.name = learn ? "MIDI Learn" : "MIDI Clear";
            parameter.symbol = learn ? "midi_learn" : "midi_clear";
            parameter.hints = kParameterIsTrigger;
            parameter.ranges = {0, 0, 1};
            return;
        }
        const auto& p = synth_.param(index);
        parameter.name = p.name.c_str();
        parameter.symbol = p.id.c_str();
        parameter.unit = p.unit.c_str();
        if (p.automatable) parameter.hints |= kParameterIsAutomatable;
        if (p.transient) parameter.hints |= kParameterIsOutput;
        if (p.kind != mpc::Param::Kind::Float) parameter.hints |= kParameterIsInteger;
        if (p.kind == mpc::Param::Kind::Bool) parameter.hints |= kParameterIsBoolean;
        parameter.ranges = {p.def, p.min, p.max};
        if (p.kind == mpc::Param::Kind::Choice && !p.choices.empty()) {
            parameter.ranges.max = float(p.choices.size() - 1);
            parameter.enumValues.count = uint8_t(std::min<size_t>(p.choices.size(), 255));
            parameter.enumValues.restrictedMode = true;
            auto* values = new ParameterEnumerationValue[parameter.enumValues.count];
            for (uint32_t slot = 0; slot < parameter.enumValues.count; ++slot) {
                values[slot].value = float(slot);
                values[slot].label = p.choices[slot].c_str();
            }
            parameter.enumValues.values = values;
        }
        if (p.id == "vintage_age") {
            parameter.ranges = {0, 0, 50};
            parameter.unit = "yr";
        }
    }

    float getParameterValue(uint32_t index) const override
    {
        if (index >= parameterCount()) return 0;
        const auto& p = synth_.param(index);
        const float value = p.toPlain(synth_.hostParameterValue(index));
        return p.id == "vintage_age" ? value * 0.5f : value;
    }

    void setParameterValue(uint32_t index, float value) override
    {
        if (index == parameterCount() + 1) {
            if (value >= 0.5f) {
                for (auto& target : ccTargets_) target.store(-1, std::memory_order_relaxed);
                learnTarget_.store(-1);
            }
            return;
        }
        if (index == parameterCount()) {
            if (value >= 0.5f) learnTarget_.store(lastTouched_.load());
            return;
        }
        const auto& p = synth_.param(index);
        if (p.transient) return;
        if (p.automatable) lastTouched_.store(int(index));
        if (p.id == "vintage_age") value *= 2;
        synth_.setHostParameterValue(index, p.toNormalised(value));
    }

    void initProgramName(uint32_t index, String& name) override { name = synth_.programName(index); }
    void loadProgram(uint32_t index) override
    {
        synth_.setProgram(index);
        resetPending_.store(true, std::memory_order_release);
    }

    void initState(uint32_t index, State& state) override
    {
        state.key = index ? "midi_cc" : "project";
        state.label = index ? "MIDI Learn assignments" : "CFSynthex project";
        state.hints = kStateIsOnlyForDSP;
    }

    String getState(const char* key) const override
    {
        if (std::strcmp(key, "midi_cc") == 0) {
            std::string mapping;
            for (const auto& target : ccTargets_) {
                mapping += std::to_string(target.load(std::memory_order_relaxed));
                mapping += ',';
            }
            return String(mapping.c_str());
        }
        if (std::strcmp(key, "project") != 0) return String();
        const auto& bytes = synth_.internalSaveState();
        static constexpr char hex[] = "0123456789abcdef";
        std::string encoded(bytes.size() * 2, '0');
        for (size_t i = 0; i < bytes.size(); ++i) {
            encoded[2*i] = hex[bytes[i] >> 4];
            encoded[2*i+1] = hex[bytes[i] & 15];
        }
        return String(encoded.c_str());
    }

    void setState(const char* key, const char* value) override
    {
        if (!value) return;
        if (std::strcmp(key, "midi_cc") == 0) {
            std::array<int, 128> mapping{};
            for (int& target : mapping) {
                char* end = nullptr;
                const long index = std::strtol(value, &end, 10);
                if (value == end || *end != ',' || index < -1 || index >= int(parameterCount())) return;
                if (index >= 0 && !synth_.param(int(index)).automatable) return;
                target = int(index);
                value = end + 1;
            }
            if (*value) return;
            for (size_t cc = 0; cc < mapping.size(); ++cc) ccTargets_[cc].store(mapping[cc]);
            return;
        }
        if (std::strcmp(key, "project") != 0) return;
        const size_t count = std::strlen(value);
        if (count % 2 || count > 256 * 1024) return;
        const auto digit = [](char ch) {
            if (ch >= '0' && ch <= '9') return int(ch - '0');
            if (ch >= 'a' && ch <= 'f') return int(ch - 'a' + 10);
            return -1;
        };
        std::vector<uint8_t> bytes(count / 2);
        for (size_t i = 0; i < bytes.size(); ++i) {
            const int hi = digit(value[2*i]), lo = digit(value[2*i+1]);
            if (hi < 0 || lo < 0) return;
            bytes[i] = uint8_t(16 * hi + lo);
        }
        if (synth_.internalLoadState(bytes.data(), bytes.size()))
            resetPending_.store(true, std::memory_order_release);
    }

    void activate() override
    {
        synth_.prepare(44100, 512);
        synth_.reset();
        phase_ = 0;
        delay_ = {};
        pendingCount_ = 0;
        setLatency(uint32_t(std::ceil((SC_LIM_LOOK + 2) * getSampleRate() / 44100)));
    }

    void run(const float**, float** outputs, uint32_t frames, const MidiEvent* events, uint32_t eventCount) override
    {
        if (resetPending_.exchange(false, std::memory_order_acq_rel)) {
            synth_.reset();
            delay_ = {};
            pendingCount_ = 0;
        }
        const double ratio = 44100.0 / std::max(8000.0, getSampleRate());
        uint32_t event = 0;
        for (uint32_t start = 0; start < frames;) {
            const uint32_t count = std::min<uint32_t>(512, frames - start);
            const double end = phase_ + count * ratio;
            const int samples = int(end);
            int readyCount = 0;
            if (samples > 0) {
                for (int i = 0; i < pendingCount_; ++i) ready_[readyCount++] = pending_[i];
                pendingCount_ = 0;
            }
            while (event < eventCount && events[event].frame < start + count) {
                const auto& source = events[event++];
                if (source.size == 0 || source.size > 3) continue;
                mpc::MidiEvent midi{};
                midi.size = uint8_t(source.size);
                std::copy_n(source.data, source.size, midi.data);
                if (midi.isController() && midi.size == 3 && midi.controller() != 64 && midi.controller() < 120) {
                    auto& target = ccTargets_[midi.controller()];
                    const int armed = learnTarget_.exchange(-1);
                    if (armed >= 0) target.store(armed, std::memory_order_relaxed);
                    const int mapped = target.load(std::memory_order_relaxed);
                    if (mapped >= 0) synth_.setHostParameterValue(mapped, midi.controllerValue() / 127.0f);
                }
                midi.sampleOffset = int(phase_ + std::max<int>(0, int(source.frame) - int(start)) * ratio);
                if (midi.sampleOffset < samples) {
                    if (readyCount < int(ready_.size())) ready_[readyCount++] = midi;
                } else if (pendingCount_ < int(pending_.size())) {
                    midi.sampleOffset = 0;
                    pending_[pendingCount_++] = midi;
                }
            }
            if (samples > 0) {
                float* channels[] = {buffer_[0].data(), buffer_[1].data()};
                mpc::ProcessContext context{};
                context.outputs = channels;
                context.numOutputs = 2;
                context.numFrames = samples;
                context.midi = ready_.data();
                context.numMidiEvents = readyCount;
                synth_.process(context);
            }
            for (int ch = 0; ch < 2; ++ch) {
                const auto sample = [&](int index) {
                    return index < 0 ? delay_[ch][index + 2] : buffer_[ch][index];
                };
                for (uint32_t i = 0; i < count; ++i) {
                    const double position = phase_ + i * ratio;
                    const int right = int(position) - 1;
                    const float blend = float(position - int(position));
                    outputs[ch][start+i] = sample(right - 1) * (1 - blend) + sample(right) * blend;
                }
                const float second = sample(samples - 2);
                const float last = sample(samples - 1);
                delay_[ch] = {second, last};
            }
            phase_ = end - samples;
            start += count;
        }
    }

private:
    static uint32_t parameterCount()
    {
        static const uint32_t count = [] { ScintillaMPC prototype(""); return uint32_t(prototype.numParams()); }();
        return count;
    }
    static std::string storage()
    {
#ifdef _WIN32
        const char* parent = std::getenv("APPDATA");
#else
        const char* parent = std::getenv("HOME");
#endif
        return parent ? std::string(parent) + "/CFSynthex User" : std::string{};
    }
    mutable ScintillaMPC synth_;
    std::atomic<bool> resetPending_{false};
    std::array<std::atomic<int>, 128> ccTargets_{};
    std::atomic<int> learnTarget_{-1}, lastTouched_{-1};
    double phase_ = 0;
    std::array<std::array<float, 3072>, 2> buffer_{};
    std::array<std::array<float, 2>, 2> delay_{};
    std::array<mpc::MidiEvent, 2048> ready_{};
    std::array<mpc::MidiEvent, 2048> pending_{};
    int pendingCount_ = 0;
};

Plugin* createPlugin() { return new CFSynthexVST3(); }
END_NAMESPACE_DISTRHO
