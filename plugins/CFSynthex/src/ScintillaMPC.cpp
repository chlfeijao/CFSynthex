// SPDX-License-Identifier: GPL-3.0-only
// MPC MIDI -> Scintilla voices, chorus and reverb -> stereo output.
#include "mpc_plugin.h"
#include "dsp/smoother.h"
#include "fx/Effects.hpp"
#include "engine/sc_synth.h"
#include "Sequencer.hpp"
#include "UserBank.hpp"
#define _Static_assert static_assert
#include "engine/sc_presets.h"
#undef _Static_assert

#include <algorithm>
#include <array>

class ScintillaMPC final : public mpc::Plugin
{
public:
    explicit ScintillaMPC(std::string userFolder = defaultUserFolder())
        : Plugin(makeInfo()), userBank_(std::move(userFolder))
    {
        std::vector<std::string> names;
        for (unsigned i = 0; i < SC_N_PRESETS; ++i)
            names.emplace_back(sc_preset_name(i));

        for (int slot = 1; slot <= UserBank::Slots; ++slot) {
            char name[16];
            std::snprintf(name, sizeof name, "USER %03d", slot);
            names.emplace_back(name);
        }

        addParam(mpc::floatParam("volume", "Volume", 0, 100, 75, "%", 0));
        addParam(mpc::choiceParam("patch", "Timbre", names, 0));
        addParam(mpc::floatParam("cutoff", "Cutoff", -24, 24, 0, "st", 1));
        addParam(mpc::floatParam("resonance", "Resonance", -100, 100, 0, "%", 0));
        addParam(mpc::choiceParam("edit_scope", "Edit Layer", {"Both", "Upper", "Lower"}, 0));
        registerPanel(false);
        for (int i = FirstEdit; i < numParams(); ++i) {
            if (param(i).id == "seq_track") sequenceTrack_ = i;
            if (param(i).id == "seq_rest") sequenceRest_ = i;
            if (param(i).id == "seq_rate") sequenceRate_ = i;
        }
        set(sequenceTrack_, 1);
        auto lowerNames = names;
        lowerNames.insert(lowerNames.begin(), "Follow Upper");
        addParam(mpc::choiceParam("lower_patch", "Lower Timbre", lowerNames, 0));
        addParam(mpc::choiceParam("active_part", "Panel Layer", {"Upper", "Lower"}, 0));
        for (const auto* name : {"Chorus", "Scintilla Reverb", "TapeDelay2", "BBD Delay", "Greyhole",
                                 "Flanger", "ChowPhaser", "Diffuse Echo", "Space Mod"}) {
            const auto id = std::string("fx_gate_") + std::to_string(numParams() - FxStart);
            addParam(mpc::choiceParam(id.c_str(), name, {"Auto", "Off", "On"}, 0));
        }
        for (int note = 21; note <= 108; ++note) {
            const auto id = std::string("key_") + std::to_string(note);
            auto key = mpc::boolParam(id.c_str(), id.c_str(), false);
            key.automatable = false;
            key.transient = true;
            addParam(key);
        }
        partStart_ = numParams();
        registerPanel(true);
        for (auto& value : resolvedPanel_)
            value.store(-1.0f, std::memory_order_relaxed);
        seqPage_ = addParam(mpc::intParam("seq_events_page", "Event Page", 0, 7, 0));
        for (int i = 0; i < 16; ++i) {
            const auto id = "seq_event_" + std::to_string(i + 1);
            auto cell = mpc::intParam(id.c_str(), id.c_str(), -1, 128, -1);
            cell.transient = true;
            cell.automatable = false;
            addParam(cell);
        }
        auto active = mpc::intParam("seq_event_active", "Active Event", 0, 16, 0);
        active.transient = true;
        active.automatable = false;
        addParam(active);
        for (auto setting : {
                mpc::intParam("ui_home", "Home View", 0, 1, 0),
                mpc::intParam("ui_program", "Program View", 0, 2, 0),
                mpc::intParam("ui_bank", "Timbre Bank", 0, 20, 0),
                mpc::intParam("ui_fx", "Effect View", 0, 9, 0),
                mpc::intParam("ui_panel", "Panel View", 0, 3, 0),
                mpc::intParam("ui_pick_upper", "Browse Upper", 0, int(names.size()) - 1, 0),
                mpc::intParam("ui_pick_lower", "Browse Lower", 0, int(names.size()), 0),
                mpc::boolParam("ui_apply_upper", "Apply Upper", false),
                mpc::boolParam("ui_apply_lower", "Apply Lower", false)}) {
            setting.automatable = false;
            addParam(setting);
        }
        // Append the panel modes to preserve the original VST parameter indices.
        for (int layer = 0; layer < 2; ++layer) {
            for (int oscillator = 0; oscillator < 2; ++oscillator) {
                const auto id = std::string("o") + char('1' + oscillator) + "_panel_wave" +
                                (layer == 0 ? "_upper" : "_lower");
                const auto name = std::string("DCO ") + char('1' + oscillator) + " Panel Wave " +
                                  (layer == 0 ? "Upper" : "Lower");
                panelWave_[layer][oscillator] = addParam(mpc::choiceParam(
                    id.c_str(), name.c_str(), {"Patch", "Triangle", "Saw", "Square", "Pulse", "Cross PWM"}, 0));
            }
        }
        auto play = mpc::boolParam("seq_play", "Play Sequence", false);
        play.automatable = false;
        playSequence_ = addParam(play);
        for (int slot = 0; slot < FxKnobCount; ++slot) {
            const auto suffix = std::to_string(slot + 1);
            auto knob = mpc::floatParam(("fx_editor_knob_" + suffix).c_str(),
                                       ("FX Editor " + suffix).c_str(), 0, 1, 0);
            knob.automatable = false;
            fxKnob_[slot] = addParam(knob);
        }
        for (int effect = 0; effect < FxEnd - FxStart; ++effect)
            for (int slot = 0; slot < FxKnobCount && FxKnobIds[effect][slot]; ++slot)
                for (int index = FirstEdit; index < seqPage_; ++index)
                    if (param(index).id == FxKnobIds[effect][slot])
                        fxSources_[effect][slot] = index;
        const auto command = [this](const char* id, const char* name) {
            auto control = mpc::boolParam(id, name, false);
            control.automatable = false;
            return addParam(control);
        };
        const auto readout = [this](mpc::Param control) {
            control.transient = true;
            control.automatable = false;
            return addParam(control);
        };
        storeUser_ = command("user_store", "Store User");
        userSlot_ = addParam(mpc::intParam("user_slot", "User Destination", 0, UserBank::Slots - 1, 0));
        userStatus_ = readout(mpc::intParam("user_status", "User Storage", 0, UserBank::Occupied, 0));
        confirmUser_ = command("user_confirm", "Confirm User Overwrite");
        cancelUser_ = command("user_cancel", "Cancel User Overwrite");
        pendingUser_ = readout(mpc::boolParam("user_pending", "User Overwrite Pending", false));
        userName_ = readout(mpc::intParam("user_slot_name", "Saved User Name", 0, UserBank::Slots - 1, 0));
        vintage_ = addParam(mpc::boolParam("vintage", "Vintage", false));
        auto vintageAge = mpc::intParam("vintage_age", "Age", 0, 100, 0, "");
        vintageAge.integerStep = 10;
        vintageAge_ = addParam(vintageAge);
        clearTrack_ = command("seq_clear_track", "Clear Track");
        auto prevPage = mpc::boolParam("seq_page_prev", "Previous Event Page", false);
        prevPage.automatable = false;
        previousSequencePage_ = addParam(prevPage);
        auto nextPage = mpc::boolParam("seq_page_next", "Next Event Page", false);
        nextPage.automatable = false;
        nextSequencePage_ = addParam(nextPage);
        playIndicator_ = readout(mpc::boolParam("seq_playing", "Playing", false));
        timbreLcd_ = readout(mpc::intParam("home_timbre_name", "Selected Timbre", 0, int(names.size()) - 1, 0));
        followKeys_ = addParam(mpc::boolParam("seq_follow_keys", "Follow Keys", true));
        for (size_t i = 0; i < names.size(); ++i) {
            std::vector<float> values(numParams(), 0.0f);
            values[Volume] = 75;
            values[Patch] = static_cast<float>(i);
            values[seqPage_] = 0;
            values[sequenceTrack_] = 1;
            values[followKeys_] = 1;
            addProgram(names[i].c_str(), std::move(values));
        }
    }

