// MIT. VST2 ABI layout from Sample Plugin SDK Screen Example, Kerem Kilic, 2026.
#pragma once
#include <cstdint>
struct Vst2Effect;
using Vst2Host = intptr_t (*)(Vst2Effect*, int32_t opcode, int32_t index, intptr_t value, void* ptr, float opt);
struct Vst2Effect {
    int32_t magic;
    intptr_t (*dispatcher)(Vst2Effect*, int32_t opcode, int32_t index, intptr_t value, void* ptr, float opt);
    void* process_accumulating;
    void (*set_parameter)(Vst2Effect*, int32_t index, float value);
    float (*get_parameter)(Vst2Effect*, int32_t index);
    int32_t programs, params, inputs, outputs, flags;
    intptr_t reserved1, reserved2;
    int32_t initial_delay, real_qualities, off_qualities;
    float io_ratio;
    void* object;
    void* user;
    int32_t unique_id, version;
    void (*process_replacing)(Vst2Effect*, float** inputs, float** outputs, int32_t frames);
    void (*process_double_replacing)(Vst2Effect*, double** inputs, double** outputs, int32_t frames);
    char future[56];
};
constexpr int32_t vst2_magic = ('V' << 24) | ('s' << 16) | ('t' << 8) | 'P';
constexpr int32_t vst2_can_replace = 1 << 4;
enum : int32_t { eff_open = 0, eff_close = 1, eff_get_param_label = 6, eff_get_param_display = 7, eff_get_param_name = 8,
                 eff_set_sample_rate = 10, eff_get_effect_name = 45, eff_get_vendor_string = 47, eff_get_product_string = 48,
                 eff_vendor_specific = 50, eff_can_do = 51 };
enum : int32_t { host_automate = 0, host_vendor_specific = 35, host_can_do = 37 };

