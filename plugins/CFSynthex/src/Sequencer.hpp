// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

class Sequencer
{
public:
    struct Config {
        int track = 0, rate = 8 * 65536, gate = 49152;
        int loop = 0, realtime = 0;
        bool followKeys = true;
        int track1 = 1, track2 = 1, track3 = 1, track4 = 1;
        int write = 0, rest = 0, erase = 0, ready = 0, rewind = 0;
        int keySet = 0, splitSet = 0;
        int voice1 = 2, voice2 = 2, voice3 = 2, voice4 = 2;
    };

    void baseline(const Config& config)
    {
        last_ = config;
        writing_ = armed_ = playing_ = capturing_ = readyForKey_ = false;
        keyEdit_ = transpose_ = 0;
        held_ = -1;
        recordedNote_ = -1;
        recordTick_ = 0;
        clearPlayback();
    }

    template<class Synth>
    void control(const Config& c, Synth& synth)
    {
        if (!c.followKeys) transpose_ = 0;
        if (c.keySet != last_.keySet) keyEdit_ = 1;
        if (c.splitSet != last_.splitSet) keyEdit_ = 2;
        if (c.rewind != last_.rewind) {
            stop(synth);
            writing_ = false;
        }
        if (c.track != last_.track && writing_) {
            stop(synth);
            captureTrack_ = c.track;
            overwrite_ = true;
        }
        if (c.write != last_.write) {
            if (writing_) {
                finishRecording();
                writing_ = false;
            } else {
                stop(synth);
                writing_ = true;
                captureTrack_ = c.track;
                overwrite_ = true;
            }
        }
        if (c.ready != last_.ready) {
            if (writing_ && c.realtime && !armed_ && !capturing_) {
                armed_ = true;
            } else if (playing_ || armed_ || capturing_ || writing_ || readyForKey_) {
                stop(synth);
                writing_ = false;
            } else {
                readyForKey_ = true;
            }
        }
        const bool restPressed = c.rest != last_.rest && (c.realtime || c.rest);
        if (restPressed && (armed_ || readyForKey_)) {
            capturing_ = armed_;
            if (capturing_) beginEdit();
            transpose_ = 0;
            start();
        }
        if (writing_ && !c.realtime) {
            if (c.erase != last_.erase && !overwrite_) pop(c.track);
            if (restPressed) {
                beginEdit();
                if (held_ >= 0 && lastNote(c.track) == held_) extend(c.track, 1);
                else if (lastNote(c.track) == Rest) extend(c.track, 1);
                else append(c.track, Rest, 0, 1);
            }
        }
        last_ = c;
    }

    bool keyDown(const Config& c, int note, int velocity)
    {
        if (keyEdit_) {
            if (keyEdit_ == 1) root_.store(note);
            else split_.store(note);
            keyEdit_ = 0;
            return true;
        }
        if (!writing_) {
            if ((readyForKey_ || (playing_ && c.followKeys)) && note <= split_.load()) {
                transpose_ = c.followKeys ? note - root_.load() : 0;
                if (readyForKey_) start();
                return true;
            }
            return false;
        }
        held_ = note;
        if (!c.realtime) {
            beginEdit();
            append(c.track, note, velocity, 1);
            return false;
        }
        if (armed_) {
            beginEdit();
            capturing_ = true;
            start();
        }
        if (capturing_) {
            finishNote();
            addGap();
            recordedNote_ = note;
            recordedVelocity_ = velocity;
            noteStart_ = recordTick_;
        }
        return false;
    }

    void keyUp(int note)
    {
        if (held_ == note) held_ = -1;
        if (capturing_ && recordedNote_ == note) finishNote();
    }

    template<class Synth>
    void haltPlayback(Synth& synth)
    {
        keyEdit_ = transpose_ = 0;
        stop(synth);
        writing_ = false;
    }

    template<class Synth>
    void playFromBeginning(Synth& synth)
    {
        haltPlayback(synth);
        start();
    }

    template<class Synth>
    void clearTrack(int track, Synth& synth)
    {
        if (writing_ && track == captureTrack_) {
            recordedNote_ = held_ = -1;
            capturing_ = armed_ = writing_ = overwrite_ = false;
        }
        auto& cursor = cursors_[track];
        release(cursor, synth);
        cursor = Cursor{};
        tracks_[track].count.store(0);
    }

