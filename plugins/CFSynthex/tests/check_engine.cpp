#include "ScintillaMPC.cpp"
#include <future>
#include <filesystem>
#include <thread>

struct RenderResult {
    double sum;
    float peak;
};

RenderResult play(int program, bool vintage = false, int age = 0)
{
    ScintillaMPC instrument;
    instrument.prepare(44100, 512);
    instrument.set(1, program);
    for (int i = 0; i < instrument.numParams(); ++i) {
        if (instrument.param(i).id == "vintage") instrument.set(i, vintage);
        if (instrument.param(i).id == "vintage_age") instrument.set(i, age);
    }
    instrument.reset();
    float left[512], right[512];
    float* channels[] = {left, right};
    mpc::ProcessContext ctx;
    ctx.outputs = channels;
    ctx.numOutputs = 2;
    ctx.numFrames = 512;
    const mpc::MidiEvent keys[] = {
        mpc::MidiEvent::noteOn(0, 48, 116, 56),
        mpc::MidiEvent::noteOn(0, 52, 94, 60),
        mpc::MidiEvent::noteOn(0, 55, 100, 124)
    };
    const mpc::MidiEvent sustainNoteOff[] = {
        mpc::MidiEvent::cc(0, 64, 127, 4),
        mpc::MidiEvent::noteOff(0, 48, 37),
        mpc::MidiEvent::noteOff(0, 52, 240),
        mpc::MidiEvent::noteOff(0, 55, 492)
    };
    const mpc::MidiEvent pedalUp = mpc::MidiEvent::cc(0, 64, 0, 221);
    const mpc::MidiEvent bend{101, {0xe0, 0x0, 0x60}, 3};

    RenderResult result{};
    for (int block = 0; block < 90; ++block) {
        ctx.midi = nullptr;
        ctx.numMidiEvents = 0;
        if (block == 0) {
            ctx.midi = keys; ctx.numMidiEvents = 3;
        } else if (block == 12) {
            ctx.midi = &bend; ctx.numMidiEvents = 1;
        } else if (block == 52) {
            ctx.midi = sustainNoteOff; ctx.numMidiEvents = 4;
        } else if (block == 63) {
            ctx.midi = &pedalUp; ctx.numMidiEvents = 1;
        }
        instrument.process(ctx);
        for (int i = 0; i < 512; ++i) {
            if (!std::isfinite(left[i]) || !std::isfinite(right[i])) std::abort();
            if (block == 0 && i < 56 && (left[i] != 0 || right[i] != 0)) std::abort();
            result.peak = std::max(result.peak, std::max(std::abs(left[i]), std::abs(right[i])));
            result.sum += static_cast<double>(left[i]) * left[i] + static_cast<double>(right[i]) * right[i];
        }
    }
    return result;
}

static int parameter(const ScintillaMPC& synth, const char* id)
{
    for (int i = 0; i < synth.numParams(); ++i)
        if (synth.param(i).id == id)
            return i;
    std::abort();
}

static float playNote(ScintillaMPC& synth, int note)
{
    synth.prepare(44100, 512);
    synth.reset();
    float left[512], right[512];
    float* outputs[] = {left, right};
    const auto start = mpc::MidiEvent::noteOn(0, note, 110);
    mpc::ProcessContext context;
    context.outputs = outputs;
    context.numOutputs = 2;
    context.numFrames = 512;
    context.midi = &start;
    context.numMidiEvents = 1;
    float peak = 0;
    for (int block = 0; block < 8; ++block) {
        synth.process(context);
        context.numMidiEvents = 0;
        for (int i = 0; i < 512; ++i)
            peak = std::max({peak, std::abs(left[i]), std::abs(right[i])});
    }
    return peak;
}

static bool checkPanel()
{
    ScintillaMPC editor;
    // Split at the factory split point, mute the mixer on the upper layer only.
    editor.set(parameter(editor, "layer_mode"), 2);
    editor.set(parameter(editor, "edit_scope"), 1);
    // Force values to exactly the minimum non-Patch mixer setting.
    for (const auto* id : {"o1mix", "o2mix", "noise"})
        editor.setNormalised(parameter(editor, id), 0.01f);
    if (playNote(editor, 72) != 0 || playNote(editor, 48) < 0.001f)
        return false;

    const auto state = editor.internalSaveState();
    ScintillaMPC restored;
    if (!restored.internalLoadState(state.data(), state.size()))
        return false;
    if (playNote(restored, 72) != 0 || playNote(restored, 48) < 0.001f)
        return false;

    restored.setProgram(0);
    return playNote(restored, 72) > 0.001f && restored.numPrograms() == SC_N_PRESETS + UserBank::Slots;
}