    void prepare(double sampleRate, int) override
    {
        // The standalone MPC host runs at 44.1 kHz, the engine's native rate.
        volume_.setTime(8.0f, sampleRate);
        effects_.prepare(static_cast<int>(sampleRate));
    }

    void reset() override
    {
        effects_.reset();
        clearKeys();
        for (int index = seqPage_ + 18; index < panelWave_[0][0]; ++index)
            setNormalised(index, 0);
        lastHome_ = lastProgram_ = 0;
        patchIndex_ = -1;
        bend_ = 0;
        sustain_ = false;
        volume_.snap(get(Volume) * 0.01f);
        updatePatch();
        seqConsumed_.fill(false);
        sequencer_.baseline(S);
        lastPlaySequence_ = false;
        if (getBool(playSequence_)) {
            setNormalised(playSequence_, 0);
            notifyHostParameterChanged(playSequence_);
        }
        syncPlayIndicator(false);
        setNormalised(clearTrack_, 0);
        setNormalised(previousSequencePage_, 0);
        setNormalised(nextSequencePage_, 0);
        setNormalised(storeUser_, 0);
        setNormalised(confirmUser_, 0);
        setNormalised(cancelUser_, 0);
        setNormalised(pendingUser_, 0);
        pendingSlot_ = -1;
        activeFxEditor_ = 0;
    }

    void saveExtraState(std::vector<uint8_t>& out) override { sequencer_.save(out); }
    void loadExtraState(const uint8_t* data, size_t size) override { sequencer_.load(data, size); }

    float hostParameterValue(int index) const override
    {
        const float raw = getNormalised(index);
        if (raw == 0 && index < int(resolvedPanel_.size())) {
            const float resolved = resolvedPanel_[index].load(std::memory_order_relaxed);
            if (resolved >= 0) return resolved;
        }
        return raw;
    }

    void setHostParameterValue(int index, float value) override
    {
        if ((index == Patch || index == LowerPatch) &&
            param(index).toPlain(value) != get(index))
            clearPatchEdits(index == LowerPatch);
        if (index == vintageAge_) {
            set(index, param(index).toPlain(value));
            return;
        }
        const bool panelDial = (index >= FirstEdit && index < sequenceRate_) ||
                               (index >= partStart_ && index < seqPage_);
        if (panelDial && ranges_[index].unit && value < EditStart)
            value = EditStart;
        setNormalised(index, value);
    }