    void rearmStepRest() { last_.rest = 0; }

    bool running() const { return playing_; }

    bool recording() const { return writing_; }

    int visibleEventCount(int track) const
    {
        const int count = tracks_[track].count.load();
        return count + int(pendingNote(track, count));
    }

    int eventNote(int track, int event) const
    {
        const auto& line = tracks_[track];
        const int count = line.count.load();
        if (event < count) return int(line.events[event].load() & 255);
        return event == count && pendingNote(track, count) ? recordedNote_ : -1;
    }

    int activeEvent(int track) const
    {
        const auto& cursor = cursors_[track];
        return playing_ && cursor.remaining > 0 ? cursor.next - 1 : -1;
    }

    template<class Synth, class Render>
    void process(const Config& c, Synth& synth, int from, int to, Render render)
    {
        const int step = std::max(2, int(44100.0 * 65536.0 / c.rate));
        int pos = from;
        while (playing_ && pos < to) {
            if (elapsed_ == 0) beginTick(synth, c);
            if (!playing_) break;
            const int gate = std::clamp(int(step * (c.gate / 65536.0f)), 1, step - 1);
            if (elapsed_ >= gate)
                for (auto& cursor : cursors_)
                    if (cursor.remaining == 1) release(cursor, synth);
            const int boundary = elapsed_ < gate ? gate : step;
            const int frames = std::min(to - pos, std::max(1, boundary - elapsed_));
            render(pos, pos + frames);
            elapsed_ += frames;
            pos += frames;
            if (elapsed_ >= step) {
                elapsed_ = 0;
                if (capturing_) ++recordTick_;
                for (auto& cursor : cursors_)
                    if (cursor.remaining > 0) --cursor.remaining;
            }
        }
        if (pos < to) render(pos, to);
    }

    void save(std::vector<uint8_t>& bytes) const
    {
        bytes = {'C','F','S',2, static_cast<uint8_t>(root_.load()),
                 static_cast<uint8_t>(split_.load())};
        for (const auto& track : tracks_) {
            const auto n = std::min(Capacity, track.count.load());
            bytes.push_back(static_cast<uint8_t>(n));
            for (int i = 0; i < n; ++i) {
                const auto packed = track.events[i].load();
                for (unsigned byte = 0; byte < 4; ++byte)
                    bytes.push_back(static_cast<uint8_t>(packed >> (8 * byte)));
            }
        }
    }

    void load(const uint8_t* data, size_t size)
    {
        if (size < 8 || data[0] != 'C' || data[1] != 'F' || data[2] != 'S' ||
            (data[3] != 1 && data[3] != 2))
            return;
        size_t pos = 4;
        int root = 36, split = 48;
        if (data[3] == 2) {
            root = data[pos++];
            split = data[pos++];
            if (root > 127 || split > 127) return;
        }
        std::array<std::array<uint32_t, Capacity>, 4> staged{};
        std::array<int, 4> counts{};
        for (size_t t = 0; t < tracks_.size(); ++t) {
            if (pos == size) return;
            counts[t] = data[pos++];
            if (counts[t] > Capacity || size - pos < 4u * counts[t]) return;
            for (int i = 0; i < counts[t]; ++i) {
                uint32_t packed = 0;
                for (unsigned b = 0; b < 4; ++b)
                    packed |= uint32_t(data[pos++]) << (8 * b);
                if ((packed & 255) > Rest || ((packed >> 8) & 255) > 127 || (packed >> 16) == 0)
                    return;
                staged[t][i] = packed;
            }
        }
        if (pos != size) return;
        root_.store(root);
        split_.store(split);
        for (size_t t = 0; t < tracks_.size(); ++t) {
            for (int i = 0; i < counts[t]; ++i) tracks_[t].events[i].store(staged[t][i]);
            tracks_[t].count.store(counts[t]);
        }
    }

private:
    static constexpr int Capacity = 128;
    static constexpr int Rest = 128;
    struct Track {
        std::array<std::atomic<uint32_t>, Capacity> events{};
        std::atomic<int> count{0};
    };
    struct Cursor { int next = 0, remaining = 0, note = -1, mask = 0; };
    std::array<Track, 4> tracks_{};
    std::array<Cursor, 4> cursors_{};
    Config last_;
    std::atomic<int> root_{36}, split_{108};
    bool readyForKey_ = false, overwrite_ = false;
    int transpose_ = 0, keyEdit_ = 0;
    bool writing_ = false, armed_ = false, playing_ = false, capturing_ = false;
    int held_ = -1, elapsed_ = 0, captureTrack_ = 0;
    int recordedNote_ = -1, recordedVelocity_ = 0;
    int recordTick_ = 0, noteStart_ = 0, writtenTicks_ = 0;

