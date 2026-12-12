// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "engine/sc_patch.h"
#include "fx/Effects.hpp"

#include <array>
#include <atomic>
#include <cstdio>
#include <cerrno>
#include <sys/stat.h>
#if defined(_WIN32)
#include <direct.h>
#include <thread>
#include <chrono>
#else
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#endif
#include <string>

class UserBank
{
public:
    static constexpr int Slots = 128;
    enum Result { Ready, Unavailable, Saved, Busy, Occupied };
    struct Sound {
        sc_patch_t patch{};
        std::array<sc_chorus_p_t, 2> chorus{};
        EffectSettings effects{};
        int source = -1;
        int balance = 0, tune = 0, fineTune = 0;
    };

    explicit UserBank(std::string folder) : folder_(std::move(folder))
    {
        for (int slot = 0; slot < Slots; ++slot) {
            if (!folder_.empty()) {
                auto* file = std::fopen(path(slot).c_str(), "rb");
                if (file) {
                    Record record{};
                    if (std::fread(&record, sizeof record, 1, file) == 1 &&
                        std::fgetc(file) == EOF && record.magic == Magic &&
                        record.sound.source >= 0 && record.sound.source < 80)
                        sounds_[slot] = record.sound;
                    std::fclose(file);
                }
            }
            names_[slot].store(sounds_[slot].source, std::memory_order_relaxed);
        }
        if (!folder_.empty()) {
#if defined(_WIN32)
            worker_ = std::thread([this] { run(); });
            workerStarted_ = worker_.joinable();
#else
            workerStarted_ = pthread_create(&worker_, nullptr, startWorker, this) == 0;
#endif
        }
    }

    ~UserBank()
    {
        stop_.store(true, std::memory_order_release);
        if (workerStarted_) {
#if defined(_WIN32)
            worker_.join();
#else
            pthread_join(worker_, nullptr);
#endif
        }
    }

    bool available() const { return workerStarted_; }
    int source(int slot) const { return names_[slot].load(std::memory_order_acquire); }
    const Sound& sound(int slot) const { return sounds_[slot]; }

    bool request(int slot, const Sound& sound, bool overwrite)
    {
        if (!available() || state_.load(std::memory_order_acquire) != Idle) return false;
        request_ = {slot, sound, overwrite, Unavailable};
        state_.store(Pending, std::memory_order_release);
        return true;
    }

    Result takeResult(int& slot)
    {
        if (state_.load(std::memory_order_acquire) != Complete) return Ready;
        slot = request_.slot;
        if (request_.result == Saved) {
            sounds_[slot] = request_.sound;
            names_[slot].store(request_.sound.source, std::memory_order_release);
        }
        const Result result = request_.result;
        state_.store(Idle, std::memory_order_release);
        return result;
    }

private:
    static constexpr unsigned Magic = 0x31534643; // CFS1
    struct Record { unsigned magic; Sound sound; };
    enum State { Idle, Pending, Complete };
    struct Request { int slot; Sound sound; bool overwrite; Result result; };

    std::string path(int slot) const
    {
        char name[24];
        std::snprintf(name, sizeof name, "/%03d.cfpatch", slot + 1);
        return folder_ + name;
    }

    Result write(const Request& request)
    {
        if (makeDirectory(folder_.c_str()) != 0 && errno != EEXIST) return Unavailable;
        const std::string dest = path(request.slot);
        const std::string lock = dest + ".saving";
        if (makeDirectory(lock.c_str()) != 0) return Unavailable;

        Result result = Unavailable;
        struct stat entry{};
        const bool exists = stat(dest.c_str(), &entry) == 0;
        const bool missing = !exists && errno == ENOENT;
        const std::string temp = lock + "/patch";
        if (exists && !request.overwrite) {
            result = Occupied;
        } else if (exists || missing) {
            if (auto* file = std::fopen(temp.c_str(), "wb")) {
                const Record record{Magic, request.sound};
                const bool written = std::fwrite(&record, sizeof record, 1, file) == 1;
                const bool closed = std::fclose(file) == 0;
                if (written && closed && replaceFile(temp, dest))
                    result = Saved;
            }
            std::remove(temp.c_str());
        }
#if defined(_WIN32)
        _rmdir(lock.c_str());
#else
        rmdir(lock.c_str());
#endif
        return result;
    }

    static int makeDirectory(const char* path)
    {
#if defined(_WIN32)
        return _mkdir(path);
#else
        return mkdir(path, 0775);
#endif
    }

    static bool replaceFile(const std::string& input, const std::string& output)
    {
#if defined(_WIN32)
        return MoveFileExA(input.c_str(), output.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
        return std::rename(input.c_str(), output.c_str()) == 0;
#endif
    }

    static void* startWorker(void* bank)
    {
        static_cast<UserBank*>(bank)->run();
        return nullptr;
    }

    void run()
    {
        for (;;) {
            if (state_.load(std::memory_order_acquire) == Pending) {
                request_.result = write(request_);
                state_.store(Complete, std::memory_order_release);
            }
            if (stop_.load(std::memory_order_acquire) &&
                state_.load(std::memory_order_acquire) != Pending)
                break;
#if defined(_WIN32)
            std::this_thread::sleep_for(std::chrono::milliseconds(12));
#else
            const timespec interval{0, 12 * 1000 * 1000};
            nanosleep(&interval, nullptr);
#endif
        }
    }

    std::string folder_;
    std::array<Sound, Slots> sounds_{};
    std::array<std::atomic<int>, Slots> names_{};
    Request request_{};
    std::atomic<State> state_{Idle};
    std::atomic<bool> stop_{false};
#if defined(_WIN32)
    std::thread worker_;
#else
    pthread_t worker_{};
#endif
    bool workerStarted_ = false;
};