    bool formatValue(int index, float plain, std::string& out) override
    {
        if (index == timbreLcd_) {
            const int program = int(plain);
            if (program < int(SC_N_PRESETS)) {
                out = sc_preset_name(static_cast<unsigned>(program));
            } else {
                const int slot = program - int(SC_N_PRESETS);
                const int source = userBank_.source(slot);
                out = source >= 0 ? sc_preset_name(static_cast<unsigned>(source)) : programName(program);
            }
            return true;
        }
        if (index == userSlot_) {
            char slot[16];
            std::snprintf(slot, sizeof slot, "%03d", int(plain) + 1);
            out = slot;
            return true;
        }
        if (index == userName_) {
            const int source = userBank_.source(int(plain));
            out = source >= 0 ? sc_preset_name(static_cast<unsigned>(source)) : "Posição vazia";
            return true;
        }
        if (index == userStatus_) {
            const char* messages[] = {"Ready", "Storage unavailable or busy", "Saved", "Saving", "Confirm overwrite"};
            out = messages[int(plain)];
            return true;
        }
        if (index == vintageAge_) {
            out = std::to_string(int(plain) / 2) + " yr";
            return true;
        }
        if (index > seqPage_ && index <= seqPage_ + 16) {
            const int note = int(plain);
            if (note < 0) out = "—";
            else if (note == 128) out = "Rest";
            else {
                const char* names[] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
                out = std::string(names[note % 12]) + std::to_string(note / 12 - 1);
            }
            return true;
        }
        if (index == seqPage_) {
            out = std::to_string(int(plain) + 1);
            return true;
        }
        if (index >= fxKnob_[0] && index <= fxKnob_[FxKnobCount - 1]) {
            const int effect = getInt(seqPage_ + 21);
            const int base = effect ? fxSources_[effect - 1][index - fxKnob_[0]] : 0;
            if (!base) return false;
            const auto& range = ranges_[base];
            char text[32];
            std::snprintf(text, sizeof(text), "%.*f%s", range.decimals,
                          static_cast<double>(panelValue(range, EditStart + plain * (1.0f - EditStart))),
                          range.unit);
            out = text;
            return true;
        }
        if (index < FirstEdit || param(index).kind != mpc::Param::Kind::Float)
            return false;
        const auto& range = ranges_[index];
        if (plain < EditStart) {
            out = "Patch";
        } else {
            char text[32];
            std::snprintf(text, sizeof(text), "%.*f%s", range.decimals,
                          static_cast<double>(panelValue(range, plain)), range.unit);
            out = text;
        }
        return true;
    }

    void process(mpc::ProcessContext& ctx) override
    {
        updateBrowser();
        const bool pageChanged = readFxEditor();
        updatePatch();
        syncFxEditor(pageChanged);
        updateUserStorage();
        if (publishReadout(timbreLcd_, getInt(Patch))) requestDisplayUpdate();
        volume_.setTarget(get(Volume) * 0.01f);
        const bool playRequested = getBool(playSequence_);
        if (playRequested != lastPlaySequence_) {
            if (playRequested) sequencer_.playFromBeginning(synth_);
            else sequencer_.haltPlayback(synth_);
        }
        S.followKeys = getBool(followKeys_);
        sequencer_.control(S, synth_);
        if (!S.realtime && S.rest) {
            publishReadout(sequenceRest_, 0);
            S.rest = 0;
            sequencer_.rearmStepRest();
        }
        if (getInt(clearTrack_)) {
            sequencer_.clearTrack(S.track, synth_);
            publishReadout(clearTrack_, 0);
        }
        auto renderSpan = [this, &ctx](int from, int to) { render(ctx, from, to); };

        int pos = 0;
        for (int i = 0; i < ctx.numMidiEvents; ++i) {
            const auto& event = ctx.midi[i];
            const int offset = mpc::clamp(event.sampleOffset, pos, ctx.numFrames);
            sequencer_.process(S, synth_, pos, offset, renderSpan);
            handleMidi(event);
            pos = offset;
        }
        sequencer_.process(S, synth_, pos, ctx.numFrames, renderSpan);
        lastPlaySequence_ = sequencer_.running();
        if (playRequested != lastPlaySequence_ && getBool(playSequence_) == playRequested) {
            setNormalised(playSequence_, lastPlaySequence_ ? 1.0f : 0.0f);
            notifyHostParameterChanged(playSequence_);
        }
        syncPlayIndicator(lastPlaySequence_);
        updateSequenceDisplay();
    }

private:
    enum { Volume, Patch, Cutoff, Resonance, EditScope, FirstEdit,
        PanelEnd = FirstEdit
#define CF_NUM(...) + 1
#define CF_TIME(...) + 1
#define CF_INT(...) + 1
#define CF_ENUM(...) + 1
#include "panel.inc"
#undef CF_NUM
#undef CF_TIME
#undef CF_INT
#undef CF_ENUM
    };
    enum { LowerPatch = PanelEnd, PanelLayer, FxStart, FxEnd = FxStart + 9, KeysStart = FxEnd };
    static constexpr int FxKnobCount = 8;
    static constexpr const char* FxKnobIds[FxEnd - FxStart][FxKnobCount] = {
#define FX_KNOBS(...) {__VA_ARGS__},
#include "effect_knobs.inc"
#undef FX_KNOBS
    };

    bool readFxEditor()
    {
        const int effect = getInt(seqPage_ + 21);
        const int layer = getInt(PanelLayer);
        const bool changed = effect != activeFxEditor_ || layer != fxEditorLayer_ ||
                             getInt(Patch) != patchIndex_ || getInt(LowerPatch) != lowerIndex_;
        activeFxEditor_ = effect;
        fxEditorLayer_ = layer;
        if (effect == 0) return changed;
        for (int slot = 0; slot < FxKnobCount; ++slot) {
            const int base = fxSources_[effect - 1][slot];
            if (!base) continue;
            const int part = partIndices_[base - FirstEdit][layer];
            const int target = part ? part : base;
            const float value = getNormalised(fxKnob_[slot]);
            if (!changed && value != fxPresented_[slot])
                setNormalised(target, EditStart + value * (1.0f - EditStart));
        }
        return changed;
    }