    bool pendingNote(int track, int count) const
    {
        return count < Capacity && capturing_ && captureTrack_ == track && recordedNote_ >= 0;
    }

    void beginEdit()
    {
        if (!overwrite_) return;
        tracks_[captureTrack_].count.store(0);
        overwrite_ = false;
    }

    void clearPlayback() { cursors_.fill(Cursor{}); elapsed_ = 0; }
    void start() {
        armed_ = readyForKey_ = false;
        clearPlayback();
        playing_ = true;
        recordTick_ = writtenTicks_ = 0;
    }

    template<class Synth>
    static void release(Cursor& cursor, Synth& synth)
    {
        if (cursor.note < 0) return;
        sc_note_off_mask(&synth, cursor.note, cursor.mask);
        cursor.note = -1;
    }

    template<class Synth>
    void stop(Synth& synth)
    {
        finishRecording();
        for (auto& cursor : cursors_) release(cursor, synth);
        clearPlayback();
        armed_ = playing_ = readyForKey_ = false;
    }

    template<class Synth>
    void beginTick(Synth& synth, const Config& c)
    {
        const int mask[] = {c.track1, c.track2, c.track3, c.track4};
        const int voices[] = {c.voice1, c.voice2, c.voice3, c.voice4};
        bool any = capturing_;
        for (int t = 0; t < 4; ++t) {
            auto& cursor = cursors_[t];
            if (!mask[t] || (capturing_ && t == captureTrack_)) {
                release(cursor, synth);
                continue;
            }
            if (cursor.remaining > 0) { any = true; continue; }
            release(cursor, synth);
            const int count = tracks_[t].count.load();
            if (cursor.next >= count) {
                if (count == 0 || !c.loop) { continue; }
                cursor.next = 0;
            }
            const uint32_t event = tracks_[t].events[cursor.next++].load();
            const int note = event & 255;
            cursor.remaining = std::max(1, int(event >> 16));
            if (note < Rest) {
                cursor.note = std::clamp(note + transpose_, 0, 127);
                cursor.mask = sc_sequence_route(&synth, voices[t]);
                sc_note_on_mask(&synth, cursor.note, int((event >> 8) & 127) * 65536 / 127, cursor.mask);
            }
            any = true;
        }
        playing_ = any;
    }

    void append(int track, int note, int velocity, int ticks)
    {
        auto& t = tracks_[track];
        const int index = t.count.load();
        if (index >= Capacity) return;
        const uint32_t packed = uint32_t(note) | (uint32_t(velocity) << 8) |
                                (uint32_t(std::clamp(ticks, 1, 65535)) << 16);
        t.events[index].store(packed);
        t.count.store(index + 1);
    }
    void pop(int track)
    {
        auto& t = tracks_[track];
        t.count.store(std::max(0, t.count.load() - 1));
    }
    int lastNote(int track) const
    {
        const auto& t = tracks_[track];
        const int count = t.count.load();
        return count ? int(t.events[count - 1].load() & 255) : -1;
    }
    void extend(int track, int ticks)
    {
        auto& t = tracks_[track];
        const int index = t.count.load() - 1;
        if (index < 0) return;
        const auto event = t.events[index].load();
        t.events[index].store((event & 65535u) |
                              (uint32_t(std::min(65535, int(event >> 16) + ticks)) << 16));
    }
    void addGap()
    {
        if (recordTick_ <= writtenTicks_) return;
        append(captureTrack_, Rest, 0, recordTick_ - writtenTicks_);
        writtenTicks_ = recordTick_;
    }
    void finishNote()
    {
        if (recordedNote_ < 0) return;
        const int duration = std::max(1, recordTick_ - noteStart_);
        append(captureTrack_, recordedNote_, recordedVelocity_, duration);
        writtenTicks_ += duration;
        recordedNote_ = -1;
    }
    void finishRecording()
    {
        finishNote();
        capturing_ = false;
    }
};
