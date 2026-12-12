// SPDX-License-Identifier: GPL-3.0-only
#include "travesty/factory.h"
#include "travesty/component.h"
#include "travesty/audio_processor.h"
#include "travesty/events.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>

static bool sendNote = false;
static uint32_t eventCount(void*) { return sendNote ? 1u : 0u; }
static v3_result getEvent(void*, int32_t, v3_event* event)
{
    *event = {};
    event->type = V3_EVENT_NOTE_ON;
    event->note_on.pitch = 60;
    event->note_on.velocity = 0.85f;
    return V3_OK;
}

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    void* lib = dlopen(argv[1], RTLD_LOCAL | RTLD_NOW);
    if (!lib) { std::fprintf(stderr, "%s\n", dlerror()); return 2; }
    const auto entry = reinterpret_cast<bool(*)(void*)>(dlsym(lib, "ModuleEntry"));
    const auto exit = reinterpret_cast<bool(*)()>(dlsym(lib, "ModuleExit"));
    const auto make = reinterpret_cast<v3_plugin_factory**(*)()>(dlsym(lib, "GetPluginFactory"));
    if (!entry || !exit || !make || !entry(lib)) return 3;
    auto factory = make();
    v3_class_info info{};
    if (v3_cpp_obj(factory)->num_classes(factory) < 1 ||
        v3_cpp_obj(factory)->get_class_info(factory, 0, &info) != V3_OK ||
        std::strcmp(info.name, "CFSynthex")) return 4;
    for (const double rate : {44100.0, 48000.0, 96000.0}) {
        v3_component_cpp** component = nullptr;
        if (v3_cpp_obj(factory)->create_instance(factory, info.class_id, v3_component_iid,
                                                 reinterpret_cast<void**>(&component)) != V3_OK)
            return 5;
        if (v3_cpp_obj_initialize(component, nullptr) != V3_OK) return 6;
        auto& comp = (*component)->comp;
        v3_audio_processor** processor = nullptr;
        if (v3_cpp_obj_query_interface(component, v3_audio_processor_iid, &processor) != V3_OK) return 7;
        auto* proc = v3_cpp_obj(processor);
        v3_speaker_arrangement stereo = V3_SPEAKER_L | V3_SPEAKER_R;
        v3_process_setup setup{V3_REALTIME, V3_SAMPLE_32, 128, rate};
        if (proc->set_bus_arrangements(processor, nullptr, 0, &stereo, 1) != V3_OK ||
            comp.activate_bus(component, V3_AUDIO, V3_OUTPUT, 0, 1) != V3_OK ||
            comp.activate_bus(component, V3_EVENT, V3_INPUT, 0, 1) != V3_OK ||
            proc->setup_processing(processor, &setup) != V3_OK ||
            comp.set_active(component, 1) != V3_OK ||
            proc->set_processing(processor, 1) != V3_OK) return 8;
        float left[128]{}, right[128]{};
        float* buffers[] = {left, right};
        v3_audio_bus_buffers out{2, 0, {buffers}};
        v3_event_list_cpp notes{};
        notes.list.get_event_count = eventCount;
        notes.list.get_event = getEvent;
        auto* eventList = reinterpret_cast<v3_event_list*>(&notes);
        v3_process_data data{};
        data.process_mode = V3_REALTIME;
        data.symbolic_sample_size = V3_SAMPLE_32;
        data.nframes = 128;
        data.num_output_buses = 1;
        data.outputs = &out;
        data.input_events = &eventList;
        v3_param_value_queue_cpp queue{};
        queue.queue.add_point = [](void*, int32_t, double, int32_t* index) -> v3_result {
            if (index) *index = 0;
            return V3_OK;
        };
        static v3_param_value_queue* queueObject;
        queueObject = reinterpret_cast<v3_param_value_queue*>(&queue);
        v3_param_changes_cpp changes{};
        changes.changes.add_param_data = [](void*, const v3_param_id*, int32_t* index) -> v3_param_value_queue** {
            if (index) *index = 0;
            return &queueObject;
        };
        auto* outputChanges = reinterpret_cast<v3_param_changes*>(&changes);
        data.output_params = &outputChanges;
        float peak = 0;
        for (int block = 0; block < 48; ++block) {
            sendNote = block == 0;
            if (proc->process(processor, &data) != V3_OK) return 9;
            for (float sample : left) {
                if (!std::isfinite(sample)) return 10;
                peak = std::max(peak, std::abs(sample));
            }
        }
        std::printf("VST3: %.0f Hz, peak %.3f\n", rate, peak);
        if (peak < 0.001f || peak > 1.0f) return 11;
        proc->set_processing(processor, 0);
        comp.set_active(component, 0);
        v3_cpp_obj_unref(processor);
        v3_cpp_obj_terminate(component);
        v3_cpp_obj_unref(component);
    }
    v3_cpp_obj_unref(factory);
    exit();
    // Like a DAW, leave the initialized runtime mapped until process exit.
}