    void syncFxEditor(bool pageChanged)
    {
        if (activeFxEditor_ == 0) return;
        bool updated = pageChanged;
        for (int slot = 0; slot < FxKnobCount; ++slot) {
            const int base = fxSources_[activeFxEditor_ - 1][slot];
            if (!base) continue;
            const int part = partIndices_[base - FirstEdit][fxEditorLayer_];
            const int target = part ? part : base;
            const float actual = fxEffective_[target];
            if (pageChanged || actual != fxDisplayed_[slot]) {
                fxDisplayed_[slot] = actual;
                fxPresented_[slot] = actual;
                setNormalised(fxKnob_[slot], actual);
                notifyHostParameterChanged(fxKnob_[slot]);
                updated = true;
            } else {
                fxPresented_[slot] = getNormalised(fxKnob_[slot]);
            }
        }
        if (updated) requestDisplayUpdate();
    }

    static bool layerField(const char* field)
    {
        return std::strncmp(field, "L.", 2) == 0 || std::strncmp(field, "C.", 2) == 0 ||
               std::strcmp(field, "releaseOverride[layer]") == 0;
    }

    static constexpr float EditStart = 0.01f;
    struct Range { float min, max; const char* unit; int decimals; bool time; };

    static float panelValue(const Range& range, float raw)
    {
        const float ratio = mpc::clamp((raw - EditStart) / (1 - EditStart), 0.0f, 1.0f);
        if (range.time) {
            // Floor the logarithmic curve at 1 ms, preserving an exact zero where allowed.
            const float floor = std::max(1.0f, range.min);
            if (range.min == 0 && ratio == 0)
                return 0;
            return floor * std::pow(range.max / floor, ratio);
        }
        return range.min + (range.max - range.min) * ratio;
    }

    void registerPanel(bool parts)
    {
        int slot = 0;
        auto add = [&](mpc::Param parameter, Range range, const char* field) {
            if (!parts) {
                isChorus_[slot] = std::strncmp(field, "C.", 2) == 0;
                const int index = addParam(parameter);
                ranges_[index] = range;
            } else if (layerField(field)) {
                for (int layer = 0; layer < 2; ++layer) {
                    auto copy = parameter;
                    copy.id += layer == 0 ? "_upper" : "_lower";
                    copy.name += layer == 0 ? " Upper" : " Lower";
                    const int index = addParam(copy);
                    partIndices_[slot][layer] = index;
                    ranges_[index] = range;
                }
            }
            ++slot;
        };
        auto addRange = [&](const char* id, const char* name, Range range, const char* field) {
            add(mpc::floatParam(id, name, 0, 1, 0), range, field);
        };
        auto addEnum = [&](const char* id, const char* name, std::string list, const char* field) {
            std::vector<std::string> labels{"Patch"};
            size_t first = 0;
            while (true) {
                const auto next = list.find('|', first);
                labels.emplace_back(list.substr(first, next - first));
                if (next == std::string::npos)
                    break;
                first = next + 1;
            }
            add(mpc::choiceParam(id, name, labels, 0), {}, field);
        };
#define CF_NUM(group, id, name, field, lo, hi, scale, unit, decimals) addRange(id, name, {lo, hi, unit, decimals, false}, #field);
#define CF_TIME(group, id, name, field, lo, hi) addRange(id, name, {lo, hi, "ms", 0, true}, #field);
#define CF_INT(group, id, name, field, lo, hi, unit) addRange(id, name, {lo, hi, unit, 0, false}, #field);
#define CF_ENUM(group, id, name, field, lo, labels) addEnum(id, name, labels, #field);
#include "panel.inc"
#undef CF_NUM
#undef CF_TIME
#undef CF_INT
#undef CF_ENUM
    }

    void applyPanel(sc_patch_t& P, sc_perf_t& F, int scope)
    {
        for (int layer = 0; layer < 2; ++layer) {
            auto& L = P.layer[layer];
            auto& C = chorus_[layer];
            int i = 0;
            auto value = [&](float limit) {
                const int part = partIndices_[i][layer];
                const float legacy = edits_[i + FirstEdit];
                if (part != 0) {
                    if (edits_[part] >= limit) return edits_[part];
                    if (!isChorus_[i] && scope != 0 && scope != layer + 1) return 0.0f;
                } else if (layer != 0) {
                    return 0.0f;
                }
                return legacy;
            };
#define CF_NUM(group, id, name, field, lo, hi, scale, unit, decimals) \
    if (float v = value(EditStart); v >= EditStart) field = std::lround(panelValue(ranges_[i + FirstEdit], v) * scale * 65536.0f); \
    ++i;
#define CF_TIME(group, id, name, field, lo, hi) CF_NUM(group, id, name, field, lo, hi, 0.001f, "ms", 0)
#define CF_INT(group, id, name, field, lo, hi, unit) \
    if (float v = value(EditStart); v >= EditStart) field = std::lround(panelValue(ranges_[i + FirstEdit], v)); \
    ++i;
#define CF_ENUM(group, id, name, field, lo, labels) \
    if (float v = value(1); v >= 1) field = static_cast<int>(v) - 1 + lo; \
    ++i;
#include "panel.inc"
#undef CF_NUM
#undef CF_TIME
#undef CF_INT
#undef CF_ENUM
        }
    }

    static void applyWave(int mode, int8_t& wave, int32_t& width, int32_t& cross,
                          int32_t& lfo1, int32_t& lfo2)
    {
        switch (mode) {
        case 1: wave = SC_WAVE_TRI; break;
        case 2: wave = SC_WAVE_SAW; break;
        case 3:
            wave = SC_WAVE_SQR;
            width = SC_Q16(0.5);
            cross = lfo1 = lfo2 = 0;
            break;
        case 4:
            wave = SC_WAVE_SQR;
            cross = 0;
            break;
        case 5:
            wave = SC_WAVE_SQR;
            if (cross == 0) cross = SC_Q16(0.5);
            break;
        }
    }

