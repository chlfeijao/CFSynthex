// SPDX-License-Identifier: GPL-3.0-only
#include "engine/sc_synth.h"
#include "Sequencer.hpp"
#include <cstdio>

namespace {
struct Instrument { int on = 0, off = 0, last = -1; };
int sc_sequence_route(const Instrument*, int assignment) { return assignment; }
void sc_note_on_mask(Instrument* s, int note, int32_t, int) { ++s->on; s->last = note; }
void sc_note_off_mask(Instrument* s, int, int) { ++s->off; }
}

int main()
{
    Sequencer seq;
    Sequencer::Config config;
    Instrument synth;
    const auto render = [](int, int) {};
    config.rate = 10 * 65536;
    seq.baseline(config);
    config.write = 1;
    seq.control(config, synth);
    seq.keyDown(config, 60, 100);
    config.rest = 1;
    seq.control(config, synth);
    seq.keyUp(60);
    config.rest = 0;
    seq.control(config, synth);
    config.rest = 1;
    seq.control(config, synth);
    seq.keyDown(config, 65, 110);
    seq.keyUp(65);
    config.erase = 1;
    seq.control(config, synth);
    config.write = 0;
    seq.control(config, synth);
    std::vector<uint8_t> snapshot, restored;
    seq.save(snapshot);
    if (snapshot.size() != 18 || snapshot[6] != 2 || snapshot[7] != 60 ||
        snapshot[9] != 2 || snapshot[11] != 128) return 1;

    Sequencer loaded;
    loaded.load(snapshot.data(), snapshot.size());
    loaded.save(restored);
    if (snapshot != restored) return 2;
    Instrument direct;
    loaded.baseline(config);
    loaded.playFromBeginning(direct);
    loaded.process(config, direct, 0, 4410, render);
    if (direct.on != 1 || direct.last != 60) return 23;
    config.rewind = 1;
    loaded.control(config, direct);
    if (loaded.running() || direct.off != 1) return 24;
    loaded.baseline(config);
    config.ready = 1;
    loaded.control(config, synth);
    if (!loaded.keyDown(config, 39, 100)) return 7;
    loaded.process(config, synth, 0, 4410, render);
    if (synth.on != 1 || synth.off != 0 || synth.last != 63) return 3;
    loaded.process(config, synth, 0, 4410, render);
    if (synth.on != 1 || synth.off != 1) return 4;
    loaded.process(config, synth, 0, 8820, render);
    if (loaded.running()) return 5;

    config.track = 1;
    config.realtime = 1;
    loaded.baseline(config);
    config.write = 1;
    loaded.control(config, synth);
    config.ready = 0;
    loaded.control(config, synth);
    loaded.keyDown(config, 70, 100);
    if (loaded.eventNote(1, 0) != 70 || loaded.visibleEventCount(1) != 1) return 28;
    loaded.process(config, synth, 0, 9000, render);
    loaded.keyUp(70);
    config.write = 0;
    loaded.control(config, synth);
    loaded.save(restored);
    if (restored.size() != 22 || restored[15] != 1 || restored[16] != 70 || restored[18] != 2)
        return 6;

    config.track = 0;
    config.loop = 1;
    Instrument clearing;
    loaded.playFromBeginning(clearing);
    loaded.process(config, clearing, 0, 8, render);
    if (clearing.on != 2 || loaded.activeEvent(0) != 0) return 25;
    loaded.clearTrack(0, clearing);
    if (clearing.off != 1 || loaded.eventNote(0, 0) != -1 ||
        loaded.activeEvent(0) != -1 || loaded.eventNote(1, 0) != 70 ||
        !loaded.running()) return 26;
    loaded.process(config, clearing, 0, 9000, render);
    if (clearing.last != 70) return 27;

    Sequencer follow;
    Sequencer::Config followConfig;
    Instrument followed;
    follow.load(snapshot.data(), snapshot.size());
    follow.baseline(followConfig);
    follow.playFromBeginning(followed);
    if (!follow.keyDown(followConfig, 40, 100)) return 29;
    follow.process(followConfig, followed, 0, 10, render);
    if (followed.last != 64) return 30;
    followConfig.followKeys = false;
    follow.control(followConfig, followed);
    if (follow.keyDown(followConfig, 42, 100)) return 31;
    follow.playFromBeginning(followed);
    follow.process(followConfig, followed, 0, 10, render);
    if (followed.last != 60) return 32;

    std::puts("Sequencer: notes, ties, rests, deletion, gate, realtime overdub and storage verified.");
}