static bool checkIndependentParts()
{
    ScintillaMPC synth;
    const int lower = parameter(synth, "lower_patch");
    synth.set(parameter(synth, "layer_mode"), 2); // Split
    synth.set(lower, 8);
    const float baseUpper = playNote(synth, 72);
    if (baseUpper <= 0.001f || playNote(synth, 48) <= 0.001f)
        return false;

    for (const char* id : {"o1mix_lower", "o2mix_lower", "noise_lower"})
        synth.setNormalised(parameter(synth, id), 0.01f);
    synth.set(parameter(synth, "o2mix_upper"), 0.53f);
    const float editedUpper = playNote(synth, 72);
    if (editedUpper <= 0.001f || editedUpper == baseUpper || playNote(synth, 48) != 0)
        return false;

    synth.set(parameter(synth, "active_part"), 1);
    if (playNote(synth, 72) != editedUpper)
        return false;

    const auto state = synth.internalSaveState();
    ScintillaMPC restored;
    if (!restored.internalLoadState(state.data(), state.size()) || restored.getInt(lower) != 8)
        return false;
    if (playNote(restored, 72) != editedUpper || playNote(restored, 48) != 0)
        return false;

    return restored.getInt(parameter(restored, "key_48")) == 1 &&
           restored.getInt(parameter(restored, "key_72")) == 0;
}

static bool checkBrowser()
{
    ScintillaMPC synth;
    synth.prepare(44100, 32);
    float left[32], right[32];
    float* outputs[] = {left, right};
    mpc::ProcessContext context{};
    context.outputs = outputs;
    context.numOutputs = 2;
    context.numFrames = 32;
    const auto value = [&](const char* id) { return synth.getInt(parameter(synth, id)); };
    const auto set = [&](const char* id, int next) {
        synth.set(parameter(synth, id), next);
        synth.process(context);
    };

    const int originalUpper = value("patch");
    const int originalLower = value("lower_patch");
    set("ui_home", 1);
    set("ui_pick_upper", 12);
    if (value("patch") != originalUpper)
        return false;
    set("ui_home", 0);
    if (value("patch") != originalUpper)
        return false;
    set("ui_home", 1);
    if (value("ui_pick_upper") != originalUpper)
        return false;
    set("ui_pick_upper", 12);
    set("ui_apply_upper", 1);
    if (value("patch") != 12 || value("ui_home") != 0 || value("lower_patch") != originalLower)
        return false;
    set("ui_program", 2);
    set("ui_pick_lower", 8);
    if (value("lower_patch") != originalLower)
        return false;
    set("ui_apply_lower", 1);
    return value("lower_patch") == 8 && value("ui_program") == 0 && value("patch") == 12 &&
           synth.displayText(parameter(synth, "home_timbre_name")) == sc_preset_name(12);
}

static bool checkOscillatorModes()
{
    ScintillaMPC synth;
    const int mode = parameter(synth, "o1_panel_wave_upper");
    synth.setNormalised(parameter(synth, "o1pw_upper"), 0.24f);
    synth.set(mode, 3);
    const float square = playNote(synth, 60);
    synth.set(mode, 4);
    const float pulse = playNote(synth, 60);
    synth.set(mode, 5);
    const float cross = playNote(synth, 60);
    if (std::min({square, pulse, cross}) <= 0.001f || square == pulse || pulse == cross)
        return false;

    const auto state = synth.internalSaveState();
    ScintillaMPC restored;
    return restored.internalLoadState(state.data(), state.size()) &&
           restored.getInt(mode) == 5 &&
           restored.getInt(parameter(restored, "o1_panel_wave_lower")) == 0 &&
           playNote(restored, 60) == cross;
}