    void cachePanelValues(sc_patch_t& P, sc_perf_t& F)
    {
        const auto publish = [this](int index, float value) {
            resolvedPanel_[index].store(mpc::clamp(value, 0.0f, 1.0f), std::memory_order_relaxed);
        };
        const int selectedLayer = getInt(PanelLayer);
        for (int layer = 0; layer < 2; ++layer) {
            const auto& L = P.layer[layer];
            const auto& C = chorus_[layer];
            int base = FirstEdit;
            const auto record = [&](double plain, bool choice) {
                if (base >= sequenceRate_) return;
                const int part = partIndices_[base - FirstEdit][layer];
                if (!part && layer != 0) return;
                const auto& range = ranges_[base];
                float raw;
                if (choice) {
                    raw = param(base).toNormalised(float(plain));
                } else {
                    float ratio = float((plain - range.min) / (range.max - range.min));
                    if (range.time) {
                        const float floor = std::max(1.0f, range.min);
                        ratio = std::log(std::max(floor, float(plain)) / floor) / std::log(range.max / floor);
                    }
                    ratio = mpc::clamp(ratio, 0.0f, 1.0f);
                    raw = EditStart + ratio * (1 - EditStart);
                    fxEffective_[part ? part : base] = ratio;
                }
                if (part) publish(part, raw);
                if (!part || layer == selectedLayer) publish(base, raw);
            };
#define CF_NUM(group, id, name, field, lo, hi, scale, unit, decimals) record(field / (65536.0 * scale), false); ++base;
#define CF_INT(group, id, name, field, lo, hi, unit) record(field, false); ++base;
#define CF_TIME(group, id, name, field, lo, hi) CF_NUM(group, id, name, field, lo, hi, 0.001f, "ms", 0)
#define CF_ENUM(group, id, name, field, lo, labels) record((int(field) < lo && base < sequenceRate_) ? 2 : int(field) - lo + 1, true); ++base;
#include "panel.inc"
#undef CF_NUM
#undef CF_INT
#undef CF_TIME
#undef CF_ENUM
            const auto waveform = [](int wave, int cross, int pwm) {
                if (wave == SC_WAVE_TRI) return 1;
                if (wave == SC_WAVE_SAW) return 2;
                if (wave == SC_WAVE_SQR)
                    return cross != 0 ? 5 : pwm == SC_Q16(0.5) ? 3 : 4;
                return 0;
            };
            publish(panelWave_[layer][0], param(panelWave_[layer][0]).toNormalised(waveform(L.o1_wave, L.cross2, L.o1_pwm)));
            publish(panelWave_[layer][1], param(panelWave_[layer][1]).toNormalised(waveform(L.o2_wave, L.cross, L.o2_pwm)));
        }
        const int enabled[] = {chorus_[selectedLayer].on, P.fx.reverb.on, X.tapeMix, X.bbdMix,
                               X.greyMix, X.flangeMix, X.phaserMix, X.diffuseMix, X.spaceMix};
        for (int effect = 0; effect < FxEnd - FxStart; ++effect)
            publish(FxStart + effect, enabled[effect] ? 1.0f : 0.5f);
    }

    void gateEffects(sc_patch_t& patch)
    {
        const auto gate = [this](int slot, int& mix, int fallback) {
            if (edits_[FxStart + slot] == 1) mix = 0;
            if (edits_[FxStart + slot] == 2 && mix == 0) mix = fallback;
        };
        auto switched = [this](int slot, int8_t current) {
            int setting = int(edits_[FxStart + slot]);
            return setting == 0 ? current : int8_t(setting == 2);
        };
        for (auto& c : chorus_) c.on = switched(0, c.on);
        patch.fx.reverb.on = switched(1, patch.fx.reverb.on);
        gate(2, X.tapeMix, 22938);
        gate(3, X.bbdMix, 22938);
        gate(4, X.greyMix, 22938);
        gate(5, X.flangeMix, 32768);
        gate(6, X.phaserMix, 32768);
        gate(7, X.diffuseMix, 22938);
        gate(8, X.spaceMix, 32768);
    }

