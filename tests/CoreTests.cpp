#include "Session.h"
#include "Motion.h"

#include <array>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace summit;

// Remains active in Release builds. Include the failing expression in ctest output.
#define CHECK(...) do { if (!(__VA_ARGS__)) throw std::runtime_error( \
    "CoreTests.cpp line " + std::to_string(__LINE__) + " failed: " #__VA_ARGS__); } while (false)

bool noOutput(const CC&) {
    throw std::runtime_error("unexpected MIDI output");
}

int parameter(std::string_view name) {
    const auto id = findParameter(name);
    CHECK(id >= 0);
    return id;
}

const int resonance = parameter("filter_resonance");
const int attack = parameter("amp_envelope_attack");
const int fm = parameter("fm_osc3_1_manual_amount");

void testWireFixtures() {
    // Independent examples from the Summit appendix and the firmware addendum p. 15.
    // A registry typo would otherwise cancel out during encode/decode round trips.
    struct Fixture {
        std::string_view id;
        int low, high;
        std::vector<CC> messages;
    };
    const Fixture examples[] = {
        {"oscillator_1_coarse", 0, 255, {{0xB0, 14, 77}, {0xB0, 46, 64}}},
        {"oscillator_1_fine", 28, 228, {{0xB0, 15, 77}, {0xB0, 47, 64}}},
        {"oscillator_1_lfo2_pitch", 1, 255, {{0xB0, 16, 77}, {0xB0, 48, 64}}},
        {"oscillator_2_coarse", 0, 255, {{0xB0, 17, 77}, {0xB0, 49, 64}}},
        {"oscillator_2_fine", 28, 228, {{0xB0, 18, 77}, {0xB0, 50, 64}}},
        {"oscillator_2_lfo2_pitch", 1, 255, {{0xB0, 19, 77}, {0xB0, 51, 64}}},
        {"oscillator_3_coarse", 0, 255, {{0xB0, 20, 77}, {0xB0, 52, 64}}},
        {"oscillator_3_fine", 28, 228, {{0xB0, 21, 77}, {0xB0, 53, 64}}},
        {"oscillator_3_lfo2_pitch", 1, 255, {{0xB0, 22, 77}, {0xB0, 54, 64}}},
        {"mixer_osc1", 0, 255, {{0xB0, 23, 77}, {0xB0, 55, 64}}},
        {"mixer_osc2", 0, 255, {{0xB0, 24, 77}, {0xB0, 56, 64}}},
        {"mixer_osc3", 0, 255, {{0xB0, 25, 77}, {0xB0, 57, 64}}},
        {"ring_1_2_level", 0, 255, {{0xB0, 26, 77}, {0xB0, 58, 64}}},
        {"noise_level", 0, 255, {{0xB0, 27, 77}, {0xB0, 59, 64}}},
        {"filter_lfo1_filter", 1, 255, {{0xB0, 28, 77}, {0xB0, 60, 64}}},
        {"filter_frequency", 0, 255, {{0xB0, 29, 77}, {0xB0, 61, 64}}},
        {"lfo_1_rate", 0, 255, {{0xB0, 30, 77}, {0xB0, 62, 64}}},
        {"lfo_2_rate", 0, 255, {{0xB0, 31, 77}, {0xB0, 63, 64}}},
        {"lfo_1_sync_rate", 0, 34, {{0xB0, 81, 29}}},
        {"lfo_2_sync_rate", 0, 34, {{0xB0, 84, 29}}},
        {"filter_modenv1_filter", 1, 127, {{0xB0, 78, 29}}},
        {"oscillator_1_modenv1_shape", 0, 127, {{0xB0, 119, 29}}},
        {"oscillator_2_modenv1_shape", 0, 127, {{0xB0, 40, 29}}},
        {"oscillator_3_modenv1_shape", 0, 127, {{0xB0, 72, 29}}},
        {"oscillator_1_lfo1_shape", 1, 127, {{0xB0, 33, 29}}},
        {"oscillator_2_lfo1_shape", 1, 127, {{0xB0, 41, 29}}},
        {"oscillator_3_lfo1_shape", 1, 127, {{0xB0, 73, 29}}},
        {"arp_clock_type", 0, 6, {{0xB0, 99, 0}, {0xB0, 98, 117}, {0xB0, 6, 6}}},
        {"arp_clock_octave", 0, 5, {{0xB0, 99, 0}, {0xB0, 98, 119}, {0xB0, 6, 5}}},
        {"delay_sync_time", 0, 18, {{0xB0, 99, 0}, {0xB0, 98, 94}, {0xB0, 6, 18}}},
        // Stock Summit 126.778 Value messages. The appendix calls LFO Repeats One Shot.
        {"lfo_1_mono_trigger", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 74}, {0xB0, 6, 1}}},
        {"lfo_1_fade_sync", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 73}, {0xB0, 6, 0}}},
        {"lfo_1_one_shot", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 75}, {0xB0, 6, 1}}},
        {"lfo_2_mono_trigger", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 83}, {0xB0, 6, 1}}},
        {"lfo_2_fade_sync", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 82}, {0xB0, 6, 0}}},
        {"lfo_2_one_shot", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 84}, {0xB0, 6, 1}}},
        {"arp_velocity_mode", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 124}, {0xB0, 6, 1}}},
        {"arp_chance", 10, 100, {{0xB0, 99, 25}, {0xB0, 98, 33}, {0xB0, 6, 99}}},
        {"pan_posn", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 51}, {0xB0, 6, 65}}},
        {"effects_routing", 0, 6, {{0xB0, 99, 0}, {0xB0, 98, 89}, {0xB0, 6, 1}}},
        {"chorus_phaser_flanger", 0, 2, {{0xB0, 99, 0}, {0xB0, 98, 115}, {0xB0, 6, 1}}},
        {"delay_lr_ratio", 0, 10, {{0xB0, 99, 0}, {0xB0, 98, 91}, {0xB0, 6, 1}}},
        {"lo_fi_delay_time_mode", 0, 4, {{0xB0, 99, 0}, {0xB0, 98, 98}, {0xB0, 6, 1}}},
        {"delay_type", 0, 2, {{0xB0, 99, 25}, {0xB0, 98, 44}, {0xB0, 6, 1}}},
        {"delay_output", 0, 1, {{0xB0, 99, 25}, {0xB0, 98, 45}, {0xB0, 6, 1}}},
        {"reverb_pre_delay", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 109}, {0xB0, 6, 41}}},
        {"lfo_3_rate", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 1}, {0xB0, 6, 127}}},
        {"lfo_4_rate", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 4}, {0xB0, 6, 127}}},
        {"fm_osc3_1_modenv_amount", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 14}, {0xB0, 6, 127}}},
        {"fm_osc3_1_lfo_amount", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 15}, {0xB0, 6, 127}}},
        {"fm_osc1_2_modenv_amount", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 18}, {0xB0, 6, 127}}},
        {"fm_osc1_2_lfo_amount", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 19}, {0xB0, 6, 127}}},
        {"fm_osc2_3_modenv_amount", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 22}, {0xB0, 6, 127}}},
        {"fm_osc2_3_lfo_amount", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 23}, {0xB0, 6, 127}}},
        {"voice_unison", 0, 4, {{0xB0, 99, 0}, {0xB0, 98, 3}, {0xB0, 6, 4}}},
        {"voice_unison_detune", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 4}, {0xB0, 6, 127}}},
        {"voice_spread", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 5}, {0xB0, 6, 127}}},
        {"pan_type", 0, 3, {{0xB0, 99, 0}, {0xB0, 98, 52}, {0xB0, 6, 3}}},
        {"voice_pre_glide", 52, 76, {{0xB0, 99, 0}, {0xB0, 98, 7}, {0xB0, 6, 76}}},
        {"mixer_patch_level", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 41}, {0xB0, 6, 127}}},
        {"filter_post_drive", 0, 127, {{0xB0, 36, 127}}},
        {"filter_divergence", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 48}, {0xB0, 6, 127}}},
        {"osc_common_diverge", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 9}, {0xB0, 6, 127}}},
        {"osc_common_drift", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 10}, {0xB0, 6, 127}}},
        {"select_tuning_table", 0, 16, {{0xB0, 99, 25}, {0xB0, 98, 6}, {0xB0, 6, 16}}},
        {"osc_common_noise_lpf", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 11}, {0xB0, 6, 127}}},
        {"oscillator_1_wave_more", 4, 63, {{0xB0, 99, 0}, {0xB0, 98, 15}, {0xB0, 6, 63}}},
        {"oscillator_1_fixed_note", 0, 88, {{0xB0, 99, 0}, {0xB0, 98, 19}, {0xB0, 6, 88}}},
        {"oscillator_1_bend_range", 40, 88, {{0xB0, 99, 0}, {0xB0, 98, 20}, {0xB0, 6, 88}}},
        {"oscillator_1_vsync", 0, 127, {{0xB0, 34, 127}}},
        {"oscillator_1_saw_density", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 17}, {0xB0, 6, 127}}},
        {"oscillator_1_saw_density_detune", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 18}, {0xB0, 6, 127}}},
        {"oscillator_2_wave_more", 4, 63, {{0xB0, 99, 0}, {0xB0, 98, 24}, {0xB0, 6, 63}}},
        {"oscillator_2_fixed_note", 0, 88, {{0xB0, 99, 0}, {0xB0, 98, 28}, {0xB0, 6, 88}}},
        {"oscillator_2_bend_range", 40, 88, {{0xB0, 99, 0}, {0xB0, 98, 29}, {0xB0, 6, 88}}},
        {"oscillator_2_vsync", 0, 127, {{0xB0, 42, 127}}},
        {"oscillator_2_saw_density", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 26}, {0xB0, 6, 127}}},
        {"oscillator_2_saw_density_detune", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 27}, {0xB0, 6, 127}}},
        {"oscillator_3_wave_more", 4, 63, {{0xB0, 99, 0}, {0xB0, 98, 33}, {0xB0, 6, 63}}},
        {"oscillator_3_fixed_note", 0, 88, {{0xB0, 99, 0}, {0xB0, 98, 37}, {0xB0, 6, 88}}},
        {"oscillator_3_bend_range", 40, 88, {{0xB0, 99, 0}, {0xB0, 98, 38}, {0xB0, 6, 88}}},
        {"oscillator_3_vsync", 0, 127, {{0xB0, 44, 127}}},
        {"oscillator_3_saw_density", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 35}, {0xB0, 6, 127}}},
        {"oscillator_3_saw_density_detune", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 36}, {0xB0, 6, 127}}},
        {"amp_envelope_velocity", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 55}, {0xB0, 6, 127}}},
        {"amp_envelope_trigger", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 56}, {0xB0, 6, 1}}},
        {"mod_envelope_1_velocity", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 60}, {0xB0, 6, 127}}},
        {"mod_envelope_1_trigger", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 61}, {0xB0, 6, 1}}},
        {"mod_envelope_2_velocity", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 64}, {0xB0, 6, 127}}},
        {"mod_envelope_2_trigger", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 65}, {0xB0, 6, 1}}},
        {"lfo_1_phase", 0, 120, {{0xB0, 99, 0}, {0xB0, 98, 70}, {0xB0, 6, 120}}},
        {"lfo_1_slew", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 71}, {0xB0, 6, 127}}},
        {"lfo_1_fade_in_out", 0, 3, {{0xB0, 99, 0}, {0xB0, 98, 72}, {0xB0, 6, 3}}},
        {"lfo_1_common", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 76}, {0xB0, 6, 1}}},
        {"lfo_2_phase", 0, 120, {{0xB0, 99, 0}, {0xB0, 98, 79}, {0xB0, 6, 120}}},
        {"lfo_2_slew", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 80}, {0xB0, 6, 127}}},
        {"lfo_2_fade_in_out", 0, 3, {{0xB0, 99, 0}, {0xB0, 98, 81}, {0xB0, 6, 3}}},
        {"lfo_2_common", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 85}, {0xB0, 6, 1}}},
        {"animate_1_att", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 34}, {0xB0, 6, 127}}},
        {"animate_1_rel", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 35}, {0xB0, 6, 127}}},
        {"animate_2_att", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 36}, {0xB0, 6, 127}}},
        {"animate_2_rel", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 37}, {0xB0, 6, 127}}},
        {"lfo_3_phase", 0, 120, {{0xB0, 99, 25}, {0xB0, 98, 38}, {0xB0, 6, 120}}},
        {"lfo_3_slew", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 39}, {0xB0, 6, 127}}},
        {"lfo_3_fade_time", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 40}, {0xB0, 6, 127}}},
        {"lfo_4_phase", 0, 120, {{0xB0, 99, 25}, {0xB0, 98, 41}, {0xB0, 6, 120}}},
        {"lfo_4_slew", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 42}, {0xB0, 6, 127}}},
        {"lfo_4_fade_time", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 43}, {0xB0, 6, 127}}},
        {"arp_clock_swing", 20, 80, {{0xB0, 99, 0}, {0xB0, 98, 120}, {0xB0, 6, 80}}},
        {"arp_clock_sync_rate", 0, 18, {{0xB0, 99, 0}, {0xB0, 98, 116}, {0xB0, 6, 18}}},
        {"arp_clock_key_sync", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 123}, {0xB0, 6, 1}}},
        {"mixer_wet_level", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 44}, {0xB0, 6, 127}}},
        {"mixer_dry_level", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 43}, {0xB0, 6, 127}}},
        {"chorus_mod_depth", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 112}, {0xB0, 6, 127}}},
        {"chorus_feedback", 0, 127, {{0xB0, 107, 127}}},
        {"chorus_lp", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 113}, {0xB0, 6, 127}}},
        {"chorus_hp", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 114}, {0xB0, 6, 127}}},
        {"delay_lp_damp", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 95}, {0xB0, 6, 127}}},
        {"delay_hp_damp", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 96}, {0xB0, 6, 127}}},
        {"delay_slew_rate", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 97}, {0xB0, 6, 127}}},
        {"delay_width", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 92}, {0xB0, 6, 127}}},
        {"reverb_damping_lp", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 102}, {0xB0, 6, 127}}},
        {"reverb_damping_hp", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 103}, {0xB0, 6, 127}}},
        {"reverb_size", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 104}, {0xB0, 6, 127}}},
        {"reverb_mod", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 105}, {0xB0, 6, 127}}},
        {"reverb_mod_rate", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 106}, {0xB0, 6, 127}}},
        {"reverb_low_pass", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 107}, {0xB0, 6, 127}}},
        {"reverb_high_pass", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 108}, {0xB0, 6, 127}}},
        {"fm_osc3_1_source", 0, 2, {{0xB0, 99, 25}, {0xB0, 98, 12}, {0xB0, 6, 2}}},
        {"fm_osc1_2_source", 0, 2, {{0xB0, 99, 25}, {0xB0, 98, 16}, {0xB0, 6, 2}}},
        {"fm_osc2_3_source", 0, 2, {{0xB0, 99, 25}, {0xB0, 98, 20}, {0xB0, 6, 2}}},
        {"amp_envelope_loop", 0, 1, {{0xB0, 99, 25}, {0xB0, 98, 27}, {0xB0, 6, 1}}},
        {"mod_envelope_1_loop", 0, 1, {{0xB0, 99, 25}, {0xB0, 98, 28}, {0xB0, 6, 1}}},
        {"mod_envelope_2_loop", 0, 1, {{0xB0, 99, 25}, {0xB0, 98, 29}, {0xB0, 6, 1}}},
        {"lfo_3_4_select", 0, 1, {{0xB0, 99, 25}, {0xB0, 98, 24}, {0xB0, 6, 1}}},
        {"lfo_3_wave", 0, 3, {{0xB0, 99, 25}, {0xB0, 98, 0}, {0xB0, 6, 3}}},
        {"lfo_4_wave", 0, 3, {{0xB0, 99, 25}, {0xB0, 98, 3}, {0xB0, 6, 3}}},
        {"lfo_3_sync", 0, 1, {{0xB0, 99, 25}, {0xB0, 98, 25}, {0xB0, 6, 1}}},
        {"lfo_4_sync", 0, 1, {{0xB0, 99, 25}, {0xB0, 98, 26}, {0xB0, 6, 1}}},
        {"amp_envelope_delay", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 30}, {0xB0, 6, 127}}},
        {"amp_envelope_hold", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 57}, {0xB0, 6, 127}}},
        {"amp_envelope_repeats", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 58}, {0xB0, 6, 127}}},
        {"mod_envelope_1_delay", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 31}, {0xB0, 6, 127}}},
        {"mod_envelope_1_hold", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 62}, {0xB0, 6, 127}}},
        {"mod_envelope_1_repeats", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 63}, {0xB0, 6, 127}}},
        {"mod_envelope_2_delay", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 32}, {0xB0, 6, 127}}},
        {"mod_envelope_2_hold", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 66}, {0xB0, 6, 127}}},
        {"mod_envelope_2_repeats", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 67}, {0xB0, 6, 127}}},
        {"osc_common_noise_hpf", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 12}, {0xB0, 6, 127}}},
        {"osc_common_key_sync", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 13}, {0xB0, 6, 1}}},
        {"filter_dual_shape", 0, 8, {{0xB0, 99, 25}, {0xB0, 98, 9}, {0xB0, 6, 8}}},
        {"filter_separation", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 10}, {0xB0, 6, 127}}},
        {"voice_audio_input", 0, 2, {{0xB0, 99, 25}, {0xB0, 98, 11}, {0xB0, 6, 2}}},
        {"lfo_3_sync_rate", 0, 34, {{0xB0, 99, 25}, {0xB0, 98, 2}, {0xB0, 6, 34}}},
        {"lfo_4_sync_rate", 0, 34, {{0xB0, 99, 25}, {0xB0, 98, 5}, {0xB0, 6, 34}}},
        {"fx_mod_matrix_selection", 0, 3, {{0xB0, 99, 25}, {0xB0, 98, 8}, {0xB0, 6, 3}}},
        {"mod_matrix_selection", 0, 15, {{0xB0, 99, 0}, {0xB0, 98, 125}, {0xB0, 6, 15}}},
        {"voice_mode", 0, 4, {{0xB0, 99, 0}, {0xB0, 98, 2}, {0xB0, 6, 4}}},
        {"voice_keyboard_octave", 61, 67, {{0xB0, 99, 0}, {0xB0, 98, 6}, {0xB0, 6, 67}}},
        {"oscillator_1_range", 63, 66, {{0xB0, 3, 66}}},
        {"oscillator_2_range", 63, 66, {{0xB0, 37, 66}}},
        {"oscillator_3_range", 63, 66, {{0xB0, 65, 66}}},
        {"oscillator_1_wave", 0, 4, {{0xB0, 99, 0}, {0xB0, 98, 14}, {0xB0, 6, 4}}},
        {"oscillator_2_wave", 0, 4, {{0xB0, 99, 0}, {0xB0, 98, 23}, {0xB0, 6, 4}}},
        {"oscillator_3_wave", 0, 4, {{0xB0, 99, 0}, {0xB0, 98, 32}, {0xB0, 6, 4}}},
        {"oscillator_1_shape_source", 0, 2, {{0xB0, 99, 0}, {0xB0, 98, 16}, {0xB0, 6, 2}}},
        {"oscillator_2_shape_source", 0, 2, {{0xB0, 99, 0}, {0xB0, 98, 25}, {0xB0, 6, 2}}},
        {"oscillator_3_shape_source", 0, 2, {{0xB0, 99, 0}, {0xB0, 98, 34}, {0xB0, 6, 2}}},
        {"filter_slope", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 45}, {0xB0, 6, 1}}},
        {"chorus_type", 0, 2, {{0xB0, 99, 0}, {0xB0, 98, 111}, {0xB0, 6, 2}}},
        {"filter_shape", 0, 2, {{0xB0, 99, 0}, {0xB0, 98, 46}, {0xB0, 6, 2}}},
        {"filter_env_select", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 47}, {0xB0, 6, 1}}},
        {"mod_envelope_select", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 59}, {0xB0, 6, 1}}},
        {"lfo_1_range", 0, 2, {{0xB0, 99, 0}, {0xB0, 98, 68}, {0xB0, 6, 2}}},
        {"lfo_2_range", 0, 2, {{0xB0, 83, 2}}},
        {"lfo_1_wave", 0, 3, {{0xB0, 99, 0}, {0xB0, 98, 69}, {0xB0, 6, 3}}},
        {"lfo_2_wave", 0, 3, {{0xB0, 99, 0}, {0xB0, 98, 78}, {0xB0, 6, 3}}},
        {"effects_master_bypass", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 88}, {0xB0, 6, 1}}},
        {"delay_sync", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 93}, {0xB0, 6, 1}}},
        {"reverb_type", 0, 2, {{0xB0, 99, 0}, {0xB0, 98, 101}, {0xB0, 6, 2}}},
        {"arp_clock_on", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 121}, {0xB0, 6, 1}}},
        {"arp_clock_key_latch", 0, 1, {{0xB0, 99, 0}, {0xB0, 98, 122}, {0xB0, 6, 1}}},
        {"animate_1_hold", 0, 1, {{0xB0, 114, 1}}},
        {"animate_2_hold", 0, 1, {{0xB0, 115, 1}}},
        {"mod_envelope_1_attack", 0, 127, {{0xB0, 90, 127}}},
        {"mod_envelope_1_decay", 0, 127, {{0xB0, 91, 127}}},
        {"mod_envelope_1_sustain", 0, 127, {{0xB0, 92, 127}}},
        {"mod_envelope_1_release", 0, 127, {{0xB0, 93, 127}}},
        {"mod_envelope_2_attack", 0, 127, {{0xB0, 94, 127}}},
        {"mod_envelope_2_decay", 0, 127, {{0xB0, 95, 127}}},
        {"mod_envelope_2_sustain", 0, 127, {{0xB0, 117, 127}}},
        {"mod_envelope_2_release", 0, 127, {{0xB0, 103, 127}}},
        {"filter_resonance", 0, 127, {{0xB0, 79, 42}}},
        {"filter_overdrive", 0, 127, {{0xB0, 80, 43}}},
        {"filter_key_tracking", 0, 127, {{0xB0, 75, 44}}},
        {"filter_ampenv_filter", 1, 127, {{0xB0, 77, 54}}},
        {"amp_envelope_attack", 0, 127, {{0xB0, 86, 45}}},
        {"amp_envelope_decay", 0, 127, {{0xB0, 87, 46}}},
        {"amp_envelope_sustain", 0, 127, {{0xB0, 88, 47}}},
        {"amp_envelope_release", 0, 127, {{0xB0, 89, 48}}},
        {"fm_osc3_1_manual_amount", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 13}, {0xB0, 6, 49}}},
        {"fm_osc1_2_manual_amount", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 17}, {0xB0, 6, 50}}},
        {"fm_osc2_3_manual_amount", 0, 127, {{0xB0, 99, 25}, {0xB0, 98, 21}, {0xB0, 6, 51}}},
        {"glide_on", 0, 1, {{0xB0, 35, 1}}},
        {"glide_time", 0, 127, {{0xB0, 5, 60}}},
        {"arp_clock_rhythm", 0, 32, {{0xB0, 99, 0}, {0xB0, 98, 118}, {0xB0, 6, 31}}},
        {"arp_clock_gate", 0, 127, {{0xB0, 116, 50}}},
        {"oscillator_1_modenv2_pitch", 1, 127, {{0xB0, 9, 55}}},
        {"oscillator_2_modenv2_pitch", 1, 127, {{0xB0, 38, 55}}},
        {"oscillator_3_modenv2_pitch", 1, 127, {{0xB0, 43, 55}}},
        {"oscillator_1_manual_shape", 0, 127, {{0xB0, 12, 99}}},
        {"oscillator_2_manual_shape", 0, 127, {{0xB0, 39, 99}}},
        {"oscillator_3_manual_shape", 0, 127, {{0xB0, 71, 99}}},
        {"mixer_vca_gain", 0, 127, {{0xB0, 99, 0}, {0xB0, 98, 42}, {0xB0, 6, 72}}},
        {"filter_osc3_filter", 0, 127, {{0xB0, 76, 60}}},
        {"lfo_1_fade_time", 0, 127, {{0xB0, 82, 60}}},
        {"lfo_2_fade_time", 0, 127, {{0xB0, 85, 60}}},
        {"distortion_level", 0, 127, {{0xB0, 104, 15}}},
        {"chorus_level", 0, 127, {{0xB0, 105, 48}}},
        {"chorus_rate", 0, 127, {{0xB0, 118, 61}}},
        {"delay_time", 0, 127, {{0xB0, 109, 77}}},
        {"delay_level", 0, 127, {{0xB0, 108, 46}}},
        {"delay_feedback", 0, 127, {{0xB0, 110, 38}}},
        {"mod_matrix_1_source1", 0, 22, {{0xB0, 99, 1}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_1_source2", 0, 22, {{0xB0, 99, 1}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_1_depth", 0, 127, {{0xB0, 99, 1}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_1_destination", 0, 36, {{0xB0, 99, 1}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_2_source1", 0, 22, {{0xB0, 99, 2}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_2_source2", 0, 22, {{0xB0, 99, 2}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_2_depth", 0, 127, {{0xB0, 99, 2}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_2_destination", 0, 36, {{0xB0, 99, 2}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_3_source1", 0, 22, {{0xB0, 99, 3}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_3_source2", 0, 22, {{0xB0, 99, 3}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_3_depth", 0, 127, {{0xB0, 99, 3}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_3_destination", 0, 36, {{0xB0, 99, 3}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_4_source1", 0, 22, {{0xB0, 99, 4}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_4_source2", 0, 22, {{0xB0, 99, 4}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_4_depth", 0, 127, {{0xB0, 99, 4}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_4_destination", 0, 36, {{0xB0, 99, 4}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_5_source1", 0, 22, {{0xB0, 99, 5}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_5_source2", 0, 22, {{0xB0, 99, 5}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_5_depth", 0, 127, {{0xB0, 99, 5}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_5_destination", 0, 36, {{0xB0, 99, 5}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_6_source1", 0, 22, {{0xB0, 99, 6}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_6_source2", 0, 22, {{0xB0, 99, 6}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_6_depth", 0, 127, {{0xB0, 99, 6}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_6_destination", 0, 36, {{0xB0, 99, 6}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_7_source1", 0, 22, {{0xB0, 99, 7}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_7_source2", 0, 22, {{0xB0, 99, 7}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_7_depth", 0, 127, {{0xB0, 99, 7}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_7_destination", 0, 36, {{0xB0, 99, 7}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_8_source1", 0, 22, {{0xB0, 99, 8}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_8_source2", 0, 22, {{0xB0, 99, 8}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_8_depth", 0, 127, {{0xB0, 99, 8}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_8_destination", 0, 36, {{0xB0, 99, 8}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_9_source1", 0, 22, {{0xB0, 99, 9}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_9_source2", 0, 22, {{0xB0, 99, 9}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_9_depth", 0, 127, {{0xB0, 99, 9}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_9_destination", 0, 36, {{0xB0, 99, 9}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_10_source1", 0, 22, {{0xB0, 99, 10}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_10_source2", 0, 22, {{0xB0, 99, 10}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_10_depth", 0, 127, {{0xB0, 99, 10}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_10_destination", 0, 36, {{0xB0, 99, 10}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_11_source1", 0, 22, {{0xB0, 99, 11}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_11_source2", 0, 22, {{0xB0, 99, 11}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_11_depth", 0, 127, {{0xB0, 99, 11}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_11_destination", 0, 36, {{0xB0, 99, 11}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_12_source1", 0, 22, {{0xB0, 99, 12}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_12_source2", 0, 22, {{0xB0, 99, 12}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_12_depth", 0, 127, {{0xB0, 99, 12}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_12_destination", 0, 36, {{0xB0, 99, 12}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_13_source1", 0, 22, {{0xB0, 99, 13}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_13_source2", 0, 22, {{0xB0, 99, 13}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_13_depth", 0, 127, {{0xB0, 99, 13}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_13_destination", 0, 36, {{0xB0, 99, 13}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_14_source1", 0, 22, {{0xB0, 99, 14}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_14_source2", 0, 22, {{0xB0, 99, 14}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_14_depth", 0, 127, {{0xB0, 99, 14}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_14_destination", 0, 36, {{0xB0, 99, 14}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_15_source1", 0, 22, {{0xB0, 99, 15}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_15_source2", 0, 22, {{0xB0, 99, 15}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_15_depth", 0, 127, {{0xB0, 99, 15}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_15_destination", 0, 36, {{0xB0, 99, 15}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"mod_matrix_16_source1", 0, 22, {{0xB0, 99, 16}, {0xB0, 98, 0}, {0xB0, 6, 14}}},
        {"mod_matrix_16_source2", 0, 22, {{0xB0, 99, 16}, {0xB0, 98, 1}, {0xB0, 6, 19}}},
        {"mod_matrix_16_depth", 0, 127, {{0xB0, 99, 16}, {0xB0, 98, 2}, {0xB0, 6, 87}}},
        {"mod_matrix_16_destination", 0, 36, {{0xB0, 99, 16}, {0xB0, 98, 3}, {0xB0, 6, 18}}},
        {"fx_mod_matrix_1_source1", 0, 15, {{0xB0, 99, 17}, {0xB0, 98, 0}, {0xB0, 6, 7}}},
        {"fx_mod_matrix_1_source2", 0, 15, {{0xB0, 99, 17}, {0xB0, 98, 1}, {0xB0, 6, 8}}},
        {"fx_mod_matrix_1_depth", 0, 127, {{0xB0, 99, 17}, {0xB0, 98, 2}, {0xB0, 6, 65}}},
        {"fx_mod_matrix_1_destination", 0, 11, {{0xB0, 99, 17}, {0xB0, 98, 3}, {0xB0, 6, 11}}},
        {"fx_mod_matrix_2_source1", 0, 15, {{0xB0, 99, 18}, {0xB0, 98, 0}, {0xB0, 6, 7}}},
        {"fx_mod_matrix_2_source2", 0, 15, {{0xB0, 99, 18}, {0xB0, 98, 1}, {0xB0, 6, 8}}},
        {"fx_mod_matrix_2_depth", 0, 127, {{0xB0, 99, 18}, {0xB0, 98, 2}, {0xB0, 6, 65}}},
        {"fx_mod_matrix_2_destination", 0, 11, {{0xB0, 99, 18}, {0xB0, 98, 3}, {0xB0, 6, 11}}},
        {"fx_mod_matrix_3_source1", 0, 15, {{0xB0, 99, 19}, {0xB0, 98, 0}, {0xB0, 6, 7}}},
        {"fx_mod_matrix_3_source2", 0, 15, {{0xB0, 99, 19}, {0xB0, 98, 1}, {0xB0, 6, 8}}},
        {"fx_mod_matrix_3_depth", 0, 127, {{0xB0, 99, 19}, {0xB0, 98, 2}, {0xB0, 6, 65}}},
        {"fx_mod_matrix_3_destination", 0, 11, {{0xB0, 99, 19}, {0xB0, 98, 3}, {0xB0, 6, 11}}},
        {"fx_mod_matrix_4_source1", 0, 15, {{0xB0, 99, 20}, {0xB0, 98, 0}, {0xB0, 6, 7}}},
        {"fx_mod_matrix_4_source2", 0, 15, {{0xB0, 99, 20}, {0xB0, 98, 1}, {0xB0, 6, 8}}},
        {"fx_mod_matrix_4_depth", 0, 127, {{0xB0, 99, 20}, {0xB0, 98, 2}, {0xB0, 6, 65}}},
        {"fx_mod_matrix_4_destination", 0, 11, {{0xB0, 99, 20}, {0xB0, 98, 3}, {0xB0, 6, 11}}},
        {"reverb_time", 0, 127, {{0xB0, 113, 27}}},
        {"reverb_level", 0, 127, {{0xB0, 112, 63}}}
    };
    std::set<int> covered;
    for (const auto& f : examples) {
        const int id = parameter(f.id);
        const auto& p = registry[id];
        CHECK(writable(id) && p.low == f.low && p.high == f.high);
        const int example=f.messages.size()==2 ? 155 : f.messages.back()[2];
        CHECK(p.kind==Kind::pair || p.control==Control::alternate || f.id=="arp_clock_type" ||
              f.id=="arp_clock_octave" || p.verification == "officially_documented" || f.id=="filter_shape" || f.id=="chorus_type"
              || (p.source=="summit_2_2_stock" && p.caveat=="firmware_emulation" && p.verification=="hardware_verification_required")
              || (p.caveat=="community_mapping" && p.verification=="hardware_verification_required"));
        CHECK(encode(id, 1, example) == f.messages);
        const bool signedDepth = (p.control==Control::matrix && f.id.ends_with("_depth"))
            || f.id.ends_with("_velocity") || f.id.ends_with("_bend_range")
            || f.id=="voice_pre_glide" || f.id=="pan_posn" || f.id=="filter_separation" || f.id=="chorus_feedback"
            || f.id=="voice_keyboard_octave" || f.id == "filter_ampenv_filter" || f.id.ends_with("_modenv2_pitch")
            || f.id.ends_with("_manual_shape") || f.id.ends_with("_modenv1_shape")
            || f.id.ends_with("_lfo1_shape") || f.id=="filter_modenv1_filter";
        const bool bipolarPair=f.id.ends_with("_coarse") || f.id.ends_with("_fine") ||
            f.id.ends_with("_lfo2_pitch") || f.id=="filter_lfo1_filter";
        for (int raw=f.low; raw<=f.high; ++raw)
            CHECK(p.display(raw)==raw-(bipolarPair ? 128 : signedDepth ? 64 : (f.id=="mod_matrix_selection" || f.id=="fx_mod_matrix_selection") ? -1 : 0));
        Session route;
        route.configure({true,1,2,3},false,true,true,0);
        route.enable(true);
        CHECK(route.edit(Part::b,id,example,1));
        auto expected=f.messages;
        for (auto& cc:expected) cc[0]=0xB2;
        std::vector<CC> sent;
        route.tick(2,[&](CC cc){sent.push_back(cc); return true;});
        CHECK(sent==expected);
        for (auto cc:sent) route.receive(cc,3);
        CHECK(route.get(Part::b,id).live==example && !route.get(Part::a,id).live);
        route.tick(100,noOutput);
        CHECK(covered.insert(id).second);
    }
    CHECK(covered.size() == editorIds.size());
    CHECK(covered == std::set<int>(editorIds.begin(), editorIds.end()));
    for (std::size_t i = 0; i < registry.size(); ++i) {
        const int id = static_cast<int>(i);
        CHECK(parameter(registry[i].id) == id);
        CHECK(writable(id) == covered.contains(id));
        if (!writable(id))
            CHECK(encode(id, 1, registry[i].low).empty());
    }
    CHECK(encode(-1, 1, 0).empty());
    CHECK(encode(static_cast<int>(registry.size()), 1, 0).empty());
    const auto& depth = registry[parameter("filter_ampenv_filter")];
    CHECK(depth.display(1) == -63 && depth.display(54) == -10);
    CHECK(depth.display(64) == 0 && depth.display(127) == 63);
    const int glide = parameter("glide_on");
    CHECK(registry[glide].control == Control::toggle && encode(glide, 1, 127).empty());
    CHECK(hex(CC{0xB0, 77, 54}) == "B0 4D 36");
}

void testRoundTrips() {
    Decoder decoder;
    TimeMs now = 0;
    for (const int id : editorIds) {
        const auto& p = registry[id];
        CHECK(encode(id, 0, p.low).empty() && encode(id, 17, p.low).empty());
        CHECK(encode(id, 1, p.low - 1).empty() && encode(id, 1, p.high + 1).empty());
        for (const int channel : {1, 16}) {
            for (int raw = p.low; raw <= p.high; ++raw) {
                const auto messages = encode(id, channel, raw);
                CHECK(messages.size() == (p.kind == Kind::cc ? 1u : p.kind==Kind::pair ? 2u : 3u));
                Decoded decoded;
                for (const auto& message : messages) {
                    CHECK(message[0] == 0xB0 + channel - 1);
                    decoded = decoder.decode(message, ++now);
                }
                CHECK(decoded.type == (p.kind == Kind::cc ? Event::cc : p.kind==Kind::pair ? Event::pair : Event::nrpn));
                CHECK(decoded.index == id && decoded.value == raw && decoded.channel == channel);
            }
        }
    }
}

void testDecoder() {
    Decoder d;
    TimeMs now = 0;
    auto read = [&](const Bytes& raw) { return d.decode(raw, ++now); };
    const Bytes malformed[] = {{}, {0x01}, {0xB0}, {0xB0, 77}, {0xB0, 79, 128},
                               {0xC0, 0, 1}, {0xF0, 0x7D}, {0xF0, 0x90, 0xF7}, {0xF7}};
    for (const auto& bytes : malformed)
        CHECK(read(bytes).type == Event::invalid);
    CHECK(read({0xF0, 0x7D, 0, 0xF7}).type == Event::sysex);
    CHECK(read({0xB1, 0, 1}).type == Event::bank);
    CHECK(read({0xB1, 32, 2}).type == Event::bank);
    CHECK(read({0xB1, 32, 3}).text.find("select C") != std::string::npos);
    CHECK(read({0xB1, 32, 0}).text.find("select") == std::string::npos);
    CHECK(read({0xC1, 127}).type == Event::program);
    CHECK(read({0xB1, 2, 1}).index == -1);
    CHECK(read({0xF8}).type == Event::other);

    // Assemble only halves from the same channel, controller pair and recent time.
    const auto first = read({0xB0, 29, 7});
    CHECK(first.type == Event::pair && first.value == -1);
    CHECK(first.index == parameter("filter_frequency"));
    CHECK(read({0xB1, 61, 64}).value == -1);
    CHECK(read({0xB0, 60, 22}).value == -1);
    CHECK(read({0xB0, 61, 64}).value == 15); // 7 MSB with the extra bit set
    CHECK(read({0xB1, 29, 2}).value == 5);
    CHECK(read({0xB0, 29, 3}).value == -1);
    now += 101;
    CHECK(read({0xB0, 61, 1}).value == -1);
    d.clear();
    CHECK(read({0xB0, 29, 4}).value == -1);

    auto select = [&] {
        CHECK(read({0xB0, 99, 25}).type == Event::selector);
        CHECK(read({0xB0, 98, 13}).type == Event::selector);
    };
    CHECK(read({0xB0, 98, 13}).type == Event::selector);
    CHECK(read({0xB0, 6, 1}).type != Event::nrpn);
    select();
    CHECK(read({0xB1, 6, 2}).type != Event::nrpn);
    CHECK(read({0xB0, 6, 3}).index == fm);
    CHECK(read({0xB0, 38, 5}).index == parameter("oscillator_2_modenv2_pitch"));
    CHECK(read({0xB0, 99, 25}).type == Event::selector);
    CHECK(read({0xB0, 6, 4}).type != Event::nrpn);
    const Bytes cancel[] = {{0xB0, 100, 0}, {0xB0, 101, 0}, {0xB0, 121, 0}, {0xC0, 1}, {0xFF}};
    for (const auto& reset : cancel) {
        select();
        read(reset);
        CHECK(read({0xB0, 6, 5}).type != Event::nrpn);
    }
    select();
    now += 501;
    CHECK(read({0xB0, 6, 9}).type != Event::nrpn);
    read({0xB0, 99, 127});
    read({0xB0, 98, 127});
    CHECK(read({0xB0, 6, 10}).type != Event::nrpn);
    read({0xB0, 99, 65});
    read({0xB0, 98, 111});
    auto unknown = read({0xB0, 6, 42});
    CHECK(unknown.type == Event::nrpn && unknown.index == -1);
}

void testSimulation() {
    Session s;
    constexpr auto part = Part::single;
    s.configure({}, true, true, false, 0);
    s.delayMs = 75;
    CHECK(s.simulated && s.connected && s.armed && s.program == 0);
    TimeMs t = 100;
    for (const int id : editorIds) {
        const auto& p = registry[id];
        const auto& state = s.get(part, id);
        CHECK(s.canEdit(part, id) && !s.canEdit(Part::a, id));
        CHECK(state.live && p.accepts(*state.live));
        const int initial = *state.live;
        CHECK(state.reference == initial && state.stored == initial && !state.modified());
        CHECK(!state.physical && !state.init && !state.pending);
        CHECK(!s.edit(part, id, initial, t));
        const int changed = initial == p.low ? p.high : p.low;
        CHECK(s.edit(part, id, changed, t + 1));
        CHECK(!s.edit(part, id, changed, t + 2));
        CHECK(state.pending == changed && !state.dispatched && state.live == initial);
        s.tick(t + 3, noOutput);
        CHECK(state.pending == changed && state.dispatched);
        s.tick(t + 77, noOutput);
        CHECK(state.live == initial && !state.modified());
        s.tick(t + 78, noOutput);
        CHECK(!state.pending && !state.dispatched && state.live == changed);
        CHECK(state.modified() && state.reference == initial && !state.physical);
        CHECK(s.restore(part, id, t + 79));
        s.tick(t + 80, noOutput);
        s.tick(t + 155, noOutput);
        CHECK(state.live == initial && state.restored && !state.modified());
        s.simulateMove(part, id, changed, t + 156);
        CHECK(state.live == changed && state.physical == changed && state.modified());
        CHECK(state.reference == initial && state.stored == initial && !state.init);
        s.baseline(part);
        CHECK(state.reference == changed && !state.modified() && state.stored == initial);
        t += 200;
    }
    CHECK(s.exportLog().find("SIM OUT") != std::string::npos);
    s.simulatePatch(42, ++t);
    CHECK(s.program == 42 && s.armed);
    for (const int id : editorIds) {
        const auto& state = s.get(part, id);
        CHECK(state.live && state.reference == state.live && state.stored == state.live);
        CHECK(!state.physical && !state.init && !state.pending && !state.modified());
    }
    // A delayed simulated reply must never cross a program change.
    const int raw = s.get(part, resonance).live == 0 ? 1 : 0;
    CHECK(s.edit(part, resonance, raw, ++t));
    s.tick(++t, noOutput);
    s.simulatePatch(1, ++t);
    const auto after = s.get(part, resonance).live;
    s.tick(t + 1000, noOutput);
    CHECK(s.get(part, resonance).live == after && !s.get(part, resonance).pending);
}

void testLocalControls() {
    Session s;
    s.configure({true,1,2,3},true,true,true,0);
    auto name=s.patchName;
    CHECK(!name.empty());
    s.simulatePatch(1,1);
    CHECK(!s.patchName.empty() && s.patchName!=name);
    int count=0;
    for (auto id:controlIds) {
        const auto& p=registry[id];
        if (!p.localOnly()) continue;
        ++count;
        CHECK(!writable(id) && p.first==-1 && p.second==-1);
        auto& state=s.get(Part::a,id);
        if (p.id=="local_master") {
            CHECK(!state.value() && !state.reference);
            CHECK(s.edit(Part::a,id,42,1));
            s.baseline(Part::a);
        }
        CHECK(state.local && state.reference==state.local && !state.live && !state.stored);
        const auto b=s.get(Part::b,id).local;
        for (int v=p.low;v<=p.high;++v) {
            CHECK(encode(id,1,v).empty());
            s.edit(Part::a,id,v,2);
            CHECK(state.local==v && !state.pending && !state.live);
        }
        CHECK(!s.edit(Part::a,id,p.high+1,3) && !s.edit(Part::a,id,p.low-1,4));
        if (!state.modified()) CHECK(s.edit(Part::a,id,p.low,5));
        CHECK(s.restore(Part::a,id,6) && !state.modified());
        CHECK(s.get(Part::b,id).local==b);
    }
    CHECK(count==2);
    s.configure({},false,true,true,7);
    CHECK(s.patchName.empty());
    s.patchName="My patch";
    s.enable(true);
    for (auto id:controlIds) if (registry[id].localOnly()) {
        CHECK(!s.get(Part::single,id).value());
        CHECK(s.edit(Part::single,id,registry[id].low,8)==(registry[id].id!="local_master"));
        if (registry[id].id=="local_master") CHECK(!s.get(Part::single,id).value());
        s.tick(50,noOutput);
        CHECK(!s.get(Part::single,id).live);
    }
    s.receive(Bytes{0xc0,2},60);
    CHECK(s.patchName.empty());
    for (auto id:controlIds) CHECK(!s.get(Part::single,id).value());
}

void testHardwareQueue() {
    // The injected output only collects bytes. These tests never open a MIDI device.
    Session s;
    constexpr auto part = Part::single;
    const auto& state = s.get(part, resonance);
    std::vector<CC> sent;
    auto output = [&](const CC& message) { sent.push_back(message); return true; };
    s.configure({}, false, false, false, 0);
    s.enable(true);
    s.receive(CC{0xB0, 79, 20}, 1);
    CHECK(!s.armed && !state.live && !s.edit(part, resonance, 42, 2));
    s.configure({}, false, true, false, 3);
    CHECK(!s.armed && !s.edit(part, resonance, 42, 4));
    s.enable(true);
    CHECK(!s.canEdit(part, fm) && !s.edit(part, fm, 42, 5));
    CHECK(!s.canEdit(part, parameter("select_tuning_table")));
    CHECK(s.canEdit(part, parameter("filter_frequency")));
    CHECK(!s.edit(Part::a, resonance, 10, 6));
    CHECK(!s.restore(part, resonance, 7));
    s.receive(CC{0xB0, 79, 20}, 8);
    CHECK(state.live == 20 && !state.reference && !state.physical && !state.stored && !state.init);
    s.baseline(part);
    s.receive(CC{0xB0, 79, 30}, 9);
    CHECK(state.reference == 20 && state.live == 30 && state.modified());
    s.tick(10, noOutput);
    CHECK(s.edit(part, resonance, 41, 11) && s.edit(part, resonance, 42, 12));
    CHECK(!s.edit(part, resonance, 42, 13));
    CHECK(s.edit(part, attack, 73, 14));
    s.baseline(part);
    CHECK(state.reference == 20 && state.pending == 42);
    s.receive(CC{0xB0, 79, 39}, 10); // Late arrival recorded before this edit
    CHECK(state.live == 30 && state.pending == 42);
    s.tick(15, output);
    s.tick(34, output);
    CHECK(sent == std::vector<CC>{{0xB0, 79, 42}});
    s.tick(35, output);
    CHECK(sent == std::vector<CC>{{0xB0, 79, 42}, {0xB0, 86, 73}});
    s.tick(1800, noOutput);
    CHECK(state.dispatched && state.pending == 42 && state.live == 30);
    s.receive(CC{0xB0, 79, 42}, 1801);
    CHECK(!state.pending && !state.dispatched && state.live == 42 && !state.physical);
    CHECK(s.restore(part, resonance, 1802));
    s.tick(1803, output);
    CHECK(sent.size() == 3 && sent.back() == CC{0xB0, 79, 20});
    s.receive(CC{0xB0, 79, 20}, 1804);
    CHECK(state.restored && !state.modified());
    CHECK(s.edit(part, resonance, 3, 1805));
    s.receive(CC{0xB0, 79, 4}, 1806);
    s.tick(1850, noOutput);
    CHECK(state.live == 4 && !state.pending);
    CHECK(s.edit(part, resonance, 45, 1851));
    s.tick(3352, noOutput);
    CHECK(!state.pending && state.live == 4);
    CHECK(s.edit(part, resonance, 65, 3353));
    s.tick(3354, [](const CC&) { return false; });
    CHECK(!s.armed && !state.pending && !s.get(part, attack).pending);
    CHECK(s.exportLog().find("B0 4F 2A") != std::string::npos);
    s.enable(true);
    CHECK(s.edit(part, resonance, 7, 3355));
    s.configure({}, false, false, false, 3356);
    s.configure({}, false, true, true, 3357);
    CHECK(!s.armed && !state.pending && !state.reference && !state.live);
    s.enable(true);
    s.tick(3400, noOutput);
    s.receive(CC{0xB0, 35, 127}, 3401);
    CHECK(!s.get(part, parameter("glide_on")).live);
    s.receive(CC{0xB0, 77, 0}, 3402);
    CHECK(!s.get(part, parameter("filter_ampenv_filter")).live);
}

void testRouting() {
    const Routing single{false, 16, 2, 3};
    CHECK(single.valid() && single.channel(Part::single) == 16);
    CHECK(single.destination(16) == Part::single && !single.destination(2));
    CHECK(!Routing{false, 0, 2, 3}.valid() && !Routing{false, 17, 2, 3}.valid());
    CHECK(!Routing{true, 1, 1, 3}.valid() && !Routing{true, 1, 3, 3}.valid());
    CHECK(!Routing{true, 1, 2, 1}.valid() && !Routing{true, 1, 2, 17}.valid());
    const Routing multi{true, 7, 4, 15};
    CHECK(multi.valid() && !multi.destination(7) && !multi.destination(0));
    CHECK(multi.destination(4) == Part::a && multi.destination(15) == Part::b);
    Session s;
    s.configure({true, 1, 2, 2}, false, true, true, 0);
    s.enable(true);
    CHECK(!s.armed);
    s.configure(multi, false, true, true, 1);
    s.enable(true);
    CHECK(!s.canEdit(Part::single, resonance));
    const auto& a = s.get(Part::a, resonance);
    const auto& b = s.get(Part::b, resonance);
    s.receive(CC{0xB3, 79, 22}, 2);
    s.receive(CC{0xBE, 79, 33}, 3);
    s.baseline(Part::a);
    s.receive(CC{0xB6, 79, 44}, 4);
    CHECK(a.live == 22 && a.reference == 22 && b.live == 33 && !b.reference);
    CHECK(s.edit(Part::b, fm, 42, 5));
    std::vector<CC> sent;
    s.tick(6, [&](const CC& cc) { sent.push_back(cc); return true; });
    CHECK(sent == std::vector<CC>{{0xBE, 99, 25}, {0xBE, 98, 13}, {0xBE, 6, 42}});
    TimeMs t = 7;
    for (auto cc : sent)
        s.receive(cc, ++t);
    CHECK(s.get(Part::b, fm).live == 42 && !s.get(Part::a, fm).live);
    s.receive(Bytes{0xC0, 10}, 11);
    CHECK(s.armed && a.live == 22 && b.live == 33);
    CHECK(s.edit(Part::a, resonance, 11, 12));
    s.receive(Bytes{0xCE, 99}, 13);
    CHECK(s.program == 99 && s.armed && !a.pending && !a.live && !b.live && !a.reference);
    s.enable(true);
    s.tick(100, noOutput);
    s.configure(multi, true, true, false, 101);
    CHECK(a.live && b.live && !s.get(Part::single, resonance).live);
    const auto savedB = b.live;
    const int value = a.live == 1 ? 2 : 1;
    s.simulateMove(Part::a, resonance, value, 102);
    CHECK(a.live == value && a.physical == value && a.modified());
    CHECK(b.live == savedB && !b.physical && !b.modified());
    s.configure(multi, true, false, false, 103);
    CHECK(!s.connected && !s.armed && !a.live && !b.live);
    s.configure(multi, true, true, false, 104);
    CHECK(a.live && b.live && !a.physical && !a.modified());
}

// Synthetic Summit Single, using absolute wire offsets, independent of the CSV generator.
Bytes singleFixture(int bank, int program, std::string name) {
    Bytes frame(527);
    const Bytes prefix{0xf0,0,0x20,0x29,1,0x11,1,0x33,Byte(bank!=0),0,0,0,Byte(bank),Byte(program),0,0};
    std::copy(prefix.begin(),prefix.end(),frame.begin());
    name.resize(16,' ');
    std::copy(name.begin(),name.end(),frame.begin()+16);
    // Exercise the biased and nonzero-minimum controls as well as valid zeroes.
    for (int i:{63,65,68,84,86,89,105,107,110,147}) frame[i]=64;
    for (int i:{67,73,88,94,109,115,151}) frame[i]=63;
    frame[251]=60; // Tempo 120
    frame[144]=39; // Resonance
    frame[145]=77;
    frame[146]=64;
    frame[160]=22;
    frame[161]=63;
    frame[162]=88;
    frame[163]=12;
    frame[169]=21; // Mod envelope 1
    frame[177]=87; // Mod envelope 2
    frame[57]=48;  // Osc common diverge
    frame[266]=4;
    frame[268]=68;
    frame[363]=23; frame[366]=46;
    frame[526]=0xf7;
    return frame;
}

void checkPanel(const Session& session, std::span<const Byte> frame, Part part=Part::single) {
    if (part==Part::b) frame=frame.subspan(512);
    int count=0;
    for (const auto id:controlIds) {
        const auto& state=session.get(part,id);
        CHECK(!state.physical && !state.pending);
        if (registry[id].id=="local_master") {
            CHECK(!state.value());
            continue;
        }
        CHECK(state.fromPatch() && registry[id].accepts(*state.value()));
        ++count;
    }
    CHECK(count==55);
    CHECK(session.displayValue(part,"mod_matrix_selection")==frame[265]);
    CHECK(session.displayValue(part,"fx_mod_matrix_selection")==frame[370]);
    auto lights=session.indicators(part);
    CHECK(lights.voice==frame[48] && lights.shape==frame[142] && lights.slope==frame[141]);
    CHECK(lights.modEnvelope==frame[168] && lights.env==frame[150]);
    CHECK(lights.shapeSource==std::array<int,3>{frame[72],frame[93],frame[114]});
    CHECK(lights.fmSource==std::array<int,3>{frame[374],frame[378],frame[382]});
    CHECK(lights.lfoType==std::array<int,4>{frame[189],frame[203],frame[362],frame[365]});
    CHECK(lights.loop==std::array<int,3>{frame[389],frame[390],frame[391]});
    CHECK(lights.chorus==frame[244] && lights.reverb==frame[232]);
    const auto routes=session.routes(part);
    for (size_t i=0;i<routes.size();++i) {
        const auto fields=matrixFields()[i];
        CHECK(routes[i].depth==frame[268+4*i]-64);
        CHECK(session.menuValue(part,*fields[sourceA])==frame[266+4*i]);
        CHECK(session.menuValue(part,*fields[sourceB])==frame[267+4*i]);
        CHECK(session.menuValue(part,*fields[destinationColumn])==frame[269+4*i]);
        for (auto field:fields) {
            CHECK(field && field->parameter>=0);
            const auto& p=registry[field->parameter];
            CHECK(p.control==Control::matrix);
            if (field->field!="Depth")
                for (int v=p.low;v<=p.high;++v) CHECK(!matrixLabel(*field,v).empty());
        }
    }
    CHECK(session.get(part,parameter("filter_frequency")).value()==2*frame[145]+(frame[146]>>6));
    CHECK(session.get(part,parameter(session.showingLfo4(part)?"lfo_4_rate":"lfo_3_rate")).value()==frame[frame[386]==1?366:363]);
    CHECK(session.get(part,resonance).value()==frame[144]);
    for (const auto& [base,group]:{std::pair{160,"amp_envelope_"}, {169,"mod_envelope_1_"}, {177,"mod_envelope_2_"}}) {
        auto i=base;
        for (auto name:{"attack","decay","sustain","release"})
            CHECK(session.get(part,parameter(std::string(group)+name)).value()==frame[i++]);
    }
}

void testModes() {
    Session s;
    std::vector<CC> sent;
    auto output=[&](CC cc){sent.push_back(cc); return true;};
    const Routing single{false,7,4,15};
    s.configure(single,false,true,true,0);
    CHECK(!s.switchMode(Part::single,true,1,output));
    s.enable(true);
    CHECK(!s.switchMode(Part::a,true,2,output) && !s.switchMode(Part::single,false,2,output));
    CHECK(s.edit(Part::single,resonance,11,3));
    CHECK(s.switchMode(Part::single,true,4,output));
    CHECK(sent==std::vector<CC>{{0xb6,99,62},{0xb6,98,0},{0xb6,6,1}});
    CHECK(s.armed && s.routing.multi && !s.get(Part::single,resonance).pending);
    s.tick(50,noOutput);
    sent.clear();
    CHECK(s.switchMode(Part::b,false,51,output));
    CHECK(sent==std::vector<CC>{{0xbe,99,62},{0xbe,98,0},{0xbe,6,0}});
    CHECK(s.armed && !s.routing.multi);
    auto observe=[&](Byte status,Byte value) {
        s.receive(CC{status,99,62},52);
        s.receive(CC{status,98,0},53);
        s.receive(CC{status,6,value},54);
    };
    s.receive(CC{0xb6,62,0},52); // Also the low half of LFO 1 rate.
    observe(0xb3,1);
    observe(0xb6,2);
    CHECK(!s.routing.multi);
    observe(0xb6,1);
    CHECK(s.routing.multi);
    s.receive(CC{0xb6,62,0},55);
    s.receive(CC{0xb3,30,12},56);
    s.receive(CC{0xb3,62,1},57);
    s.receive(CC{0xb2,62,1},58);
    CHECK(s.routing.multi);
    s.receive(CC{0xb6,62,1},59);
    CHECK(!s.routing.multi && s.armed);
    observe(0xb6,1);
    observe(0xb6,0);
    CHECK(!s.routing.multi && s.armed);
    observe(0xb6,1);
    CHECK(s.routing.multi);
    observe(0xb3,0);
    CHECK(!s.routing.multi);
    s.tick(100,noOutput);
    CHECK(!s.switchMode(Part::single,true,101,[](CC){return false;}));
    CHECK(!s.armed && !s.routing.multi);
    s.configure({false,1,1,2},false,true,true,102);
    s.enable(true);
    CHECK(!s.switchMode(Part::single,true,103,noOutput));
}

void testButtonSync() {
    Session s;
    constexpr Part single=Part::single;
    const int wave=parameter("oscillator_1_wave");
    s.configure({},false,true,true,0);
    auto frame=singleFixture(0,0,"Test buttons");
    frame[70]=2;
    s.receive(frame,1);
    CHECK(s.indicators(single).wave[0]==2);
    s.enable(true);
    CHECK(s.edit(single,wave,1,2));
    // A new current frame cannot consume an edit still in the output queue.
    const int source=parameter("fm_osc3_1_source");
    CHECK(!s.edit(single,source,3,2));
    s.receive(frame,3);
    CHECK(s.indicators(single).fmSource[0]==0);
    CHECK(s.indicators(single).wave[0]==1 && s.get(single,wave).pending==1);
    auto send=[](const CC&){return true;};
    auto read=[](BufferMode mode){return mode==BufferMode::single;};
    s.tick(4,send);
    CHECK(s.requestCurrent(5));
    s.tick(200,send,{},read);
    CHECK(s.edit(single,wave,3,201));
    s.tick(202,send);
    s.receive(frame,203);
    CHECK(s.indicators(single).wave[0]==3 && s.get(single,wave).pending==3);
    CHECK(s.requestCurrent(204));
    s.tick(400,send,{},read);
    s.receive(frame,401);
    CHECK(s.indicators(single).wave[0]==2 && !s.get(single,wave).pending && !s.get(single,wave).live);
    // Losing the old context drops unsent work without changing the user's edit preference.
    CHECK(s.edit(single,wave,4,402));
    s.receive(ProgramChange{0xc0,8},403);
    CHECK(s.armed && !s.get(single,wave).pending && !s.lastPanelInput());
    s.tick(440,noOutput);
    s.enable(false);
    s.receive(ProgramChange{0xc0,9},441);
    CHECK(!s.armed && !s.edit(single,wave,3,442));
    s.receive(CC{0xb0,99,0},443);
    s.receive(CC{0xb0,98,14},444);
    s.receive(CC{0xb0,6,3},445);
    CHECK(s.indicators(single).wave[0]==3 && s.lastPanelInput() && s.lastPanelInput()->id==wave);
    s.receive(CC{0xb3,3,65},446);
    CHECK(!s.lastPanelInput()->part && s.lastPanelInput()->channel==4 && s.indicators(single).range[0]==-1);
    s.tick(500,noOutput);
    s.enable(true);
    s.enablePatches(true);
    CHECK(s.requestPatch({1,8},501));
    s.enable(false);
    s.tick(502,send);
    s.tick(517,send,[](const ProgramChange&){return true;});
    CHECK(!s.armed && !s.patchPending() && !s.lastPanelInput());
}

void testSnapshots() {
    const auto single=Part::single;
    const auto cutoff=parameter("filter_frequency");
    auto file=singleFixture(0,0,"Synthetic one");
    auto parsed=SinglePatch::parse(file);
    CHECK(parsed && !parsed->slot && parsed->original==file && parsed->name=="Synthetic one");
    CHECK(!parsed->read(-1) && !parsed->read(512) && !parsed->read(511,true));
    for (int i=0;i<256;++i) {
        file[145]=Byte(i/2);
        file[146]=Byte(64*(i%2));
        CHECK(SinglePatch::parse(file)->read(131,true)==i);
    }
    file[146]=32;
    CHECK(!SinglePatch::parse(file)->read(131,true));
    file=parsed->original;
    for (size_t i=0;i<file.size();++i)
        CHECK(!SinglePatch::parse(std::span<const Byte>(file).first(i)));
    for (int i : {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,526}) {
        auto bad=file;
        bad[size_t(i)]=23;
        CHECK(!SinglePatch::parse(bad));
    }
    auto wrong=file;
    wrong[5]=0x10;
    CHECK(!SinglePatch::parse(wrong));
    wrong=file; wrong[8]=2;
    CHECK(!SinglePatch::parse(wrong));
    wrong=file; wrong[403]=128;
    CHECK(!SinglePatch::parse(wrong));

    Session s;
    s.configure({},false,true,true,0);
    s.enable(true);
    CHECK(s.importSingles(file)==1 && s.previewing() && !s.armed);
    CHECK(s.get(single,resonance).fromPatch() && s.get(single,resonance).value()==39);
    CHECK(s.get(single,cutoff).value()==155 && s.get(single,attack).value()==22);
    CHECK(!s.get(single,attack).physical && !s.get(single,attack).live && !s.get(single,attack).stored);
    CHECK(!s.edit(single,cutoff,3,1) && !s.canEdit(single,attack));
    s.receive(CC{0xb0,79,70},2);
    CHECK(s.get(single,resonance).value()==39);
    CHECK(!s.linkPreview({0,8}) && s.linkPreview({1,8}));
    CHECK(s.savedSingle({1,8})->original==file);
    auto request=[&](int bank,int program) {
        s.receive(CC{0xb0,32,Byte(bank)},11);
        s.receive(ProgramChange{0xc0,Byte(program)},12);
    };
    request(1,8);
    CHECK(!s.previewing() && s.activeSingle()->name=="Synthetic one");
    checkPanel(s,file);
    CHECK(s.get(single,attack).stored==22 && s.get(single,parameter("mod_envelope_1_attack")).value()==21);
    CHECK(s.get(single,parameter("mod_envelope_2_attack")).value()==87);
    CHECK(!s.get(single,parameter("local_master")).value());
    CHECK(s.get(single,parameter(s.showingLfo4(single)?"lfo_4_rate":"lfo_3_rate")).value()==23);
    s.switchLfo(Part::single);
    CHECK(s.get(single,parameter(s.showingLfo4(single)?"lfo_4_rate":"lfo_3_rate")).value()==46);
    s.switchLfo(Part::single);
    auto reading=[&](std::string_view menu,std::string_view group,std::string_view key) {
        for (auto& f:menuFields)
            if (f.menu==menu && f.group==group && f.field==key) return s.menuValue(single,f);
        throw std::runtime_error("Missing menu field");
    };
    CHECK(reading("Osc","Common","Diverge")==48 && reading("Mod","Slot 1","sA")==4);
    CHECK(reading("Mod","Slot 1","Depth")==68);
    for (const auto& field:menuFields) {
        if (field.menu=="Mod" && field.field=="sA") {
            CHECK(matrixLabel(field,1)=="ModWheel" && matrixLabel(field,23).empty());
        } else if (field.menu=="Mod" && field.field=="Destin") {
            CHECK(matrixLabel(field,18)=="FiltFreq" && matrixLabel(field,28)=="ModEnv2A" && matrixLabel(field,99).empty());
        } else if (field.menu=="FX Mod" && field.field=="sA") CHECK(matrixLabel(field,8)=="Animate2");
        else if (field.menu=="FX Mod" && field.field=="FX Destin") CHECK(matrixLabel(field,8)=="Rev Lev");
    }
    s.receive(CC{0xb0,99,0},13);
    s.receive(CC{0xb0,98,9},14);
    s.receive(CC{0xb0,6,95},15);
    CHECK(reading("Osc","Common","Diverge")==95);
    CHECK(!s.canEdit(single,parameter("osc_common_diverge")));
    s.baseline(single);
    s.receive(CC{0xb0,86,50},16);
    CHECK(s.get(single,attack).value()==50 && !s.get(single,attack).fromPatch());
    CHECK(s.get(single,attack).stored==22 && s.get(single,attack).reference==22);
    file[160]=77;
    s.receive(file,17);
    CHECK(!s.previewing() && s.capture.latest()==file && s.get(single,attack).value()==77);
    CHECK(s.get(single,attack).reference==22 && s.get(single,attack).stored==22);
    s.tick(18,noOutput);
    request(2,8);
    CHECK(!s.activeSingle() && !s.get(single,attack).value());
    s.receive(file,13);
    CHECK(s.hasCurrent() && s.get(single,attack).reference==77);
    s.receive(CC{0xb0,86,0},14);
    CHECK(s.get(single,attack).modified() && s.get(single,attack).value()==0);
    s.receive(file,15);
    CHECK(s.get(single,attack).reference==77 && !s.get(single,attack).modified());
    request(2,8);
    CHECK(!s.get(single,attack).reference);
    auto a=singleFixture(2,8,"Synthetic two");
    auto b=singleFixture(2,9,"Synthetic three");
    Bytes bank=a;
    bank.insert(bank.end(),a.begin(),a.end());
    CHECK(!s.importSingles(bank) && !s.savedSingle({2,8}));
    bank=a;
    bank.insert(bank.end(),b.begin(),b.end());
    bank.back()=0;
    CHECK(!s.importSingles(bank) && !s.activeSingle());
    bank.back()=0xf7;
    CHECK(s.importSingles(bank)==2 && s.activeSingle()->name=="Synthetic two");
    request(2,9);
    CHECK(s.activeSingle()->name=="Synthetic three");
    s.receive(ProgramChange{0xc0,8},19);
    CHECK(!s.activeSingle() && !s.get(single,attack).value());
    s.configure({true,1,2,3},false,true,true,20);
    CHECK(!s.savedSingle({2,9}) && !s.importSingles(file));
    s.receive(file,21);
    CHECK(!s.activeSingle() && !s.get(Part::a,attack).value() && s.capture.latest()==file);
    s.configure({},true,true,true,22);
    CHECK(!s.importSingles(file) && !s.activeSingle());

    // Optional local, private verification. No original bytes or names go into the test report.
    if (const char* path=std::getenv("SUMMIT_TEST_SINGLE"); path && *path) {
        std::ifstream in(path,std::ios::binary);
        Bytes original((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        s.configure({},false,true,true,0);
        CHECK(s.importSingles(original)==1);
        auto backup=SinglePatch::parse(original);
        CHECK(backup && backup->original==original);
        if (backup->slot) request(backup->slot->bank,backup->slot->number);
        CHECK(s.activeSingle() && s.activeSingle()->name==backup->name);
        checkPanel(s,original);
        if (!backup->slot) {
            s.configure({},false,true,true,20);
            s.enableAutoRead(true,20);
            s.receive(ProgramChange{0xc0,8},21);
            int reads=0;
            s.tick(220,noOutput,{},[&](BufferMode mode){ CHECK(mode==BufferMode::single); ++reads; return true; });
            CHECK(reads==1 && !s.activeSingle());
            s.receive(original,225);
            CHECK(s.hasCurrent() && s.activeSingle()->name==backup->name);
            checkPanel(s,original);
        }
        s.tick(250,noOutput);
        std::cout<<"Private Single import passed for 55 controls.\n";
    }
}

// Two deliberately different synthetic parts. No private patch bytes in this fixture.
Bytes multiFixture() {
    auto a=singleFixture(0,0,"Left");
    auto b=singleFixture(0,0,"Right");
    a[8]=2;
    a[160]=0;
    b[160]=127;
    b[144]=67;
    b[145]=25;
    b[146]=0;
    b[169]=114;
    b[363]=49;
    b[366]=21;
    b[268]=62;
    constexpr std::string_view title="Virtual Multi   ";
    std::copy(title.begin(),title.end(),a.begin()+411);
    a.pop_back();
    a.insert(a.end(),b.begin()+14,b.end());
    return a;
}

void testSoundMenuReadback() {
    // Synthetic Single and Multi data with independent absolute offsets,
    // including the high Repeats counts and the two last Delay settings.
    struct Reading { std::string_view id; int offset; Byte a,b; };
    constexpr Reading readings[]{
        {"pan_posn",156,0,127},
        {"lfo_1_fade_sync",194,1,0}, {"lfo_1_mono_trigger",195,0,1}, {"lfo_1_one_shot",196,127,9},
        {"lfo_2_fade_sync",208,0,1}, {"lfo_2_mono_trigger",209,1,0}, {"lfo_2_one_shot",210,56,98},
        {"effects_routing",216,3,6}, {"delay_lr_ratio",220,10,4}, {"lo_fi_delay_time_mode",228,4,2},
        {"reverb_pre_delay",241,0,41}, {"chorus_phaser_flanger",250,2,1}, {"arp_velocity_mode",262,1,0},
        {"arp_chance",395,10,100}, {"delay_type",406,2,1}, {"delay_output",407,0,1}
    };
    auto single=singleFixture(0,0,"Synthetic menu");
    auto multi=multiFixture();
    for (const auto& r:readings) {
        single[r.offset]=multi[r.offset]=r.a;
        multi[r.offset+512]=r.b;
    }
    Session s;
    for (bool both:{false,true}) {
        s.configure({both,1,2,3},false,true,true,0);
        s.receive(both ? multi : single,1);
        CHECK(s.hasCurrent() && !s.lastPanelInput() && s.takeScreen().empty());
        for (const auto& r:readings) {
            const auto id=parameter(r.id);
            CHECK(s.get(both ? Part::a : Part::single,id).snapshot==r.a);
            if (both) CHECK(s.get(Part::b,id).snapshot==r.b);
        }
        s.tick(3,noOutput);
    }
    for (auto cc:{CC{0xb2,99,25},CC{0xb2,98,44},CC{0xb2,6,0}}) s.receive(cc,5);
    const auto id=parameter("delay_type");
    CHECK(s.lastPanelInput() && s.lastPanelInput()->part==Part::b && s.lastPanelInput()->id==id);
    CHECK(s.get(Part::b,id).live==0 && s.get(Part::b,id).snapshot==1 && s.get(Part::a,id).value()==2);
    s.tick(6,noOutput);
    s.configure({},true,true,true,10);
    s.simulatePatch(0,11,4);
    CHECK(s.displayValue(Part::single,"arp_chance")==100);
}

void testUnisonLamps() {
    Session s;
    s.configure({},false,true,true,0);
    auto sound=singleFixture(0,0,"Stack");
    sound[48]=3; // Poly
    sound[49]=4; // eight voices per key
    s.receive(sound,1);
    auto single=[&]{return s.voiceActivity(Part::single);};
    s.receive(Bytes{0x90,60,80},2);
    CHECK(single()==std::array{8,0});
    const int counts[]{1,2,3,4,8};
    for (Byte code=0;code<5;++code) {
        s.receive(CC{0xb0,99,0},3);
        s.receive(CC{0xb0,98,3},4);
        s.receive(CC{0xb0,6,code},5);
        CHECK(single()==std::array{counts[code],0});
    }
    s.receive(Bytes{0x90,64,100},6);
    s.receive(Bytes{0x90,67,100},7);
    CHECK(single()==std::array{8,8});
    s.enable(true);
    const auto unison=parameter("voice_unison");
    CHECK(s.edit(Part::single,unison,3,8));
    CHECK(single()==std::array{8,4});
    for (int mode:{0,1,2,3,4}) {
        for (auto cc:encode(parameter("voice_mode"),1,mode)) s.receive(cc,9);
        CHECK(single()==std::array{mode<3?4:8,mode<3?0:4});
    }
    s.receive(Bytes{0x90,60,0},10);
    CHECK(single()==std::array{8,0});
    s.receive(CC{0xb0,123,0},11);
    CHECK(single()==std::array{0,0});
    s.configure({true,1,2,3},false,true,true,12);
    auto both=multiFixture();
    both[429]=0;
    both[48]=3; both[560]=4;
    both[49]=1; both[561]=3;
    s.receive(both,13);
    auto multi=[&]{return s.voiceActivity(Part::a);};
    auto send=[](Note){return true;};
    CHECK(s.playKey(Part::a,60,80,14,send));
    CHECK(multi()==std::array{2,4});
    s.receive(Bytes{0x90,60,80},15); // echo
    CHECK(multi()==std::array{2,4});
    s.receive(Bytes{0x91,63,80},16);
    s.receive(Bytes{0x92,64,80},17);
    s.receive(Bytes{0x92,67,80},18);
    CHECK(multi()==std::array{4,8});
    s.releaseKey(19,send);
    s.receive(Bytes{0x80,60,0},20);
    s.receive(Bytes{0x82,67,0},21);
    CHECK(multi()==std::array{2,4});
    for (auto cc:encode(unison,3,4)) s.receive(cc,22);
    CHECK(multi()==std::array{2,8});
    s.receive(Bytes{0xc0,4},23);
    CHECK(multi()==std::array{0,0});
}

void testPerformanceRouting() {
    Session s;
    std::vector<Bytes> sent;
    auto play=[&](Note key){auto bytes=key.bytes(); sent.emplace_back(bytes.begin(),bytes.end()); return true;};
    s.configure({false,5,6,10},false,true,true,0);
    for (int n=0;n<18;++n) s.receive(Bytes{0x94,Byte(43+n),81},1);
    CHECK(s.voiceActivity(Part::single)==std::array{8,8});
    s.receive(CC{0xb4,123,0},2);
    CHECK(s.voiceActivity(Part::single)==std::array{0,0});
    s.configure({true,5,6,10},false,true,true,3);
    auto patch=multiFixture();
    patch[429]=0;
    s.receive(patch,4);
    CHECK(s.playKey(Part::a,60,92,5,play));
    CHECK(s.keys(Part::a)[60]==92 && s.keys(Part::b)[60]==92);
    CHECK(s.voiceActivity(Part::a)==std::array{1,1});
    s.receive(Bytes{0x94,60,92},6);
    CHECK(s.voiceActivity(Part::a)==std::array{1,1});
    s.releaseKey(7,play);
    CHECK(sent==std::vector<Bytes>{{0x94,60,92},{0x84,60,0}});
    s.receive(Bytes{0x94,60,0},8);
    s.receive(Bytes{0x95,68,87},9);
    s.receive(Bytes{0x99,72,108},9);
    CHECK(s.voiceActivity(Part::b)==std::array{1,1});
    s.receive(Bytes{0x85,68,0},10);
    CHECK(s.voiceActivity(Part::b)==std::array{0,1});
    s.receive(CC{0xb9,120,0},11);
    CHECK(s.voiceActivity(Part::a)==std::array{0,0});
    s.fullScalePads=false;
    CHECK(s.perform(Part::b,Gesture::animate1,1,12,[&](Performance p){
        CHECK(p.bytes()==CC{0xb9,114,1}); return true;
    }));
    s.releasePerformance(13,[&](Performance p){ CHECK(p.bytes()==CC{0xb9,114,0}); return true; });
    s.enable(true);
    CHECK(s.switchMode(Part::a,false,14,[](CC){return true;}));
    CHECK(s.playKey(Part::single,64,99,15,play));
    CHECK(s.voiceActivity(Part::single)==std::array{1,0});
    s.releaseKey(16,play);
    CHECK(s.voiceActivity(Part::single)==std::array{0,0});
}

void testSummitChannelsAndInit() {
    const Bytes header{0xf0,0,0x20,0x29,1,0x11,1,0x33};
    const auto readSettings=currentRequest(BufferMode::settings);
    CHECK(Bytes(readSettings.begin(),readSettings.end())==Bytes{0xf0,0,0x20,0x29,1,0x11,1,0x33,0x44,0,0,0,0,0,0xf7});
    CHECK(singleInitFrame.size()==527 && singleInitFrame.back()==0xf7);
    CHECK(std::equal(header.begin(),header.end(),singleInitFrame.begin()));
    CHECK(std::all_of(singleInitFrame.begin()+8,singleInitFrame.begin()+16,[](Byte b){return b==0;}));
    auto parsed=SinglePatch::parse(singleInitFrame);
    CHECK(parsed && !parsed->slot && parsed->name=="Init Patch");
    if (const char* path=std::getenv("SUMMIT_TEST_INIT");path && *path) {
        std::ifstream in(path,std::ios::binary);
        Bytes reference(std::istreambuf_iterator<char>{in},{});
        CHECK(std::ranges::equal(reference,singleInitFrame));
        std::cout<<"Novation temporary Single Init matched all 527 bytes.\n";
    }
    Bytes settings(527); // Synthetic Summit settings response
    std::copy(header.begin(),header.end(),settings.begin());
    settings[8]=4;
    settings.back()=0xf7;
    for (int raw=0;raw<128;++raw) {
        settings[31]=settings[57]=settings[58]=Byte(raw);
        const auto result=MidiChannels::parse(settings);
        CHECK(bool(result)==(raw<16));
        if (result) CHECK(result->global==raw+1 && result->a==raw+1 && result->b==raw+1);
    }
    settings[31]=0; settings[57]=1; settings[58]=2;
    CHECK(!SinglePatch::parse(settings) && !MultiPatch::parse(settings));
    for (auto index:{0,2,7,8,10,12,31,57,58,300,526}) {
        Bytes invalid=settings;
        invalid[index]=index==300 ? 128 : 16;
        CHECK(!MidiChannels::parse(invalid));
    }
    CHECK(!MidiChannels::parse(singleInitFrame));
    CHECK(!MidiChannels::parse(std::span(settings).first(526)));
    auto turn=[](Session& s,Byte ch,Byte setting,Byte value) {
        s.receive(CC{ch,99,64},2100);
        s.receive(CC{ch,98,setting},2100);
        s.receive(CC{ch,6,value},2100);
    };
    Session s;
    std::vector<BufferMode> reads;
    auto tick=[&](TimeMs t){
        s.tick(t,noOutput,{},[&](BufferMode mode){reads.push_back(mode);return true;});
    };
    int sent=0;
    auto init=[&]{++sent;return true;};
    s.configure({},true,true,true,0);
    CHECK(!s.requestChannels() && !s.initialiseSingle(1,init));
    s.configure({true,1,1,1},false,true,true,0);
    s.enable(true);
    s.receive(settings,0);
    CHECK(s.routing.shared() && s.channelRevision==0);
    s.enableAutoRead(true,0);
    CHECK(s.requestChannels() && !s.requestChannels());
    tick(1);
    CHECK(reads==std::vector<BufferMode>{BufferMode::settings});
    tick(201);
    CHECK(reads.size()==1 && s.channelStatus()==ChannelRead::waiting);
    s.receive(settings,202);
    CHECK(s.channelStatus()==ChannelRead::received && !s.routing.shared() && s.routing.multi);
    CHECK(s.routing.global==1 && s.routing.a==2 && s.routing.b==3 && s.armed && s.channelRevision==1);
    tick(400);
    CHECK(reads.size()==2 && reads.back()==BufferMode::multi);
    s.receive(multiFixture(),401);
    CHECK(s.hasCurrent() && !s.initialiseSingle(402,init));
    // Retire the pending request on reconfiguration, including if the next
    // connection also asks for settings before the old reply arrives.
    CHECK(s.requestChannels());
    tick(405);
    s.configure({true,1,1,1},false,true,true,406);
    CHECK(s.requestChannels());
    tick(407);
    CHECK(reads.size()==3);
    s.receive(settings,408);
    CHECK(s.routing.shared() && s.channelStatus()==ChannelRead::queued);
    tick(410);
    CHECK(reads.size()==4);
    s.enableAutoRead(false,411);
    s.receive(settings,412);
    CHECK(s.routing.shared());
    s.enable(true);
    turn(s,0xb1,41,1);
    turn(s,0xb0,41,16);
    CHECK(s.routing.shared());
    turn(s,0xb0,41,1);
    CHECK(s.routing.a==2 && !s.armed && !s.routing.valid());
    turn(s,0xb0,42,2);
    CHECK(s.routing.b==3 && s.armed && s.routing.valid());
    CHECK(s.takeScreen()=="Settings" && s.channelRow()==2);
    turn(s,0xb0,15,15);
    CHECK(s.routing.global==16 && s.channelRow()==3);
    turn(s,0xb0,15,13);
    CHECK(s.routing.global==16);
    tick(2101);
    CHECK(reads.size()==4);
    s.configure({},false,true,true,2200);
    s.enableAutoRead(true,2200);
    CHECK(s.requestChannels());
    tick(2201);
    tick(4001);
    CHECK(s.channelStatus()==ChannelRead::failed && reads.size()==6 && reads.back()==BufferMode::single);
    CHECK(!s.initialiseSingle(4002,init));
    s.enablePatches(true);
    CHECK(!s.initialiseSingle(4003,[] {return false;}));
    CHECK(s.initCheck()==InitCheck::none && !sent);
    CHECK(s.initialiseSingle(4004,init) && sent==1);
    s.receive(singleFixture(0,0,"Retired"),4005);
    CHECK(!s.hasCurrent() && s.initCheck()==InitCheck::sent);
    tick(4200);
    s.receive(singleInitFrame,4201);
    CHECK(s.initCheck()==InitCheck::matched && s.hasCurrent() && !s.displayedSlot());
    CHECK(s.requestPatch({1,2},4300) && !s.initialiseSingle(4301,init));
    s.loss(1,4302);
    CHECK(!s.initialiseSingle(4303,init) && sent==1);
}

void testRandomPatch() {
    Session s;
    const auto single=Part::single;
    const auto cutoff=parameter("filter_frequency");
    const auto level=parameter("mixer_patch_level");
    std::set<int> cutoffs;
    for (unsigned seed=0;seed<96;++seed) {
        s.configure({},true,true,true,0);
        s.simulatePatch(0,1,4);
        const int count=s.randomize(single,seed,10);
        CHECK(count>16 && count<=29 && s.hasRandomUndo(single));
        CHECK(!s.canRandomize(single) && !s.randomize(single,seed+1,11));
        auto value=[&](std::string_view key){return s.displayValue(single,key).value();};
        CHECK(value("filter_resonance")<=45 && value("reverb_level")<=52);
        CHECK(value("mixer_osc1")>=126 && value("mixer_osc1")+value("mixer_osc2")+value("mixer_osc3")==250);
        cutoffs.insert(value("filter_frequency"));
        CHECK(s.displayedSlot()==PatchSlot{4,0} && s.patchName=="Init Patch");
        CHECK(!s.get(single,level).pending && !s.get(single,parameter("local_master")).pending);
        int pending=0;
        for (int id:editorIds) {
            const auto& p=registry[id];
            const auto& state=s.get(single,id);
            if (!state.pending) continue;
            ++pending;
            CHECK(writable(id) && p.accepts(*state.pending) && !p.matrixSelector() && p.control!=Control::matrix);
            CHECK(!p.id.starts_with("voice_") && !p.id.starts_with("arp_") && !p.id.starts_with("animate_"));
            CHECK(state.reference==state.live && state.stored==state.live && !state.physical);
        }
        CHECK(pending==count);
        for (TimeMs t=20;t<=1620;t+=50) s.tick(t,noOutput);
        CHECK(s.canRandomize(single) && s.get(single,cutoff).modified());
        CHECK(s.undoRandom(single,1630)==count && !s.hasRandomUndo(single));
        for (TimeMs t=1640;t<=3240;t+=50) s.tick(t,noOutput);
        for (int id:editorIds) {
            const auto& state=s.get(single,id);
            CHECK(!state.pending && !state.modified() && state.value()==state.stored);
        }
    }
    CHECK(cutoffs.size()>30);

    // With no readback, edits are still possible, but Undo cannot invent
    // earlier values. Every command must be an ordinary CC on this part.
    for (auto part:{single,Part::a,Part::b}) {
        s.configure({part!=single,7,8,9},false,true,false,0);
        CHECK(!s.randomize(part,20,1));
        s.enable(true);
        CHECK(!s.randomize(part==single ? Part::a : single,20,2));
        CHECK(s.randomize(part,20,3)==29 && !s.hasRandomUndo(part));
        const Byte status=Byte(0xb6+int(part));
        std::vector<CC> sent;
        for (TimeMs t=4;t<=1504;t+=25) s.tick(t,[&](CC cc){sent.push_back(cc);return true;});
        CHECK(!sent.empty() && sent.front()==CC{status,79,Byte(*s.get(part,resonance).pending)});
        for (auto cc:sent) CHECK(cc[0]==status && cc[1]!=0 && cc[1]!=32 && cc[1]!=7);
        CHECK(s.get(part,cutoff).dispatched && !s.get(part,cutoff).live && !s.undoRandom(part,1700));
        CHECK(!s.patchOutput() && !s.patchPending());
    }

    s.configure({true,1,2,3},true,true,false,0);
    const auto other=s.get(Part::a,cutoff);
    const auto count=s.randomize(Part::b,3,1);
    CHECK(count>0 && s.hasRandomUndo(Part::b) && !s.hasRandomUndo(Part::a));
    for (TimeMs t=10;t<=1100;t+=25) s.tick(t,noOutput);
    s.simulateMove(Part::b,cutoff,217,1110);
    CHECK(s.undoRandom(Part::b,1120)==count-1);
    CHECK(s.displayValue(Part::b,"filter_frequency")==217 && s.get(Part::a,cutoff)==other);
    s.tick(1140,noOutput);
    s.simulatePatch(2,1150);
    CHECK(!s.hasRandomUndo(Part::b) && s.canRandomize(Part::b));
    CHECK(s.randomize(Part::a,4,1160)>0);
    s.enable(false);
    CHECK(!s.hasRandomUndo(Part::a) && !s.get(Part::a,cutoff).pending);
    s.configure({true,1,1,1},false,true,false,0);
    s.enable(true);
    CHECK(!s.randomize(Part::a,1,10));
    s.configure({},false,true,false,0);
    s.enable(true);
    CHECK(s.importSingles(singleInitFrame)==1 && !s.randomize(single,1,10));
    s.tick(100,noOutput);
}

void testMatrixPages() {
    const int main=parameter("mod_matrix_selection"), fx=parameter("fx_mod_matrix_selection");
    Session s;
    std::vector<CC> sent;
    const auto send=[&](CC cc){sent.push_back(cc); return true;};
    for (auto part:{Part::single,Part::a,Part::b}) {
        const bool multi=part!=Part::single;
        const Byte ch=Byte(0xb0+int(part));
        s.configure({multi,1,2,3},false,true,true,0);
        CHECK(!s.selectMatrixPage(part,fx,1,1,send));
        s.enable(true);
        auto frame=multi ? multiFixture() : singleFixture(0,0,"Pages");
        frame[265]=6;
        frame[370]=2;
        if (multi) {
            frame[777]=13;
            frame[882]=3;
        }
        s.receive(frame,2);
        CHECK(s.get(part,main).value()==(part==Part::b?13:6));
        CHECK(s.get(part,fx).value()==(part==Part::b?3:2));
        CHECK(!s.selectMatrixPage(part,fx,4,3,send));
        CHECK(!s.selectMatrixPage(part,main,-1,3,send));
        CHECK(!s.selectMatrixPage(part,resonance,2,3,send));
        CHECK(!s.selectMatrixPage(multi?Part::single:Part::a,main,1,3,send));
        CHECK(sent.empty());
        TimeMs now=10;
        for (bool effects:{false,true}) {
            const int id=effects ? fx : main;
            const Byte section=effects ? 9 : 6, msb=effects ? 25 : 0, lsb=effects ? 8 : 125;
            const int count=effects ? 4 : 16;
            for (int i=0;i<count;++i) {
                // The page we request can already be the last received page.
                CHECK(s.selectMatrixPage(part,id,i,now,send));
                CHECK(s.displayValue(part,registry[id].id)==i);
                s.tick(now+19,noOutput);
                CHECK(sent.size()==3);
                s.tick(now+20,send);
                CHECK(sent==std::vector<CC>{{ch,99,62},{ch,98,0},{ch,6,section},
                                           {ch,99,msb},{ch,98,lsb},{ch,6,Byte(i)}});
                sent.clear();
                const auto next=Byte((i+1)%count);
                for (auto cc:{CC{ch,99,msb},CC{ch,98,lsb},CC{ch,6,next}}) s.receive(cc,now+22);
                CHECK(s.lastPanelInput()->part==part && s.lastPanelInput()->id==id);
                CHECK(s.lastSlotCheck() && s.lastSlotCheck()->requested==i && s.lastSlotCheck()->observed==next);
                CHECK(!s.get(part,id).pending && s.get(part,id).live==next);
                if (multi) CHECK(!s.get(part==Part::a?Part::b:Part::a,id).live);
                s.tick(now+30,noOutput);
                now+=40;
            }
        }
        // Rapid paging should only dispatch the latest slot value.
        CHECK(s.selectMatrixPage(part,fx,1,now,send) && s.selectMatrixPage(part,fx,2,now+1,send));
        s.tick(now+21,send);
        CHECK(sent.size()==9 && sent.back()==CC{ch,6,2});
        CHECK(s.lastSlotCheck() && s.lastSlotCheck()->part==part && s.lastSlotCheck()->id==fx &&
              s.lastSlotCheck()->requested==2 && !s.lastSlotCheck()->observed);
        sent.clear();
        // A response begun before submission cannot confirm a new page.
        s.receive(frame,now+20);
        CHECK(!s.lastSlotCheck()->observed);
        s.receive(frame,now+35);
        CHECK(s.lastSlotCheck()->observed==(part==Part::b?3:2));
        s.tick(now+50,noOutput);
        CHECK(!s.selectMatrixPage(part,main,1,now+60,[](CC){return false;}) && !s.armed);
        s.tick(now+90,noOutput);
    }
    s.configure({true,1,1,1},false,true,true,0);
    s.enable(true);
    CHECK(!s.selectMatrixPage(Part::b,fx,1,10,noOutput));
    CHECK(!s.lastSlotCheck());
    auto shared=multiFixture();
    shared[370]=1;
    shared[882]=3;
    s.receive(shared,11);
    s.clearLog();
    for (const auto id:{fx,main}) {
        const auto a=s.get(Part::a,id), b=s.get(Part::b,id);
        for (int slot=registry[id].high;slot>=0;--slot) {
            for (auto cc:encode(id,1,slot)) s.receive(cc,12);
            auto input=s.lastPanelInput();
            CHECK(input && input->id==id && !input->part && input->sharedSlot==slot);
            CHECK(s.get(Part::a,id)==a && s.get(Part::b,id)==b);
            s.tick(12,noOutput);
        }
    }
    auto last=s.lastPanelInput()->revision;
    for (auto cc:encode(fx,2,1)) s.receive(cc,13);
    CHECK(s.lastPanelInput()->revision!=last && !s.lastPanelInput()->sharedSlot);
    s.receive(Bytes{0x90,72,56},15);
    s.receive(shared,16);
    CHECK(s.selectorHistory().find("shared Multi page")!=std::string::npos);
    CHECK(s.selectorHistory().find("Virtual Multi")==std::string::npos &&
          s.selectorHistory().find("Note")==std::string::npos);
    s.configure({},false,true,true,17);
    CHECK(!s.lastPanelInput() && !s.lastSlotCheck());
}

void testScreenButtons() {
    // Independent observations from both button presses and USB selection.
    constexpr std::string_view names[]={"Single","Multi","Osc","Env","LFO","Arp/Clock",
                                        "Mod","Voice","FX","FX Mod","Settings"};
    for (int value=0;value<128;++value) {
        Decoder d;
        d.decode(CC{0xb0,99,62},0);
        d.decode(CC{0xb0,98,0},1);
        auto result=d.decode(CC{0xb0,6,Byte(value)},2);
        CHECK(result.type==(value<2 ? Event::mode : value<11 ? Event::menu : Event::nrpn));
        CHECK(result.value==value);
    }
    CHECK(screenMessages(0,3)==std::array<CC,3>{});
    CHECK(screenMessages(17,3)==std::array<CC,3>{});
    CHECK(screenMessages(1,-1)==std::array<CC,3>{});
    CHECK(screenMessages(1,11)==std::array<CC,3>{});
    Session s;
    std::vector<CC> messages;
    auto send=[&](CC cc){messages.push_back(cc);return true;};
    auto observe=[&](Byte status,Byte value) {
        s.receive(CC{status,99,62},100);
        s.receive(CC{status,98,0},100);
        s.receive(CC{status,6,value},100);
    };
    for (int global=1;global<=16;++global) for (auto part:{Part::single,Part::a,Part::b}) {
        const bool multi=part!=Part::single;
        Routing r{multi,global,global%16+1,(global+1)%16+1};
        const Byte status=Byte(0xb0+(global-1+int(part))%16);
        s.configure(r,false,true,true,0);
        CHECK(!s.selectScreen(part,"Osc",1,send));
        s.enable(true);
        CHECK(!s.selectScreen(part,multi?"Single":"Multi",1,send));
        CHECK(!s.selectScreen(part,"Save",1,send));
        CHECK(!s.selectScreen(part,"",1,send));
        CHECK(!s.selectScreen(multi?Part::single:Part::a,"Env",1,send));
        CHECK(messages.empty());
        const auto id=s.contextId;
        for (int i=2;i<=10;++i) {
            CHECK(s.selectScreen(part,names[i],50,send));
            CHECK(messages==std::vector<CC>{{status,99,62},{status,98,0},{status,6,Byte(i)}});
            messages.clear();
            observe(Byte(0xb0+global-1),Byte(i));
            CHECK(s.takeScreen()==names[i] && s.takeScreen().empty());
            s.tick(101,noOutput);
            CHECK(s.contextId==id && s.routing.multi==multi);
        }
        CHECK(s.selectScreen(part,names[multi],102,send));
        CHECK(messages==std::vector<CC>{{status,99,62},{status,98,0},{status,6,Byte(multi)}});
        messages.clear();
        observe(Byte(0xb0+global-1),Byte(multi));
        CHECK(s.takeScreen()==names[multi] && s.contextId==id);
        observe(Byte(0xb0+(global+2)%16),6);
        CHECK(s.takeScreen().empty());
        observe(status,3);
        s.configure(r,true,true,true,120);
        CHECK(s.takeScreen().empty() && !s.selectScreen(part,"Env",121,send));
    }
    s.configure({},false,true,true,0);
    s.enable(true);
    CHECK(!s.selectScreen(Part::single,"Mod",1,[](CC){return false;}) && !s.armed);
    CHECK(messages.empty());
}

void testSharedChannels() {
    Session s;
    std::vector<Bytes> sent;
    auto send=[&](auto bytes){sent.emplace_back(bytes.begin(),bytes.end());return true;};
    int reads=0;
    auto tick=[&](TimeMs t) {
        s.tick(t,send,send,[&](BufferMode m){
            CHECK((m==BufferMode::multi)==s.routing.multi);
            ++reads;
            return true;
        });
    };
    for (int ch=1;ch<=16;++ch) {
        Routing shared{true,ch,ch,ch};
        CHECK(shared.valid() && shared.sharedMulti() && !shared.destination(ch));
        CHECK(!shared.modeChannel(Part::a,false) && !shared.modeChannel(Part::b,false));
        CHECK(shared.modeChannel(Part::single,true)==ch);
        shared.multi=false;
        CHECK(shared.destination(ch)==Part::single);
    }
    s.configure({true,1,1,1},false,true,true,0);
    s.enable(true);
    s.enableAutoRead(true,0);
    tick(200);
    auto multi=multiFixture();
    multi[429]=1; // Split, not a Layer
    s.receive(multi,201);
    CHECK(s.activeMulti() && s.get(Part::a,attack).value()==0 && s.get(Part::b,attack).value()==127);
    s.receive(CC{0xb0,79,112},202);
    CHECK(!s.lastPanelInput());
    for (auto p:{Part::a,Part::b}) {
        CHECK(!s.get(p,resonance).live && !s.edit(p,resonance,61,203));
        CHECK(!s.perform(p,Gesture::animate1,1,204,[](auto){return false;}));
    }
    s.keyboardLayout=0;
    CHECK(s.playKey(Part::b,60,88,205,[](Note n){return n.bytes()==std::array<Byte,3>{0x90,60,88};}));
    CHECK(s.voiceActivity(Part::a)[1]==0);
    s.releaseKey(206,[](Note){return true;});
    CHECK(!s.switchMode(Part::b,false,207,send));
    CHECK(!s.selectScreen(Part::a,"FX",207,send));
    CHECK(sent.empty() && s.routing.multi && s.activeMulti());
    s.receive(CC{0xb0,99,62},208);
    s.receive(CC{0xb0,98,0},209);
    s.receive(CC{0xb0,6,6},210);
    CHECK(s.takeScreen()=="Mod" && s.routing.multi);
    s.receive(CC{0xb0,6,0},211);
    CHECK(s.takeScreen()=="Single" && !s.routing.multi);
    tick(400);
    s.receive(singleFixture(0,0,"Test Single"),401);
    CHECK(!s.routing.multi && s.singleCheck()==SingleCheck::none && s.hasCurrent());
    CHECK(s.edit(Part::single,resonance,61,402));
    tick(403);
    CHECK(sent.back()==Bytes{0xb0,79,61});
    s.enablePatches(true);
    sent.clear();
    CHECK(!s.requestInitialise({4,127},405));
    int initCount=0;
    auto init=[&] {++initCount;return true;};
    CHECK(s.initialiseSingle(405,init));
    CHECK(initCount==1 && sent.empty() && !s.displayedSlot());
    CHECK(s.initCheck()==InitCheck::sent && !s.hasCurrent());
    s.receive(singleInitFrame,420); // possible output loopback, before the read
    CHECK(!s.hasCurrent() && s.initCheck()==InitCheck::sent);
    tick(605);
    auto fake=singleInitFrame;
    fake[144]=1;
    s.receive(fake,606);
    CHECK(s.initCheck()==InitCheck::different);
    CHECK(s.initialiseSingle(608,init));
    tick(810);
    auto normalized=singleInitFrame;
    normalized[395]=100; // readback observed on stock 126.778
    s.receive(normalized,811);
    CHECK(initCount==2 && s.initCheck()==InitCheck::matched && s.activeSingle()->name=="Init Patch");
    CHECK(!s.displayedSlot() && s.armed);
    CHECK(s.switchMode(Part::single,true,820,send));
    CHECK(sent.back()==Bytes{0xb0,6,1});
    s.enablePatches(true);
    CHECK(!s.initialiseSingle(829,init) && initCount==2);
    CHECK(s.requestInitialise({4,127},830)); // The Multi bank is independent.
    tick(905);
    tick(912);
    tick(1100);
    std::copy_n("Init Multi      ",16,multi.begin()+411);
    s.receive(multi,1101);
    CHECK(s.initCheck()==InitCheck::matched && s.activeMulti()->name=="Init Multi");
    CHECK(reads==5);
    // Rematch after selecting distinct channels on the Summit.
    s.configure({true,1,2,3},false,true,true,1102);
    s.enable(true);
    s.enableAutoRead(true,1102);
    // One retry on the same explicit route. Never repeat indefinitely.
    sent.clear();
    CHECK(s.switchMode(Part::a,false,1200,send));
    tick(1380);
    tick(3180);
    CHECK(s.singleCheck()==SingleCheck::retrying && sent.size()==6 && sent.back()==Bytes{0xb1,6,0});
    tick(3360);
    tick(5160);
    tick(9000);
    CHECK(s.singleCheck()==SingleCheck::failed && sent.size()==6);
    CHECK(s.switchMode(Part::a,false,9100,send));
    tick(9300);
    s.receive(CC{0xb0,79,20},9400); // further control activity cancels retry
    tick(11100);
    CHECK(sent.size()==9 && s.get(Part::single,resonance).live==20);
    CHECK(s.switchMode(Part::a,false,11200,send));
    tick(11400);
    s.receive(CC{0xb0,99,62},11401);
    s.receive(CC{0xb0,98,0},11402);
    s.receive(CC{0xb0,6,0},11403);
    tick(13200);
    CHECK(sent.size()==12 && s.singleCheck()==SingleCheck::none);
    CHECK(s.switchMode(Part::a,false,13300,send));
    tick(13500);
    s.configure({true,1,2,3},false,true,true,13520);
    tick(15800);
    CHECK(sent.size()==15 && s.singleCheck()==SingleCheck::none && s.initCheck()==InitCheck::none);
    s.enable(true);
    CHECK(s.switchMode(Part::b,false,15810,send));
    s.receive(CC{0xb2,99,62},15811);
    s.receive(CC{0xb2,98,0},15812);
    s.receive(CC{0xb2,6,0},15813);
    CHECK(s.singleCheck()==SingleCheck::none && sent.size()==18);
    tick(15830); // Drain the retired Single read before a fresh manual transfer.
    s.enablePatches(true);
    CHECK(s.initialiseSingle(16000,init));
    tick(16010);
    tick(16020);
    CHECK(s.initCheck()==InitCheck::sent && !s.readPending());
    s.receive(singleFixture(0,0,"Manual"),16021);
    CHECK(s.initCheck()==InitCheck::none && s.activeSingle()->name=="Manual");
}

void testMultiSelection() {
    Session s;
    s.configure({false,7,4,15},false,true,true,0);
    CHECK(s.importSingles(singleFixture(2,8,"Single B008"))==1);
    s.enable(true);
    s.enableAutoRead(true,10);
    std::vector<BufferMode> reads;
    auto read=[&](BufferMode m){ reads.push_back(m); return true; };
    std::vector<Bytes> sent;
    auto send=[&](auto bytes){ sent.emplace_back(bytes.begin(),bytes.end()); return true; };
    auto tick=[&](TimeMs now){ s.tick(now,send,send,read); };
    tick(200);
    CHECK(reads==std::vector{BufferMode::single});
    CHECK(s.switchMode(Part::single,true,201,send));
    CHECK(!s.savedSingle({2,8}) && !s.activeSingle());
    s.enablePatches(true);
    CHECK(s.requestPatch({2,8},202));
    tick(220);
    CHECK(sent.size()==3);
    tick(281);
    tick(301);
    CHECK(sent==std::vector<Bytes>{{0xb6,99,62},{0xb6,98,0},{0xb6,6,1},
                                   {0xb6,0,0},{0xb6,32,2},{0xc6,8}});
    s.receive(ProgramChange{0xc6,8},303);
    CHECK(s.sentSlot==PatchSlot{2,8} && !s.observedSlot);
    s.receive(ProgramChange{0xc3,71},305);
    s.receive(ProgramChange{0xce,6},309);
    CHECK(s.sentSlot==PatchSlot{2,8} && !s.observedSlot && s.armed && s.patchOutput());
    tick(500);
    CHECK(reads==std::vector{BufferMode::single,BufferMode::multi});
    s.receive(singleFixture(0,0,"Late Single"),501);
    CHECK(s.readPending() && !s.hasCurrent() && s.capture.latest().empty());
    s.receive(multiFixture(),505);
    CHECK(s.activeMulti() && s.activeMulti()->name=="Virtual Multi" && !s.readPending());
    CHECK(s.get(Part::a,attack).value()==0 && s.get(Part::b,attack).value()==127);
    CHECK(s.requestPatch(s.displayedSlot()->step(-1),510));
    tick(511);
    tick(517);
    CHECK(s.sentSlot==PatchSlot{2,7} && !s.hasCurrent() && s.armed);
    tick(720);
    s.receive(singleFixture(0,0,"Wrong mode"),725);
    tick(2600);
    CHECK(s.readStatus()==PatchRead::wrongMode && !s.hasCurrent() && s.routing.multi);
    CHECK(!s.switchMode(Part::b,true,2601,send));
    CHECK(s.switchMode(Part::single,true,2602,send)); // Explicit retry on Global
    CHECK(sent.back()==Bytes{0xb6,6,1});
    tick(2800);
    CHECK(reads.size()==4 && reads.back()==BufferMode::multi);
    CHECK(s.switchMode(Part::b,false,2801,send));
    tick(3000);
    CHECK(reads.size()==5 && reads.back()==BufferMode::single);
    CHECK(s.switchMode(Part::single,true,3001,send));
    tick(3200);
    CHECK(reads.size()==5); // Original Multi request must drain before a new one.
    s.receive(multiFixture(),3201);
    CHECK(!s.hasCurrent() && s.readPending());
    tick(3210);
    CHECK(reads.size()==6 && reads.back()==BufferMode::multi);
    s.receive(multiFixture(),3221);
    CHECK(s.hasCurrent() && s.activeMulti() && s.armed);
}

void testMulti() {
    const Routing route{true,1,2,3};
    auto frame=multiFixture();
    auto patch=MultiPatch::parse(frame);
    CHECK(patch && patch->original==frame && patch->name=="Virtual Multi");
    CHECK(patch->partNames[0]=="Left" && patch->partNames[1]=="Right");
    CHECK(!patch->read(true,-1) && !patch->read(false,512) && !patch->read(true,511,true));
    CHECK(!SinglePatch::parse(frame));
    for (int offset:{0,5,8,12,16,411,528,1038}) {
        auto bad=frame;
        bad[offset]=1;
        CHECK(!MultiPatch::parse(bad));
    }
    for (size_t n=0;n<frame.size();++n)
        CHECK(!MultiPatch::parse(std::span<const Byte>(frame).first(n)));
    Session s;
    s.configure({},false,true,true,0);
    CHECK(!s.importMulti(frame));
    s.receive(frame,1);
    CHECK(!s.hasCurrent() && s.capture.latest()==frame);
    s.configure(route,false,true,true,2);
    int reads=0;
    auto read=[&](BufferMode mode){ CHECK(mode==BufferMode::multi); ++reads; return true; };
    s.enableAutoRead(true,3);
    s.tick(210,noOutput,{},read);
    CHECK(reads==1 && s.log.back().bytes==Bytes{0xf0,0,0x20,0x29,1,0x11,1,0x33,0x42,0,0,0,0,0,0xf7});
    s.receive(singleFixture(0,0,"Wrong mode"),211);
    CHECK(s.readPending() && !s.hasCurrent());
    s.receive(frame,212);
    CHECK(s.hasCurrent() && s.activeMulti() && !s.activeSingle());
    checkPanel(s,frame,Part::a);
    checkPanel(s,frame,Part::b);
    CHECK(s.get(Part::a,attack).value()==0 && s.get(Part::b,attack).value()==127);
    CHECK(!s.get(Part::single,attack).value());
    for (auto& field:menuFields) if (field.menu=="Mod" && field.group=="Slot 1" && field.field=="Depth") {
        CHECK(s.menuValue(Part::a,field)==68 && s.menuValue(Part::b,field)==62);
    }
    s.switchLfo(Part::a);
    CHECK(s.get(Part::b,parameter(s.showingLfo4(Part::b)?"lfo_4_rate":"lfo_3_rate")).value()==49);
    s.switchLfo(Part::b);
    CHECK(s.get(Part::a,parameter(s.showingLfo4(Part::a)?"lfo_4_rate":"lfo_3_rate")).value()==46);
    CHECK(s.get(Part::b,parameter(s.showingLfo4(Part::b)?"lfo_4_rate":"lfo_3_rate")).value()==21);
    s.receive(CC{0xb2,86,44},220);
    CHECK(s.get(Part::a,attack).value()==0 && s.get(Part::b,attack).value()==44);
    CHECK(s.get(Part::b,attack).reference==127);
    s.receive(ProgramChange{0xc1,9},221);
    CHECK(!s.activeMulti() && s.readPending() && !s.get(Part::b,attack).value());
    CHECK(!s.displayedSlot()); // A part number alone cannot establish the parent slot.
    s.tick(430,noOutput,{},read);
    CHECK(reads==2);
    s.receive(frame,431);
    CHECK(s.importMulti(frame) && s.previewing() && !s.hasCurrent() && !s.canEdit(Part::a,attack));
    s.receive(ProgramChange{0xc0,18},500);
    s.tick(710,noOutput,{},read);
    CHECK(reads==3 && !s.previewing() && !s.activeMulti());
    s.receive(frame,711);
    CHECK(s.hasCurrent());
    if (const char* path=std::getenv("SUMMIT_TEST_MULTI"); path && *path) {
        std::ifstream in(path,std::ios::binary);
        Bytes original((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        s.configure(route,false,true,true,800);
        s.enableAutoRead(true,801);
        s.tick(1000,noOutput,{},read);
        s.receive(original,1010);
        CHECK(reads==4 && s.activeMulti() && s.activeMulti()->original==original);
        CHECK(s.activeMulti()->name==std::string(original.begin()+411,original.begin()+427).substr(0,s.activeMulti()->name.size()));
        checkPanel(s,original,Part::a);
        checkPanel(s,original,Part::b);
        for (auto part:{Part::a,Part::b}) if (!s.showingLfo4(part)) s.switchLfo(part);
        CHECK(s.get(Part::a,parameter(s.showingLfo4(Part::a)?"lfo_4_rate":"lfo_3_rate")).value()==original[366]);
        CHECK(s.get(Part::b,parameter(s.showingLfo4(Part::b)?"lfo_4_rate":"lfo_3_rate")).value()==original[878]);
        std::cout<<"Private Multi read passed for 55 controls per part.\n";
    }
}

void testPerformanceAndCurves() {
    constexpr auto p=Part::b;
    Session s;
    std::vector<CC> wire;
    auto send=[&](Performance g) { wire.push_back(g.bytes()); return true; };
    s.configure({true,1,2,3},false,true,true,1);
    CHECK(!s.perform(Part::single,Gesture::pitch,10,2,send));
    CHECK(!s.perform(p,Gesture::pitch,16384,2,send));
    CHECK(!s.perform(p,Gesture::animate1,2,2,send));
    CHECK(!s.perform(p,Gesture::modulation,-1,2,send));
    CHECK(wire.empty());
    CHECK(s.perform(p,Gesture::pitch,16383,2,send));
    CHECK(s.perform(p,Gesture::modulation,99,3,send));
    CHECK(s.perform(p,Gesture::animate1,1,4,send));
    CHECK(s.perform(p,Gesture::animate2,1,5,send));
    auto active=s.indicators(p);
    CHECK(active.wheels.pitch==16383 && active.wheels.modulation==99);
    CHECK(active.animate==std::array<int,2>{1,1});
    CHECK(!s.get(p,parameter("animate_1_hold")).live);
    s.releasePerformance(6,send);
    s.releasePerformance(7,send);
    CHECK(wire==std::vector<CC>{{0xe2,127,127},{0xb2,1,99},{0xb2,114,127},{0xb2,115,127},
        {0xe2,0,64},{0xb2,1,0},{0xb2,114,0},{0xb2,115,0}});
    CHECK(s.indicators(p).wheels==PerformanceState{});
    for (int ch=1;ch<=16;++ch) {
        for (int value=0;value<=16383;++value) {
            const Performance wheel{Gesture::pitch,ch,value};
            CHECK(wheel.valid());
            auto packet=wheel.bytes();
            CHECK(packet[0]==0xe0+ch-1 && packet[1]==value%128 && packet[2]==value/128);
            if (value<128) CHECK(Performance{Gesture::modulation,ch,value}.bytes()==CC{Byte(0xb0+ch-1),1,Byte(value)});
        }
    }
    s.receive(CC{0xe2,1,32},8);
    s.receive(CC{0xb1,1,123},9);
    s.receive(CC{0xb2,114,127},10);
    s.receive(CC{0xb2,115,127},10);
    CHECK(s.indicators(p).animate==std::array<int,2>{1,1});
    s.receive(CC{0xb2,115,0},10);
    CHECK(s.indicators(p).animate[1]==0);
    s.receive(CC{0xb2,114,1},10);
    for (int channel=1;channel<=16;++channel) for (auto kind:{Gesture::animate1,Gesture::animate2}) {
        for (int v=0;v<=127;++v) {
            const Performance pad{kind,channel,v,true};
            CHECK(pad.valid()==(v<=1));
            if (v>1) continue;
            const Byte id=kind==Gesture::animate1 ? 114 : 115;
            CHECK(pad.bytes()==CC{Byte(0xaf+channel),id,Byte(v?127:0)});
            CHECK(Performance{kind,channel,v,false}.bytes()==CC{Byte(0xaf+channel),id,Byte(v)});
        }
    }
    CHECK(s.indicators(p).wheels.pitch==4097 && s.indicators(Part::a).wheels.modulation==123);
    CHECK(s.indicators(p).animate[0]==1 && !s.get(p,parameter("animate_1_hold")).pending);
    s.tick(11,noOutput);
    CHECK(wire.size()==8);
    const int cutoff=parameter("filter_frequency");
    for (int i=0;i<256;++i) {
        s.receive(CC{0xb2,29,Byte(i/2)},12+i);
        s.receive(CC{0xb2,61,Byte((i%2)*64)},12+i);
        CHECK(s.get(p,cutoff).value()==i && !s.get(Part::a,cutoff).value());
    }
    s.receive(CC{0xb2,29,12},300);
    s.receive(CC{0xb2,61,20},301);
    CHECK(s.get(p,cutoff).value()==255 && !s.get(p,cutoff).physical);
    s.configure({},true,true,true,302);
    CHECK(s.perform(Part::single,Gesture::animate2,1,303,send));
    CHECK(s.indicators(Part::single).animate[1]==1);
    s.releasePerformance(304,send);
    CHECK(wire.size()==8 && s.indicators(Part::single).animate[1]==0);
    int wave=parameter("lfo_3_wave");
    auto next=(s.indicators(Part::single).lfoType[2]+1)%4;
    CHECK(s.edit(Part::single,wave,next,304));
    CHECK(s.indicators(Part::single).lfoType[2]==next);
    s.simulatePatch(1,305);
    CHECK(!s.get(Part::single,wave).pending);

    using namespace curves;
    Filter f{0,0,128,0};
    CHECK(f.response(0)>-1 && f.response(255)<-50);
    const auto db=f.response(255);
    f.slope=1;
    CHECK(std::abs(f.response(255)-2*db)<.001);
    f.shape=2;
    CHECK(f.response(255)>-1 && f.response(0)<-50);
    f.shape=1;
    CHECK(f.response(128)>f.response(0) && f.response(128)>f.response(255));
    const auto peak=f.response(128);
    f.resonance=127;
    CHECK(f.response(128)>peak+10);
    f.cutoff=33;
    CHECK(f.response(33)>f.response(128));
    f.shape=3;
    CHECK(!f.ready());
    for (int i=0;i<9;++i) { f.dual=i; CHECK(f.ready() && std::isfinite(f.response(32))); }
    CHECK(lfo(0,.5)==1 && lfo(0,0)==-1 && lfo(1,.25)==.5 && lfo(2,.75)==-1);
    CHECK(lfo(3,.1)==lfo(3,.8) && lfo(3,.8)!=lfo(3,1.25));
}

void testKnobTargetsAndMotion() {
    Session s;
    s.configure({true,1,2,3},false,true,true,0);
    s.enable(true);
    const auto part=Part::b;
    auto target=[&](const char* name){return registry[s.knobTarget(part,parameter(name))].id;};
    CHECK(target("oscillator_1_manual_shape")=="oscillator_1_manual_shape");
    CHECK(s.edit(part,parameter("oscillator_1_shape_source"),2,1));
    CHECK(target("oscillator_1_manual_shape")=="oscillator_1_lfo1_shape");
    CHECK(s.knobTarget(Part::a,parameter("oscillator_1_manual_shape"))==parameter("oscillator_1_manual_shape"));
    CHECK(s.edit(part,parameter("fm_osc3_1_source"),1,2));
    CHECK(target("fm_osc3_1_manual_amount")=="fm_osc3_1_modenv_amount");
    CHECK(s.edit(part,parameter("delay_sync"),1,3));
    CHECK(target("delay_time")=="delay_sync_time");
    CHECK(s.edit(part,parameter("lfo_3_4_select"),1,4));
    CHECK(target("lfo_3_rate")=="lfo_4_rate");
    CHECK(s.edit(part,parameter("lfo_4_sync"),1,5));
    CHECK(target("lfo_3_rate")=="lfo_4_sync_rate");
    CHECK(s.edit(part,parameter("lfo_2_range"),2,6));
    CHECK(target("lfo_2_rate")=="lfo_2_sync_rate");
    CHECK(s.edit(part,parameter("filter_env_select"),1,7));
    CHECK(target("filter_ampenv_filter")=="filter_modenv1_filter");
    s.receive(Bytes{0x92,62,120},8);
    CHECK(s.keys(part)[62]==120 && !s.keys(Part::a)[62]);
    s.enable(false);
    CHECK(target("lfo_3_rate")=="lfo_3_rate");
    curves::Readings base;
    curves::Motion m;
    PanelReadings lights;
    base.filter={0,1,106,34};
    base.lfos[0]={0,128,0};
    base.envelopes.fill({16,20,80,35,0,0,0});
    Routes routes;
    routes[0]={"Animate1","Direct","FiltFreq",32};
    routes[1]={"ModWheel","Direct","Filt Res",48};
    routes[2]={"ModWheel","Animate1","ModEnv1A",-12};
    auto step=[&](double dt){m.step(base,lights,routes,s.keys(part),64,64,128,0,dt);};
    step(.03);
    CHECK(m.voices[0].level>0 && m.visual.filter==base.filter);
    const auto first=m.phase[0];
    lights.animate[0]=1;
    lights.wheels.modulation=127;
    step(.1);
    CHECK(m.visual.filter.cutoff>106 && m.visual.filter.resonance>34);
    CHECK(m.visual.envelopes[1].attack==0 && m.phase[0]>first);
    lights.animate[0]=0;
    lights.wheels.modulation=0;
    s.receive(Bytes{0x82,62,0},9);
    for (int i=0;i<50;++i) step(.02);
    CHECK(!m.voices[0].active && !m.voices[0].level && m.visual==base);
    routes[0]={"LFO1+/-","Direct","FiltFreq",63};
    step(.04);
    auto cutoff=m.visual.filter.cutoff;
    step(.1);
    CHECK(m.visual.filter.cutoff!=cutoff && base.filter.cutoff==106);
    base.filter.cutoff=-1;
    step(.1);
    CHECK(m.visual.filter.cutoff==-1);
    curves::Motion::Voice voice;
    curves::Envelope loop{0,0,40,1,10,0,1,2};
    voice.step(loop,true,true,.13);
    CHECK(voice.cycles==2 && voice.position<.1);
    voice.step(loop,true,false,.2);
    CHECK(voice.cycles==2 && std::abs(voice.level-40./127)<.0001);
    loop.repeats=127;
    voice.step(loop,true,false,.2);
    CHECK(voice.cycles>2);
    voice.step(loop,false,false,.01);
    loop.attack=127;
    voice.step(loop,false,false,.05);
    CHECK(!voice.active);
    s.tick(200,noOutput);
}

void testKeyboardAndIndicators() {
    Session s;
    s.configure({},false,true,true,0);
    std::vector<std::array<Byte,3>> sent;
    auto send=[&](Note n){ CHECK(n.valid()); sent.push_back(n.bytes()); return true; };
    CHECK(!s.playKey(Part::a,60,100,1,send) && !s.playKey(Part::single,-1,1,1,send));
    CHECK(!s.playKey(Part::single,128,1,1,send) && !s.playKey(Part::single,60,0,1,send));
    CHECK(!s.playKey(Part::single,60,128,1,send) && sent.empty());
    for (int ch=1;ch<=16;++ch) {
        s.configure({false,ch,2,3},false,true,false,1);
        for (int note=0;note<=127;++note) {
            auto velocity=1+note%127;
            CHECK(s.playKey(Part::single,note,velocity,2,send));
            CHECK(sent.back()==std::array<Byte,3>{Byte(0x90+ch-1),Byte(note),Byte(velocity)});
            CHECK(s.keys()[note]==velocity);
            s.releaseKey(3,send);
            CHECK(sent.back()==std::array<Byte,3>{Byte(0x80+ch-1),Byte(note),0});
            CHECK(!s.keys()[note]);
        }
    }
    s.configure({true,1,2,3},false,true,true,4);
    sent.clear();
    s.receive(Bytes{0x91,64,77},5);
    s.receive(Bytes{0x92,64,89},6);
    s.receive(Bytes{0x95,67,92},6);
    CHECK(s.keys()[64]==89 && !s.keys()[67]);
    s.receive(Bytes{0x92,64,0},7);
    CHECK(s.keys()[64]==77);
    s.receive(Bytes{0x81,64,30},8);
    CHECK(!s.keys()[64]);
    s.receive(Bytes{0x90,60,127},9);
    CHECK(s.keys()[60]==127);
    s.receive(CC{0xb0,123,0},10);
    s.tick(11,noOutput);
    CHECK(!s.keys()[60] && sent.empty());
    CHECK(s.playKey(Part::b,63,80,12,send));
    CHECK(s.playKey(Part::a,65,90,13,send));
    s.releaseKey(14,send);
    s.releaseKey(15,send);
    CHECK(sent==std::vector<std::array<Byte,3>>{{0x90,63,80},{0x80,63,0},{0x90,65,90},{0x80,65,0}});
    sent.clear();
    s.keyboardLayout=0;
    CHECK(s.playKey(Part::b,61,81,15,send) && s.keys()[61]==81);
    s.releaseKey(15,send);
    CHECK(!s.keys()[61] && sent==std::vector<std::array<Byte,3>>{
        {0x91,61,81},{0x92,61,81},{0x81,61,0},{0x82,61,0}});
    sent.clear();
    CHECK(!s.playKey(Part::a,60,80,15,[&](Note n){return n.channel!=3 && send(n);}));
    CHECK(!s.keys()[60] && sent==std::vector<std::array<Byte,3>>{{0x91,60,80},{0x81,60,0}});
    sent.clear();
    s.keyboardLayout=1;
    CHECK(s.playKey(Part::b,59,78,15,send));
    CHECK(s.playKey(Part::a,60,79,15,send));
    s.keyboardLayout=2;
    CHECK(s.playKey(Part::b,58,80,15,send));
    s.releaseKey(15,send);
    CHECK(sent==std::vector<std::array<Byte,3>>{{0x91,59,78},{0x81,59,0},
        {0x92,60,79},{0x82,60,0},{0x92,58,80},{0x82,58,0}});
    s.configure({},true,true,true,16);
    CHECK(s.keyboardLayout==-1);
    sent.clear();
    CHECK(s.playKey(Part::single,36,95,17,send));
    s.releaseKey(18,send);
    CHECK(sent.empty() && !s.keys()[36]);
    s.configure({},false,true,true,19);
    auto data=singleFixture(0,0,"Test indicators");
    data[48]=4;
    data[52]=63;
    data[70]=3;
    data[141]=1;
    data[142]=3;
    data[185]=2;
    data[189]=3;
    data[215]=1;
    data[222]=1;
    data[232]=2;
    data[244]=2;
    data[259]=1;
    data[260]=1;
    data[266]=14;
    data[267]=0;
    data[269]=18;
    data[330]=8;
    data[331]=0;
    data[332]=42;
    data[333]=9;
    data[386]=1;
    data[388]=1;
    data[389]=1;
    s.receive(data,20);
    auto lights=s.indicators(Part::single);
    CHECK(lights.voice==4 && lights.octave==63 && lights.wave[0]==3 && lights.shape==3 && lights.slope==1);
    CHECK(lights.lfoSync[0]==2 && lights.lfoType[0]==3 && lights.lfoSync[3]==1 && s.showingLfo4(Part::single));
    CHECK(lights.loop[0]==1 && lights.reverb==2 && lights.chorus==2 && lights.bypass==1 && lights.delay==1);
    CHECK(lights.arp==1 && lights.latch==1 && lights.assignments[0]==1 && lights.assignments[1]==1);
    auto routes=s.routes(Part::single);
    CHECK(routes[0].a=="Animate1" && routes[0].depth==4 && routes[0].destination=="FiltFreq");
    CHECK(routes[16].a=="Animate2" && routes[16].depth==-22 && routes[16].destination=="Rev Time");
    s.receive(CC{0xb0,114,1},21);
    CHECK(s.indicators(Part::single).animate[0]==1);
    s.receive(CC{0xb0,114,0},22);
    s.receive(CC{0xb0,99,0},23);
    s.receive(CC{0xb0,98,69},24);
    s.receive(CC{0xb0,6,1},25);
    CHECK(s.indicators(Part::single).lfoType[0]==1 && s.indicators(Part::single).animate[0]==0);
    CHECK(s.indicators(Part::single,true).lfoType[0]==3);
    CHECK(s.receivedPatch() && *s.receivedPatch()==data);
    s.receive(ProgramChange{0xc0,3},26);
    CHECK(s.indicators(Part::single).lfoType[0]==-1 && !s.routes(Part::single)[0].depth);
    CHECK(!s.receivedPatch());
    CHECK(s.importSingles(data)==1 && !s.playKey(Part::single,60,90,27,send) && sent.empty());
    CHECK(!s.receivedPatch());
}

void testInitialiseAndMatrix() {
    Session s;
    const auto part=Part::single;
    auto old=singleFixture(0,0,"Before");
    auto init=singleFixture(0,0,"Init Patch");
    init[144]=0;
    init[266]=0;
    init[268]=64;
    int reads=0;
    auto read=[&](BufferMode mode) {
        CHECK((mode==BufferMode::multi)==s.routing.multi);
        ++reads;
        return true;
    };
    auto tick=[&](TimeMs now) {
        s.checkForSilentChanges(now);
        s.tick(now,noOutput,{},read);
    };
    s.configure({},false,true,true,0);
    s.enable(true);
    s.enableAutoRead(true,0);
    s.receive(CC{0xb0,32,1},1);
    s.receive(ProgramChange{0xc0,8},2);
    tick(200);
    s.receive(old,205);
    s.patchName="Old label";
    CHECK(s.hasCurrent() && s.displayedSlot()==PatchSlot{1,8});
    tick(1704);
    s.receive(Bytes{0x90,60,100},1705);
    tick(2600);
    CHECK(reads==1);
    s.receive(Bytes{0x80,60,0},2610);
    tick(3000);
    CHECK(reads==1);
    tick(3110);
    CHECK(reads==2 && s.backgroundRead());
    tick(3120);
    s.receive(init,3130);
    CHECK(!s.backgroundRead() && s.armed && s.autoReading() && s.patchName.empty());
    CHECK(!s.displayedSlot() && s.activeSingle()->name=="Init Patch");
    CHECK(s.routes(part)[0].depth==0 && s.get(part,resonance).reference==0);
    const int depth=parameter("mod_matrix_16_depth");
    const int source=parameter("mod_matrix_16_source1");
    for (auto cc:encode(depth,1,32)) s.receive(cc,3200);
    CHECK(s.routes(part)[15].depth==-32);
    auto edited=init;
    edited[326]=15;
    edited[328]=32;
    edited[329]=19;
    tick(4700);
    CHECK(reads==3);
    for (auto cc:encode(source,1,14)) s.receive(cc,4701);
    s.receive(edited,4702);
    auto route=s.routes(part)[15];
    CHECK(route.a=="Animate1" && route.depth==-32 && route.destination=="Filt Res");
    CHECK(s.perform(part,Gesture::modulation,90,5200,[](Performance){return true;}));
    tick(6300);
    CHECK(s.backgroundRead());
    auto revision=s.backupRevision;
    s.receive(edited,6305);
    CHECK(s.backupRevision==revision && s.routes(part)[15].a=="Animate2");
    s.enableAutoRead(false,6306);
    tick(8300);
    CHECK(reads==4 && !s.readPending());
    s.enableAutoRead(true,8301);
    tick(8400);
    tick(10300);
    tick(14000);
    CHECK(s.readStatus()==PatchRead::timedOut && reads==5);
    s.configure({true,1,2,3},false,true,true,15000);
    s.enable(true);
    s.enableAutoRead(true,15001);
    tick(15200);
    auto both=multiFixture();
    s.receive(both,15205);
    const auto a=s.get(Part::a,resonance);
    tick(16800);
    std::copy_n(init.begin()+16,16,both.begin()+528);
    both[512+144]=0;
    s.receive(both,16802);
    CHECK(s.get(Part::b,resonance).reference==0 && s.get(Part::a,resonance)==a);
    CHECK(s.routing.multi && s.activeMulti()->partNames[1]=="Init Patch");
    for (auto cc:encode(parameter("fx_mod_matrix_4_source2"),3,7)) s.receive(cc,16900);
    CHECK(s.routes(Part::b)[19].b=="Animate1" && s.routes(Part::a)[19].b=="Direct");
    tick(18400);
    s.receive(CC{0xb0,62,1},18402);
    CHECK(!s.routing.multi && s.readPending() && s.armed);
    s.receive(both,18403);
    tick(18600);
    s.receive(init,18601);
    CHECK(s.hasCurrent() && !s.activeMulti() && s.activeSingle()->name=="Init Patch");
    s.enablePatches(true);
    CHECK(s.requestPatch({4,0},18700));
    std::vector<CC> bank;
    auto selectBank=[&](CC cc){bank.push_back(cc);return true;};
    s.tick(18700,selectBank,[](ProgramChange){return false;});
    CHECK(bank==std::vector<CC>{{0xb0,0,0},{0xb0,32,4}});
    s.tick(18705,noOutput,[](ProgramChange pc){CHECK(pc==ProgramChange{0xc0,0});return true;});
    CHECK(s.sentSlot==PatchSlot{4,0} && !s.hasCurrent() && s.readPending());
    tick(18900);
    s.receive(old,18901); // A replaced D000 must display what the instrument actually returned.
    CHECK(s.activeSingle()->name=="Before" && s.get(part,resonance).value()==39);
    s.configure({},true,true,true,20000);
    CHECK(s.requestPatch({4,0},20001));
    CHECK(s.patchName=="Init Patch" && s.displayValue(part,"filter_frequency")==255);
    for (const auto& slot:s.routes(part)) CHECK(slot.depth==0 && slot.a=="Direct" && slot.b=="Direct");
    CHECK(s.edit(part,depth,84,20002) && s.routes(part)[15].depth==20);
    s.tick(20003,noOutput);
    s.tick(20200,noOutput);
    CHECK(s.get(part,depth).live==84 && !s.get(part,depth).pending);
    s.configure({true,1,2,3},true,true,true,21000);
    CHECK(s.requestPatch({4,0},21001) && s.patchName=="Init Multi");
    for (const auto p:{Part::a,Part::b}) CHECK(s.get(p,resonance).value()==0);
}

void testCurrentReads() {
    const auto single=Part::single;
    auto old=singleFixture(0,0,"Old sound");
    auto fresh=singleFixture(0,0,"New sound");
    fresh[144]=90;
    fresh[160]=0;
    Session s;
    int count=0;
    auto read=[&](BufferMode mode){ CHECK(mode==BufferMode::single); ++count; return true; };
    auto tick=[&](TimeMs now){ s.tick(now,noOutput,{},read); };
    s.configure({},false,true,true,0);
    tick(1);
    CHECK(!count);
    s.enableAutoRead(true,2);
    CHECK(s.readPending() && !s.patchOutput() && !s.armed);
    tick(110);
    CHECK(!count);
    tick(200);
    CHECK(count==1 && s.readStatus()==PatchRead::waiting && !s.requestCurrent(201));
    CHECK(s.log.back().direction=="OUT" && s.log.back().bytes==
          Bytes{0xf0,0,0x20,0x29,1,0x11,1,0x33,0x40,0,0,0,0,0,0xf7});
    s.receive(old,205);
    CHECK(s.hasCurrent() && s.capture.latest().empty() && !s.readPending());
    checkPanel(s,old);
    s.receive(CC{0xb0,86,50},210);
    s.receive(ProgramChange{0xc1,8},220); // Unrelated channel
    tick(450);
    CHECK(s.get(single,attack).value()==50 && count==1);
    // The instrument may omit the bank. The sound can still be read.
    s.receive(ProgramChange{0xc0,8},500);
    CHECK(!s.activeSingle() && !s.get(single,attack).value() && s.readPending());
    s.receive(ProgramChange{0xc0,9},600);
    tick(710);
    CHECK(count==1);
    tick(800);
    CHECK(count==2 && !s.observedSlot);
    s.receive(CC{0xb0,32,2},810);
    s.receive(ProgramChange{0xc0,10},811);
    tick(1050);
    CHECK(count==2); // Do not overlap untagged requests.
    s.receive(old,1060);
    CHECK(!s.activeSingle() && !s.get(single,attack).value());
    tick(1080);
    CHECK(count==3);
    s.receive(CC{0xb0,86,103},1081);
    s.receive(fresh,1082);
    CHECK(s.observedSlot==PatchSlot{2,10} && s.activeSingle()->name=="New sound");
    CHECK(s.get(single,attack).live==103 && s.get(single,attack).reference==0);
    CHECK(s.get(single,resonance).value()==90 && !s.get(single,resonance).stored);
    CHECK(!s.armed && !s.patchOutput() && !s.readPending());
    // Explicit application selection clears the old sound before reading the next one.
    s.enablePatches(true);
    CHECK(s.requestPatch({3,17},1100));
    auto bank=[](const CC&) { return true; };
    auto pc=[](const ProgramChange& p){ CHECK(p==ProgramChange{0xc0,17}); return true; };
    s.tick(1101,bank,pc,read);
    s.tick(1106,bank,pc,read);
    CHECK(count==3 && s.sentSlot==PatchSlot{3,17} && !s.get(single,resonance).value());
    tick(1300);
    CHECK(count==4);
    s.receive(fresh,1310);
    CHECK(!s.observedSlot && s.sentSlot==PatchSlot{3,17});
    checkPanel(s,fresh);
    // A bank entry, truncated reply, or request echo cannot complete a read.
    s.receive(ProgramChange{0xc0,23},1400);
    tick(1600);
    s.receive(singleFixture(2,9,"Stored"),1610);
    s.receive(currentRequest(BufferMode::single),1620);
    auto truncated=fresh;
    truncated.erase(truncated.begin()+120);
    s.receive(truncated,1630);
    CHECK(!s.activeSingle() && s.readPending());
    tick(3600);
    tick(6000);
    CHECK(count==5 && s.readStatus()==PatchRead::timedOut && !s.get(single,attack).value());
    CHECK(s.requestCurrent(6001));
    tick(6200);
    s.receive(fresh,6201);
    CHECK(count==6 && s.hasCurrent() && !s.readPending());
    checkPanel(s,fresh);
    CHECK(s.requestCurrent(6210));
    s.tick(6500,noOutput,{},[](BufferMode){return false;});
    CHECK(s.readStatus()==PatchRead::failed);
    s.enableAutoRead(false,6501);
    s.receive(ProgramChange{0xc0,12},6502);
    tick(6900);
    CHECK(count==6 && !s.readPending());
    s.enableAutoRead(true,6901);
    tick(7100);
    CHECK(count==7 && s.importSingles(old)==1 && s.previewing());
    s.receive(fresh,7101);
    CHECK(s.previewing() && s.activeSingle()->name=="Old sound" && !s.requestCurrent(7110));
    s.receive(ProgramChange{0xc0,19},7200);
    tick(7400);
    CHECK(count==8);
    s.loss(1,7410);
    s.receive(old,7420);
    tick(7600);
    CHECK(!s.activeSingle() && !s.readPending() && count==8);
    s.receive(ProgramChange{0xc0,7},7650);
    tick(7900);
    s.configure({},false,true,true,7901);
    s.enableAutoRead(true,7902);
    s.receive(old,7903);
    CHECK(!s.activeSingle());
    tick(8100);
    s.receive(fresh,8110);
    CHECK(count==10 && s.activeSingle()->name=="New sound");
    for (int i=0;i<4;++i) {
        s.configure({i==0,i==1 ? 17 : 1,2,i==0 ? 2 : 3},i==2,i!=3,true,8200);
        s.enableAutoRead(true,8201);
        CHECK(!s.autoReading() && !s.requestCurrent(8202));
        tick(8800);
        CHECK(count==10);
    }
}

void testPatchSelection() {
    const PatchSlot c17{3,17};
    CHECK(c17.code()=="C017");
    CHECK(PatchSlot{1,0}.offset(-514,false)==PatchSlot{4,126});
    CHECK(PatchSlot{4,127}.offset(514,false)==PatchSlot{1,1});
    CHECK(PatchSlot{2,17}.offset(-6,true)==PatchSlot{4,17});
    CHECK(PatchSlot{4,17}.offset(6,true)==PatchSlot{2,17});
    CHECK(PatchSlot{1,0}.step(-1)==PatchSlot{4,127});
    CHECK(PatchSlot{4,127}.step(1)==PatchSlot{1,0});
    for (int i=0;i<512;++i) {
        PatchSlot slot{1+i/128,i%128};
        CHECK(slot.valid() && slot.step(1).step(-1)==slot);
    }
    Decoder decoder;
    decoder.decode(CC{0xb0,32,3},0);
    CHECK(!decoder.decode(ProgramChange{0xc1,17},1).bank);
    CHECK(decoder.decode(ProgramChange{0xc0,17},2).bank==3);
    CHECK(!decoder.decode(ProgramChange{0xc0,18},3).bank);
    decoder.decode(CC{0xb0,32,4},10);
    CHECK(!decoder.decode(ProgramChange{0xc0,18},511).bank);
    decoder.decode(CC{0xb0,0,1},520);
    decoder.decode(CC{0xb0,32,2},521);
    CHECK(!decoder.decode(ProgramChange{0xc0,18},522).bank);
    for (int b=0;b<128;++b) {
        decoder.decode(CC{0xbf,0,0},600);
        decoder.decode(CC{0xbf,32,Byte(b)},601);
        CHECK(decoder.decode(ProgramChange{0xcf,127},602).bank==(b>=1 && b<=4 ? b:0));
    }

    Session s;
    std::vector<Bytes> sent;
    auto send=[&](const auto& data) { sent.emplace_back(data.begin(),data.end()); return true; };
    s.configure({},false,true,true,0);
    s.enable(true);
    CHECK(!s.requestPatch(c17,1));
    s.enablePatches(true);
    for (auto bad : {PatchSlot{0,0},PatchSlot{5,0},PatchSlot{1,-1},PatchSlot{1,128}})
        CHECK(!s.requestPatch(bad,1));
    s.receive(CC{0xb0,79,20},2);
    CHECK(s.edit(Part::single,resonance,42,3));
    CHECK(s.requestPatch(c17,4) && !s.armed && s.patchPending());
    CHECK(!s.get(Part::single,resonance).pending && !s.requestPatch({3,18},5));
    s.tick(5,send,send);
    CHECK(sent==std::vector<Bytes>{{0xb0,0,0},{0xb0,32,3}});
    s.tick(6,send,send);
    CHECK(sent.size()==2 && !s.sentSlot);
    s.tick(21,send,send);
    CHECK(sent==std::vector<Bytes>{{0xb0,0,0},{0xb0,32,3},{0xc0,17}});
    CHECK(s.armed && !s.program && !s.observedSlot && s.sentSlot==c17 && s.patchOutput());
    CHECK(!s.get(Part::single,resonance).live && !s.patchPending());
    CHECK(!s.requestPatch(c17,22));
    s.receive(ProgramChange{0xc0,9},19);
    CHECK(!s.program && s.sentSlot==c17 && s.log.back().bytes==Bytes{0xc0,9});
    s.receive(CC{0xb0,0,0},30);
    s.receive(CC{0xb0,32,3},31);
    s.receive(ProgramChange{0xc0,17},32);
    CHECK(s.program==17 && s.observedSlot==c17 && !s.sentSlot);
    s.receive(ProgramChange{0xc0,18},33);
    CHECK(s.armed && !s.displayedSlot() && s.program==18);
    s.tick(50,noOutput);
    CHECK(s.requestPatch({4,127},110));
    s.tick(111,send,send);
    s.receive(CC{0xb0,32,2},112);
    s.tick(120,noOutput,send);
    CHECK(!s.armed && !s.patchOutput() && sent.size()==5);

    for (int ch=1;ch<=16;++ch) {
        s.configure({false,ch,2,3},false,true,true,0);
        s.enablePatches(true);
        CHECK(s.requestPatch({4,127},1));
        sent.clear();
        s.tick(1,send,send);
        s.tick(12,send,send);
        CHECK(sent==std::vector<Bytes>{{Byte(0xaf+ch),0,0},{Byte(0xaf+ch),32,4},{Byte(0xbf+ch),127}});
    }
    s.configure({true,16,2,3},false,true,true,0);
    s.enablePatches(true);
    CHECK(s.requestPatch(c17,1));
    sent.clear();
    s.tick(2,send,send);
    s.tick(20,send,send);
    CHECK(sent.back()==Bytes{0xcf,17});
    s.receive(CC{0xb1,32,3},21);
    s.receive(ProgramChange{0xc1,17},22);
    CHECK(s.sentSlot==c17 && !s.observedSlot && s.patchOutput() && s.programChannel==2);
    CHECK(s.displayedSlot()->step(1)==PatchSlot{3,18});
    s.receive(CC{0xbf,32,4},24);
    s.receive(ProgramChange{0xcf,52},25);
    s.receive(CC{0xb2,32,1},26);
    s.receive(ProgramChange{0xc2,7},27);
    CHECK(s.observedSlot==PatchSlot{4,52} && !s.sentSlot && s.programChannel==3);
    CHECK(s.displayedSlot()->step(-1)==PatchSlot{4,51});
    s.receive(ProgramChange{0xcf,5},28);
    CHECK(!s.displayedSlot() && s.program==5);
    for (int conflicting:{0,1}) {
        s.configure({true,16,2,3},false,true,true,100);
        s.enablePatches(true);
        CHECK(s.requestPatch(c17,101));
        s.tick(103,send,send);
        s.tick(118,send,send);
        if (conflicting) s.receive(CC{0xbf,32,77},120);
        s.receive(ProgramChange{0xcf,17},conflicting ? 121 : 650);
        CHECK(!s.displayedSlot()); // Conflict or too late to retain a submitted location.
    }
    for (int reason=0;reason<9;++reason) {
        s.configure({},false,true,true,0);
        s.enablePatches(true);
        CHECK(s.requestPatch(c17,1));
        sent.clear();
        s.tick(2,send,send);
        switch (reason) {
            case 0: s.loss(1,3); break;
            case 1: s.enablePatches(false); break;
            case 2: s.configure({},false,false,true,3); break;
            case 3: s.receive(ProgramChange{0xc0,12},3); break;
            case 4: s.receive(Bytes{0xff},3); break;
            case 5: s.partial(10,3); break;
            case 6: s.tick(505,send,send); break;
            case 7: s.tick(10,send,[](const ProgramChange&){return false;}); break;
            case 8: s.configure({false,3},false,true,true,3); break;
        }
        s.tick(520,send,send);
        CHECK(sent.size()==2 && !s.patchOutput() && !s.sentSlot && !s.patchPending());
    }
    s.configure({},false,true,true,0);
    s.enablePatches(true);
    CHECK(s.requestPatch(c17,1));
    s.tick(2,[](const CC&){return false;},send);
    CHECK(!s.patchOutput() && !s.patchPending());
    s.configure({},true,true,true,0);
    CHECK(s.requestPatch(c17,1) && s.observedSlot==c17 && !s.patchName.empty());
    s.tick(20,noOutput,send);
    CHECK(sent.size()==2 && !s.sentSlot && !s.patchOutput());
}

void testTransfersAndLoss() {
    Session s;
    const Bytes frame{0xF0, 0x7D, 1, 0, 127, 0xF7};
    s.configure({}, false, true, true, 0);
    s.receive(frame, 1);
    CHECK(s.capture.latest() == frame);
    s.partial(8, 2);
    CHECK(s.capture.latest().empty());
    s.partial(16, 100);
    const auto entries = s.log.size();
    s.tick(2100, noOutput);
    CHECK(s.log.size() == entries);
    s.tick(2101, noOutput);
    CHECK(s.log.size() == entries + 1 && s.log.back().description.find("timeout") != std::string::npos);
    s.partial(2, 2200);
    s.receive(frame, 2201);
    CHECK(s.capture.setA());
    s.tick(4300, noOutput);
    CHECK(s.log.back().bytes == frame);
    s.receive(Bytes{0xF0, 0x7D}, 4301);
    CHECK(s.capture.latest().empty() && s.capture.a() == frame);
    s.enable(true);
    s.receive(CC{0xB0, 79, 33}, 4302);
    CHECK(s.edit(Part::single, resonance, 40, 4303));
    s.loss(2, 4304);
    CHECK(!s.armed && !s.get(Part::single, resonance).live);
    s.enable(true);
    s.tick(4400, noOutput);
    s.receive(Bytes{0xFF}, 4401);
    CHECK(!s.armed);
    s.clearLog();
    for (int i = 0; i < 4100; ++i)
        s.receive(Bytes{0xF8}, 4500 + i);
    CHECK(s.log.size() == 4096 && s.discarded == 4);
    s.clearLog();
    CHECK(s.log.empty() && s.discarded == 0);
}
} // namespace

int main(int argc, char** argv) {
    try {
        CHECK(argc == 2);
        testWireFixtures();
        testRoundTrips();
        testDecoder();
        testSimulation();
        testLocalControls();
        testHardwareQueue();
        testRouting();
        testPerformanceAndCurves();
        testKnobTargetsAndMotion();
        testKeyboardAndIndicators();
        testCurrentReads();
        testInitialiseAndMatrix();
        testMulti();
        testMultiSelection();
        testSoundMenuReadback();
        testUnisonLamps();
        testPerformanceRouting();
        testPatchSelection();
        testSnapshots();
        testButtonSync();
        testModes();
        testSummitChannelsAndInit();
        testScreenButtons();
        testRandomPatch();
        testMatrixPages();
        testSharedChannels();
        testTransfersAndLoss();
        std::ofstream evidence(argv[1]);
        for (int id : summit::editorIds)
            evidence << summit::registry[id].id << '\n';
        evidence.close();
        CHECK(evidence.good());
        std::cout << "Protocol and offline simulation tests passed for "
                  << summit::editorIds.size() << " controls.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