static bool checkSequencerTransport()
{
    ScintillaMPC synth;
    synth.prepare(44100, 64);
    synth.reset();
    float left[64], right[64];
    float* outputs[] = {left, right};
    mpc::ProcessContext context{};
    context.outputs = outputs;
    context.numOutputs = 2;
    context.numFrames = 64;
    const auto process = [&](const mpc::MidiEvent* event = nullptr) {
        context.midi = event;
        context.numMidiEvents = event ? 1 : 0;
        synth.process(context);
    };
    const auto step = [&](const char* id, int value) {
        synth.set(parameter(synth, id), value);
        process();
    };
    step("seq_write", 1);
    const auto note = mpc::MidiEvent::noteOn(0, 60, 110);
    process(&note);
    step("seq_write", 0);
    if (synth.getInt(parameter(synth, "seq_event_1")) != 60)
        return false;
    const int eventPage = parameter(synth, "seq_events_page");
    step("seq_page_prev", 1);
    if (synth.getInt(eventPage) != 0) return false;
    step("seq_page_next", 1);
    if (synth.getInt(eventPage) != 1 || synth.getBool(parameter(synth, "seq_page_next")))
        return false;
    step("seq_page_prev", 1);
    if (synth.getInt(eventPage) != 0 || synth.getBool(parameter(synth, "seq_page_prev")))
        return false;
    const auto playing = [&] {
        const bool state = synth.getBool(parameter(synth, "seq_play"));
        if (state != synth.getBool(parameter(synth, "seq_playing"))) std::abort();
        return state;
    };
    const auto activeStep = [&] {
        return synth.getInt(parameter(synth, "seq_event_active"));
    };
    step("seq_play", 0);
    if (playing() || activeStep()) return false;
    step("seq_play", 1);
    if (!playing() || activeStep() != 1) return false;
    for (int block = 0; block < 100; ++block) process();
    if (playing() || activeStep()) return false;

    step("seq_loop", 2);
    step("seq_play", 1);
    for (int block = 0; block < 200; ++block) process();
    if (!playing() || activeStep() != 1) return false;
    step("seq_play", 0);
    if (playing() || activeStep()) return false;
    step("seq_play", 1);
    if (!playing()) return false;
    step("seq_ready", 1);
    if (playing() || activeStep()) return false;
    step("seq_play", 1);
    if (!playing()) return false;
    step("seq_reset", 1);
    if (playing() || activeStep()) return false;

    step("seq_clear_track", 1);
    step("seq_play", 1);
    return !playing() && !activeStep() &&
           synth.getInt(parameter(synth, "seq_clear_track")) == 0 &&
           synth.getInt(parameter(synth, "seq_event_1")) == -1;
}

static int playbackReadoutIndex = -1;
static int playFeedbackOff = 0;
static int displayRefreshes = 0;
static std::array<int, 512> parameterNotifications{};

static VstIntPtr transportHost(AEffect*, VstInt32 op, VstInt32 index, VstIntPtr, void*, float value)
{
    if (op == audioMasterVersion) return 2400;
    if (op == audioMasterUpdateDisplay) ++displayRefreshes;
    if (op == audioMasterAutomate && index >= 0 && index < int(parameterNotifications.size()))
        ++parameterNotifications[index];
    if (op == audioMasterAutomate && index == playbackReadoutIndex && value == 0)
        ++playFeedbackOff;
    return 0;
}