    static constexpr int Chunk = 256;

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo i;
        i.name = "CFSynthex";
        i.vendor = "Synth Patch Vault";
        i.uniqueId = MPC_FOURCC('S', 'w', 'k', '6');
        i.version = 1140;
        i.isInstrument = true;
        i.numInputs = 0;
        i.latencySamples = SC_LIM_LOOK;
        return i;
    }

    void updateBrowser()
    {
        const int home = seqPage_ + 18;
        const int program = home + 1;
        const int upperPick = home + 5;
        const int lowerPick = home + 6;
        const int applyUpper = home + 7;
        const int applyLower = home + 8;
        const int currentHome = getInt(home);
        const int currentProgram = getInt(program);
        if ((currentHome != lastHome_ && currentHome == 1) ||
            (currentProgram != lastProgram_ && currentProgram == 1))
            set(upperPick, get(Patch));
        if (currentProgram != lastProgram_ && currentProgram == 2)
            set(lowerPick, get(LowerPatch));
        lastHome_ = currentHome;
        lastProgram_ = currentProgram;
        if (getInt(applyUpper) != 0) {
            setHostParameterValue(Patch, getNormalised(upperPick));
            setNormalised(applyUpper, 0);
            setNormalised(home, 0);
            setNormalised(program, 0);
            lastHome_ = lastProgram_ = 0;
        }
        if (getInt(applyLower) != 0) {
            setHostParameterValue(LowerPatch, getNormalised(lowerPick));
            setNormalised(applyLower, 0);
            setNormalised(program, 0);
            lastProgram_ = 0;
        }
    }

    void clearPatchEdits(bool lower)
    {
        const bool followsUpper = !lower && getInt(LowerPatch) == 0;
        const int untouchedLayer = lower ? 0 : 1;
        const int scope = getInt(EditScope);
        for (size_t slot = 0; slot < partIndices_.size(); ++slot) {
            const auto& parts = partIndices_[slot];
            if (!parts[0]) continue;
            const int legacyIndex = FirstEdit + static_cast<int>(slot);
            const float shared = getNormalised(legacyIndex);
            const bool affectsUntouched = isChorus_[slot] || scope == 0 || scope == untouchedLayer + 1;
            if (!followsUpper && shared > 0 && affectsUntouched && getNormalised(parts[untouchedLayer]) == 0)
                setNormalised(parts[untouchedLayer], shared);
            setNormalised(legacyIndex, 0);
        }
        if (!lower) {
            for (int index = FirstEdit; index < sequenceRate_; ++index)
                setNormalised(index, 0);
            for (int index = FxStart; index < FxEnd; ++index)
                setNormalised(index, 0);
            set(Cutoff, 0);
            set(Resonance, 0);
        }
        for (int layer = 0; layer < 2; ++layer) {
            if (layer != int(lower) && !followsUpper) continue;
            for (const auto& parts : partIndices_)
                if (parts[layer]) setNormalised(parts[layer], 0);
            for (int oscillator = 0; oscillator < 2; ++oscillator)
                setNormalised(panelWave_[layer][oscillator], 0);
        }
    }

    static std::string defaultUserFolder()
    {
        const auto& folder = mpc::pluginFolder();
        return folder.empty() ? std::string{} : folder + "/CFSynthex User";
    }

    void updateUserStorage()
    {
        int completedSlot = -1;
        const auto result = userBank_.takeResult(completedSlot);
        if (result != UserBank::Ready) {
            set(userStatus_, result);
            if (result == UserBank::Saved) {
                const int program = int(SC_N_PRESETS) + completedSlot;
                if (getInt(Patch) == program) {
                    patchIndex_ = -1;
                    notifyHostParameterChanged(timbreLcd_);
                    requestDisplayUpdate();
                }
                if (getInt(LowerPatch) == program + 1) patchIndex_ = -1;
            }
            if (result == UserBank::Occupied) {
                pendingSlot_ = completedSlot;
                setNormalised(pendingUser_, 1);
            }
        }
        const int slot = getInt(userSlot_);
        set(userName_, slot);
        if (getBool(cancelUser_) || (pendingSlot_ >= 0 && pendingSlot_ != slot)) {
            pendingSlot_ = -1;
            setNormalised(pendingUser_, 0);
            setNormalised(cancelUser_, 0);
        }
        if (getBool(storeUser_)) {
            setNormalised(storeUser_, 0);
            pendingSound_.patch = synth_.patch;
            pendingSound_.chorus = chorus_;
            pendingSound_.effects = X;
            const int selected = getInt(Patch);
            const int source = selected < int(SC_N_PRESETS)
                ? selected : userBank_.source(selected - int(SC_N_PRESETS));
            pendingSound_.source = std::max(source, 0);
            pendingSound_.balance = balance;
            pendingSound_.tune = tune;
            pendingSound_.fineTune = fineTune;
            if (userBank_.source(slot) >= 0) {
                pendingSlot_ = slot;
                setNormalised(pendingUser_, 1);
                set(userStatus_, UserBank::Occupied);
            } else {
                set(userStatus_, userBank_.request(slot, pendingSound_, false) ? UserBank::Busy : UserBank::Unavailable);
            }
        }
        if (getBool(confirmUser_)) {
            setNormalised(confirmUser_, 0);
            if (pendingSlot_ == slot) {
                set(userStatus_, userBank_.request(slot, pendingSound_, true) ? UserBank::Busy : UserBank::Unavailable);
                pendingSlot_ = -1;
                setNormalised(pendingUser_, 0);
            }
        }
    }

    const UserBank::Sound* storedSound(int program) const
    {
        if (program < int(SC_N_PRESETS)) return nullptr;
        const int slot = program - int(SC_N_PRESETS);
        return userBank_.source(slot) < 0 ? nullptr : &userBank_.sound(slot);
    }

    void updatePatch()
    {
        const int index = getInt(Patch);
        const float cutoff = get(Cutoff);
        const float resonance = get(Resonance);
        const int lower = getInt(LowerPatch);
        const bool changed = index != patchIndex_ || lower != lowerIndex_;
        const int scope = getInt(EditScope);
        const int previousPanelLayer = presentedLayer_;
        bool edited = scope != scope_ || getInt(PanelLayer) != previousPanelLayer;
        for (int i = FirstEdit; i < seqPage_; ++i) {
            if ((i >= KeysStart && i < partStart_) || i == PanelLayer)
                continue;
            const float value = get(i);
            edited |= edits_[i] != value;
            edits_[i] = value;
        }
        for (int layer = 0; layer < 2; ++layer) {
            for (int oscillator = 0; oscillator < 2; ++oscillator) {
                const int value = getInt(panelWave_[layer][oscillator]);
                edited |= value != lastPanelWave_[layer][oscillator];
                lastPanelWave_[layer][oscillator] = value;
            }
        }
        const int age = getInt(vintage_) ? int(get(vintageAge_) * (65536.0f / 100)) : 0;
        edited |= age != vintageAmount_;
        vintageAmount_ = age;
        if (!changed && !edited && cutoff == cutoff_ && resonance == resonance_)
            return;

        const auto* upperUser = storedSound(index);
        if (changed) {
            if (upperUser) {
                factory_ = upperUser->patch;
                factoryChorus_ = upperUser->chorus;
            } else {
                sc_preset_load(index < int(SC_N_PRESETS) ? static_cast<unsigned>(index) : 0u, &factory_);
                factoryChorus_[0] = factoryChorus_[1] = factory_.fx.chorus;
            }
            if (lower > 0) {
                if (const auto* lowerUser = storedSound(lower - 1)) {
                    factory_.layer[1] = lowerUser->patch.layer[0];
                    factoryChorus_[1] = lowerUser->chorus[0];
                } else if (lower <= int(SC_N_PRESETS)) {
                    sc_patch_t lowerFactory;
                    sc_preset_load(static_cast<unsigned>(lower - 1), &lowerFactory);
                    factory_.layer[1] = lowerFactory.layer[0];
                    factoryChorus_[1] = lowerFactory.fx.chorus;
                }
            }
        }
        sc_patch_t patch = factory_;
        chorus_ = factoryChorus_;
        sc_perf_t perf;
        sc_perf_default(&perf);
        X = upperUser ? upperUser->effects : EffectSettings{};
        S = Sequencer::Config{};
        balance = upperUser ? upperUser->balance : 0;
        tune = upperUser ? upperUser->tune : 0;
        fineTune = upperUser ? upperUser->fineTune : 0;
        releaseOverride.fill(-1);
        const bool previouslyHeld = holdEnabled;
        holdEnabled = false;
        applyPanel(patch, perf, scope);
        gateEffects(patch);
        for (int i = 0; i < 2; ++i) {
            auto& layer = patch.layer[i];
            applyWave(lastPanelWave_[i][0], layer.o1_wave, layer.o1_pwm, layer.cross2,
                      layer.mm[SC_MM_L1_PW1], layer.mm[SC_MM_L2_PW1]);
            applyWave(lastPanelWave_[i][1], layer.o2_wave, layer.o2_pwm, layer.cross,
                      layer.mm[SC_MM_L1_PW2], layer.mm[SC_MM_L2_PW2]);
            if (releaseOverride[i] == 0) {
                layer.env_f.r = SC_Q16(0.01);
                layer.env_a.r = SC_Q16(0.01);
            }
            if (cutoff != 0)
                layer.cutoff = mpc::clamp(layer.cutoff + static_cast<int32_t>(cutoff * (65536.0f / 96)), 0, 65536);
            if (resonance != 0)
                layer.reso = mpc::clamp(layer.reso + static_cast<int32_t>(resonance * (65536.0f / 100)), 0, 65536);
        }
        cachePanelValues(patch, perf);
        const auto& prev = synth_.patch;
        if (changed || patch.voice_mode != prev.voice_mode || patch.split != prev.split ||
            patch.polyphony != prev.polyphony || patch.layer[0].key_assign != prev.layer[0].key_assign ||
            patch.layer[1].key_assign != prev.layer[1].key_assign) {
            sequencer_.haltPlayback(synth_);
            sc_init(&synth_, &patch);
            deferred_.fill(false);
        } else {
            synth_.patch = patch;
        }
        synth_.perf = perf;
        synth_.part_chorus[0] = chorus_[0];
        synth_.part_chorus[1] = chorus_[1];
        synth_.balance = balance;
        sc_pitch_bend(&synth_, bend_ + tune + fineTune / 100);
        sc_reprep(&synth_);
        sc_set_vintage(&synth_, vintageAmount_);
        if (previouslyHeld && !holdEnabled && !sustain_)
            releaseDeferred();
        scope_ = scope;
        presentedLayer_ = getInt(PanelLayer);
        if (changed || previousPanelLayer != presentedLayer_)
            requestDisplayUpdate();
        patchIndex_ = index;
        lowerIndex_ = lower;
        cutoff_ = cutoff;
        resonance_ = resonance;
    }

    void syncPlayIndicator(bool playing)
    {
        if (getBool(playIndicator_) == playing) return;
        setNormalised(playIndicator_, playing ? 1.0f : 0.0f);
        notifyHostParameterChanged(playIndicator_);
        requestDisplayUpdate();
    }

    bool publishReadout(int index, int value)
    {
        if (getInt(index) == value) return false;
        set(index, value);
        notifyHostParameterChanged(index);
        return true;
    }

    void updateSequenceDisplay()
    {
        const bool previous = getBool(previousSequencePage_);
        const bool next = getBool(nextSequencePage_);
        int page = getInt(seqPage_);
        if (previous || next) {
            page += int(next) - int(previous);
            if (previous) publishReadout(previousSequencePage_, 0);
            if (next) publishReadout(nextSequencePage_, 0);
        }
        const int count = sequencer_.visibleEventCount(S.track);
        if (!previous && !next && displayTrack_ == S.track && sequencer_.recording() &&
            count > displayEventCount_ && count > 1 && (count - 1) / 16 != (displayEventCount_ - 1) / 16)
            page = (count - 1) / 16;
        displayTrack_ = S.track;
        displayEventCount_ = count;

        page = mpc::clamp(page, 0, int(param(seqPage_).max));
        bool updated = publishReadout(seqPage_, page);
        updated |= page != displayedEventPage_ || previous || next;
        displayedEventPage_ = page;
        const int first = page * 16;
        for (int i = 0; i < 16; ++i)
            updated |= publishReadout(seqPage_ + 1 + i, sequencer_.eventNote(S.track, first + i));

        const int relative = sequencer_.activeEvent(S.track) - first;
        updated |= publishReadout(seqPage_ + 17, relative >= 0 && relative < 16 ? relative + 1 : 0);
        if (updated) requestDisplayUpdate();
    }

    void clearKeys()
    {
        for (int i = 0; i < 88; ++i)
            setNormalised(KeysStart + i, 0);
    }

    void handleMidi(const mpc::MidiEvent& event)
    {
        const auto note = event.note();
        if (note >= 21 && note <= 108 && (event.isNoteOn() || event.isNoteOff()))
            setNormalised(KeysStart + note - 21, event.isNoteOn() ? 1.0f : 0.0f);
        if (event.isNoteOn() && note < 128) {
            seqConsumed_[note] = sequencer_.keyDown(S, note, event.velocity());
            if (seqConsumed_[note]) return;
            deferred_[note] = false;
            sc_note_on(&synth_, note, event.velocity() * 65536 / 127);
        } else if (event.isNoteOff() && note < 128) {
            sequencer_.keyUp(note);
            if (seqConsumed_[note]) {
                seqConsumed_[note] = false;
                return;
            }
            if (sustain_ || holdEnabled)
                deferred_[note] = true;
            else
                sc_note_off(&synth_, note);
        } else if (event.isPitchBend()) {
            bend_ = event.pitchBend() * 16;  // +/- 2 semitones, Q16.
            sc_pitch_bend(&synth_, bend_ + tune + fineTune / 100);
        } else if (event.isController() && event.controller() == 120) {
            // All Sound Off must also clear the limiter and effects tails.
            clearKeys();
            effects_.reset();
            sequencer_.haltPlayback(synth_);
            const sc_patch_t patch = synth_.patch;
            const auto perf = synth_.perf;
            sc_init(&synth_, &patch);
            synth_.perf = perf;
            synth_.part_chorus[0] = chorus_[0];
            synth_.part_chorus[1] = chorus_[1];
            synth_.balance = balance;
            sc_reprep(&synth_);
            sc_set_vintage(&synth_, vintageAmount_);
            sc_pitch_bend(&synth_, bend_ + tune + fineTune / 100);
            sustain_ = false;
            deferred_.fill(false);
        } else if (event.isAllNotesOff()) {
            clearKeys();
            sequencer_.haltPlayback(synth_);
            sustain_ = false;
            deferred_.fill(false);
            sc_all_off(&synth_);
        } else if (event.isController() && event.controller() == 64) {
            sustain_ = event.controllerValue() >= 64;
            if (!sustain_ && !holdEnabled)
                releaseDeferred();
        }
    }

    void releaseDeferred()
    {
        for (int note = 0; note < 128; ++note) {
            if (deferred_[note]) {
                sc_note_off(&synth_, note);
                deferred_[note] = false;
            }
        }
    }

    static float outputSample(float sample)
    {
        if (!std::isfinite(sample) || std::abs(sample) < 1.0e-26f)
            return 0;
        return mpc::clamp(sample, -1.0f, 1.0f);
    }

    void render(mpc::ProcessContext& ctx, int from, int to)
    {
        while (from < to) {
            const int count = std::min(Chunk, to - from);
            std::fill_n(samples_.data(), 2 * count, 0);
            sc_render(&synth_, samples_.data(), static_cast<uint32_t>(count));
            for (int i = 0; i < count; ++i) {
                left_[i] = samples_[2 * i] / 32768.0f;
                right_[i] = samples_[2 * i + 1] / 32768.0f;
            }
            effects_.process(X, left_.data(), right_.data(), count);
            for (int i = 0; i < count; ++i) {
                const auto gain = volume_.process();
                ctx.outputs[0][from + i] = outputSample(left_[i] * gain);
                if (ctx.numOutputs > 1)
                    ctx.outputs[1][from + i] = outputSample(right_[i] * gain);
            }
            from += count;
        }
    }

    std::array<bool, 128> seqConsumed_{};
    Sequencer sequencer_;
    Sequencer::Config S;
    Effects effects_;
    EffectSettings X;
    std::array<float, Chunk> left_{}, right_{};
    sc_synth_t synth_{};
    sc_patch_t factory_{};
    std::array<int32_t, 2 * Chunk> samples_{};
    std::array<bool, 128> deferred_{};
    mpc::dsp::Smoother volume_;
    static constexpr int MaxParameters = KeysStart + 88 + 2 * (PanelEnd - FirstEdit);
    std::array<Range, MaxParameters> ranges_{};
    std::array<std::atomic<float>, MaxParameters + 64> resolvedPanel_{};
    std::array<float, MaxParameters> fxEffective_{};
    int fxKnob_[FxKnobCount]{};
    int fxSources_[FxEnd - FxStart][FxKnobCount]{};
    float fxPresented_[FxKnobCount]{};
    float fxDisplayed_[FxKnobCount]{};
    int activeFxEditor_ = 0;
    int fxEditorLayer_ = 0;
    std::array<float, MaxParameters> edits_{};
    std::array<std::array<int, 2>, PanelEnd - FirstEdit> partIndices_{};
    std::array<bool, PanelEnd - FirstEdit> isChorus_{};
    std::array<sc_chorus_p_t, 2> chorus_{}, factoryChorus_{};
    int partStart_ = 0;
    int seqPage_ = 0;
    int playSequence_ = 0, playIndicator_ = 0, timbreLcd_ = 0;
    int followKeys_ = 0;
    int displayedEventPage_ = -1, displayTrack_ = -1, displayEventCount_ = 0;
    int clearTrack_ = 0, vintage_ = 0, vintageAge_ = 0, vintageAmount_ = 0;
    UserBank userBank_;
    UserBank::Sound pendingSound_{};
    int pendingSlot_ = -1;
    int storeUser_ = 0, userSlot_ = 0, userStatus_ = 0, confirmUser_ = 0, cancelUser_ = 0;
    int pendingUser_ = 0, userName_ = 0;
    int sequenceTrack_ = 0, sequenceRest_ = 0, sequenceRate_ = 0;
    int previousSequencePage_ = 0, nextSequencePage_ = 0;
    bool lastPlaySequence_ = false;
    int panelWave_[2][2]{};
    int lastPanelWave_[2][2]{};
    int lastHome_ = 0, lastProgram_ = 0;
    int lowerIndex_ = -1;
    std::array<int, 2> releaseOverride{};
    bool holdEnabled = false;
    int scope_ = 0, presentedLayer_ = -1;
    int32_t balance = 0;
    int32_t tune = 0;
    int32_t fineTune = 0;
    int patchIndex_ = -1;
    int32_t bend_ = 0;
    float cutoff_ = 0;
    float resonance_ = 0;
    bool sustain_ = false;
};

#ifndef CFSYNTHEX_DESKTOP
MPC_PLUGIN_ENTRY(ScintillaMPC)
#endif