static bool checkTransportFeedback()
{
    auto* synth = new ScintillaMPC("");
    auto* effect = mpc::detail::createEffect(synth, transportHost);
    playbackReadoutIndex = parameter(*synth, "seq_playing");
    synth->prepare(44100, 64);
    synth->reset();
    float left[64], right[64];
    float* outputs[] = {left, right};
    mpc::ProcessContext ctx{};
    ctx.outputs = outputs;
    ctx.numOutputs = 2;
    ctx.numFrames = 64;
    const int write = parameter(*synth, "seq_write");
    const int play = parameter(*synth, "seq_play");
    const int noteIndex = parameter(*synth, "seq_event_1");
    const int pageIndex = parameter(*synth, "seq_events_page");
    synth->set(write, 1);
    const auto note = mpc::MidiEvent::noteOn(0, 60, 110);
    ctx.midi = &note;
    ctx.numMidiEvents = 1;
    synth->process(ctx);
    const bool notePublished = synth->getInt(noteIndex) == 60 && parameterNotifications[noteIndex] == 1;
    ctx.numMidiEvents = 0;
    synth->set(parameter(*synth, "seq_page_next"), 1);
    synth->process(ctx);
    const bool pageChanged = synth->getInt(pageIndex) == 1 && parameterNotifications[pageIndex] == 1 &&
                             synth->getInt(noteIndex) == -1 && parameterNotifications[noteIndex] == 2;
    synth->set(parameter(*synth, "seq_page_prev"), 1);
    synth->process(ctx);
    synth->set(write, 0);
    synth->process(ctx);
    synth->set(play, 1);
    synth->process(ctx);
    const bool started = effect->getParameter(effect, playbackReadoutIndex) == 1;
    const int refreshStart = displayRefreshes;
    for (int block = 0; block < 100; ++block) synth->process(ctx);
    const bool stopped = effect->getParameter(effect, playbackReadoutIndex) == 0 &&
                         effect->getParameter(effect, play) == 0 &&
                         playFeedbackOff == 1 && displayRefreshes > refreshStart;
    const int beforeClear = parameterNotifications[noteIndex];
    synth->set(parameter(*synth, "seq_clear_track"), 1);
    synth->process(ctx);
    const bool cleared = synth->getInt(noteIndex) == -1 && parameterNotifications[noteIndex] == beforeClear + 1;
    const int fx = parameter(*synth, "fx_editor_knob_1");
    synth->set(parameter(*synth, "ui_fx"), 3);
    synth->process(ctx);
    const bool fxPublished = parameterNotifications[fx] > 0;
    effect->dispatcher(effect, effClose, 0, 0, nullptr, 0);
    return notePublished && pageChanged && started && stopped && cleared && fxPublished;
}

static bool checkPresetPositions()
{
    ScintillaMPC synth("");
    synth.prepare(44100, 32);
    synth.reset();
    float left[32], right[32];
    float* channels[] = {left, right};
    mpc::ProcessContext ctx{};
    ctx.outputs = channels;
    ctx.numOutputs = 2;
    ctx.numFrames = 32;
    const int upperPreset = parameter(synth, "patch");
    const int lowerPreset = parameter(synth, "lower_patch");
    const int upperCutoff = parameter(synth, "frequency_upper");
    const int lowerCutoff = parameter(synth, "frequency_lower");
    const int amp = parameter(synth, "a_sustain_upper");
    const auto checkCutoff = [&](unsigned program, int control) {
        sc_patch_t patch;
        sc_preset_load(program, &patch);
        const auto expected = 0.01f + 0.99f * (patch.layer[0].cutoff / 65536.0f + 0.3f) / 1.8f;
        return std::abs(synth.hostParameterValue(control) - expected) < 0.0001f;
    };
    for (unsigned program = 0; program < SC_N_PRESETS; ++program) {
        synth.setHostParameterValue(upperPreset, synth.param(upperPreset).toNormalised(float(program)));
        synth.process(ctx);
        if (!checkCutoff(program, upperCutoff) || synth.hostParameterValue(amp) < 0.01f ||
            synth.getNormalised(upperCutoff) != 0)
            return false;
    }
    synth.setHostParameterValue(upperCutoff, 0.88f);
    synth.setHostParameterValue(lowerPreset, synth.param(lowerPreset).toNormalised(9));
    synth.process(ctx);
    if (!checkCutoff(8, lowerCutoff) || synth.hostParameterValue(upperCutoff) != 0.88f)
        return false;
    synth.setHostParameterValue(upperPreset, 0);
    synth.process(ctx);
    return checkCutoff(0, upperCutoff) && checkCutoff(8, lowerCutoff);
}

static bool checkUserBank()
{
    namespace fs = std::filesystem;
    const auto path = fs::temp_directory_path() /
        ("cfsynthex-bank-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct Cleanup {
        fs::path path;
        ~Cleanup() { std::error_code error; fs::remove_all(path, error); }
    } cleanup{path};

    {
        ScintillaMPC instrument(path.string());
        instrument.prepare(44100, 64);
        instrument.reset();
        float left[64], right[64];
        float* outputs[] = {left, right};
        mpc::ProcessContext ctx{};
        ctx.outputs = outputs;
        ctx.numOutputs = 2;
        ctx.numFrames = 64;
        const auto step = [&](const char* id, int value) {
            instrument.set(parameter(instrument, id), value);
            instrument.process(ctx);
        };
        const int status = parameter(instrument, "user_status");
        const auto waitForSave = [&] {
            for (int i = 0; i < 100 && instrument.getInt(status) == UserBank::Busy; ++i) {
                std::this_thread::sleep_for(std::chrono::milliseconds(4));
                instrument.process(ctx);
            }
            return instrument.getInt(status) == UserBank::Saved;
        };
        if (instrument.numPrograms() != 208) return false;
        step("patch", 1);
        step("user_slot", 127);
        step("user_store", 1);
        if (!waitForSave()) return false;
        step("patch", 2);
        step("user_store", 1);
        if (!instrument.getBool(parameter(instrument, "user_pending"))) return false;
        step("user_cancel", 1);
        if (instrument.getBool(parameter(instrument, "user_pending"))) return false;
        step("user_store", 1);
        step("user_confirm", 1);
        if (!waitForSave()) return false;
    }

    ScintillaMPC reopened(path.string());
    reopened.prepare(44100, 64);
    reopened.reset();
    const int name = parameter(reopened, "user_slot_name");
    std::string saved;
    if (reopened.displayText(name) != "Posição vazia" ||
        !reopened.formatValue(name, 127, saved) || saved != sc_preset_name(2))
        return false;
    reopened.setProgram(SC_N_PRESETS + 127);
    ScintillaMPC factory("");
    factory.setProgram(2);
    const float expected = playNote(factory, 60);
    return expected > 0.001f && std::abs(playNote(reopened, 60) - expected) < 0.00001f;
}

static bool checkFxEditor()
{
    ScintillaMPC synth;
    synth.prepare(44100, 16);
    synth.reset();
    float left[16], right[16];
    float* outputs[] = {left, right};
    mpc::ProcessContext context{};
    context.outputs = outputs;
    context.numOutputs = 2;
    context.numFrames = 16;
    const int view = parameter(synth, "ui_fx");
    const int knob = parameter(synth, "fx_editor_knob_1");
    const int time = parameter(synth, "grey_time");
    synth.set(view, 5);
    synth.process(context);
    if (std::abs(synth.get(knob) - (360.0f - 100) / 1900) > 0.001f || synth.get(time) != 0)
        return false;
    synth.setNormalised(knob, 0.75f);
    synth.process(context);
    if (std::abs(synth.get(time) - 0.7525f) > 0.001f)
        return false;
    synth.set(view, 4);
    synth.process(context);
    if (std::abs(synth.get(knob) - 0.75f) < 0.1f)
        return false;
    synth.set(view, 5);
    synth.process(context);
    return std::abs(synth.get(knob) - 0.75f) < 0.001f;
}

int main()
{
    if (!checkTransportFeedback()) return 16;
    std::puts("Fim sem LOOP publica PLAY desligado e atualiza a tela por callback do host.");
    if (!checkPresetPositions()) return 15;
    std::puts("Posições dos controles nos 80 timbres e troca independente Upper/Lower verificadas.");
    if (!checkUserBank()) return 14;
    std::puts("128 destinos User, gravação, cancelamento, sobrescrita e reabertura verificados.");

    if (!checkFxEditor()) {
        std::fputs("Falha ao sincronizar o editor de efeitos.\n", stderr);
        return 13;
    }
    std::puts("Posição inicial, ajuste por Q-Link e troca de efeito verificados no plugin.");
    if (!checkSequencerTransport()) {
        std::fputs("Falha no transporte do sequenciador pelo plugin.\n", stderr);
        return 12;
    }
    std::puts("Gravação MIDI, LED de PLAY, fim sem LOOP, STOP, RESET e Clear Track verificados.");
    if (!checkOscillatorModes()) {
        std::fputs("Falha nos modos de oscilador.\n", stderr);
        return 11;
    }
    std::puts("Onda quadrada, pulso, PWM cruzado e recuperação de estado verificados.");
    if (!checkBrowser()) {
        std::fputs("Falha ao navegar ou aplicar timbre.\n", stderr);
        return 10;
    }
    std::puts("Seleção, cancelamento e aplicação de timbres verificados.");
    if (!checkIndependentParts()) return 9;
    std::puts("Timbres, edições independentes e atividade MIDI verificados.");
    if (!checkPanel())
        return 8;
    std::puts("Mixer editável por camada, estado do patch e retorno ao preset verificados.");
    sc_synth_t unison;
    sc_patch_t patch;
    sc_preset_load(0, &patch);
    patch.layer[0].key_assign = SC_KEY_UNISON;
    sc_init(&unison, &patch);
    sc_note_on(&unison, 60, 65536);
    const int low = unison.layer[0].v[0].bend;
    const int high = unison.layer[0].v[SC_VOICES - 1].bend;
    if (low >= 0 || high <= 0) return 3;
    sc_pitch_bend(&unison, 65536);
    sc_note_on(&unison, 62, 65536);
    if (unison.layer[0].v[0].bend != low + 65536 ||
        unison.layer[0].v[SC_VOICES - 1].bend != high + 65536) return 4;
    sc_pitch_bend(&unison, 0);
    if (unison.layer[0].v[0].bend != low ||
        unison.layer[0].v[SC_VOICES - 1].bend != high) return 5;

    ScintillaMPC instance;
    instance.prepare(44100, 512);
    instance.reset();
    float left[512], right[512];
    float* out[] = {left, right};
    mpc::ProcessContext ctx;
    ctx.outputs = out;
    ctx.numOutputs = 2;
    ctx.numFrames = 512;
    const auto note = mpc::MidiEvent::noteOn(0, 60, 127);
    ctx.midi = &note;
    ctx.numMidiEvents = 1;
    instance.process(ctx);
    ctx.numMidiEvents = 0;
    instance.process(ctx);
    if (std::none_of(left, left + 512, [](float sample) { return sample != 0; })) return 6;
    const auto panic = mpc::MidiEvent::cc(0, 120, 0, 128);
    ctx.midi = &panic;
    ctx.numMidiEvents = 1;
    instance.process(ctx);
    for (int i = 128; i < 512; ++i)
        if (left[i] != 0 || right[i] != 0) return 7;

    std::puts("Pitch bend do uníssono e All Sound Off no offset MIDI verificados.");
    float maxPeak = 0;
    int limited = 0;
    for (int i = 0; i < SC_N_PRESETS; ++i) {
        sc_patch_t patch;
        sc_preset_load(i, &patch);
        limited += patch.limiter != 0;
        const auto result = play(i);
        if (result.peak < 0.0001f || result.peak > 1.0f) return 1;
        maxPeak = std::max(maxPeak, result.peak);
    }
    const int age = parameter(instance, "vintage_age");
    for (int step = 0; step <= 10; ++step) {
        instance.setNormalised(age, 0.1f * step);
        if (instance.displayText(age) != std::to_string(5 * step) + " yr") return 11;
    }
    instance.set(age, 64);
    if (instance.getInt(age) != 60 || instance.displayText(age) != "30 yr") return 12;
    sc_set_vintage(&unison, SC_Q16(0.5));
    const int halfPitch = std::abs(unison.layer[0].v[0].vintage_pitch1);
    const int halfCutoff = std::abs(unison.layer[0].v[0].vintage_cutoff);
    sc_set_vintage(&unison, SC_Q16(1.0));
    if (halfPitch == 0 || halfCutoff == 0 ||
        std::abs(unison.layer[0].v[0].vintage_pitch1) < 2 * halfPitch ||
        std::abs(unison.layer[0].v[0].vintage_cutoff) < 2 * halfCutoff ||
        unison.layer[0].v[0].vintage_pitch1 == unison.layer[0].v[1].vintage_pitch1) return 13;
    const auto first = play(0);
    const auto second = play(45);
    if (play(0, false, 100).sum != first.sum ||
        play(0, true, 0).sum != first.sum ||
        play(0, true, 100).sum == first.sum) return 10;
    auto parallel1 = std::async(std::launch::async, play, 0, false, 0);
    auto parallel2 = std::async(std::launch::async, play, 45, false, 0);
    if (parallel1.get().sum != first.sum || parallel2.get().sum != second.sum) return 2;
    std::printf("80 presets audíveis e finitos, pico máximo %.3f; limitador em %d/80; instâncias simultâneas reproduziram os resultados isolados.\n", maxPeak, limited);
}
