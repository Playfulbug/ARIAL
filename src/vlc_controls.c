#include "vlc_controls.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static double clamp_double(double val, double min, double max) {
    if (val < min) return min;
    if (val > max) return max;
    return val;
}

void arial_vlc_show_osd(mpv_handle *mpv, const char *format, ...) {
    if (!mpv || !format) return;

    char buffer[256];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    const char *cmd[] = {"show-text", buffer, "2000", NULL};
    mpv_command_async(mpv, 0, cmd);
}

static void apply_equalizer_filter(ArialVlcState *state, mpv_handle *mpv) {
    if (!state || !mpv) return;

    if (!state->eq.enabled) {
        /* Clear audio filters */
        mpv_set_property_string(mpv, "af", "");
        arial_vlc_show_osd(mpv, "Equalizer: Off");
        return;
    }

    /* Build dynamic FFmpeg audio filter string */
    char filter_chain[1024];
    int offset = snprintf(filter_chain, sizeof(filter_chain),
                          "lavfi=[volume=volume=%.1fdB", state->eq.preamp);

    for (int i = 0; i < ARIAL_EQ_BANDS; ++i) {
        offset += snprintf(filter_chain + offset, sizeof(filter_chain) - (size_t)offset,
                           ",equalizer=f=%.1f:width_type=o:w=1.0:g=%.1f",
                           ARIAL_EQ_FREQUENCIES[i], state->eq.bands[i]);
        if (offset >= (int)sizeof(filter_chain) - 1) break;
    }

    snprintf(filter_chain + offset, sizeof(filter_chain) - (size_t)offset, "]");
    mpv_set_property_string(mpv, "af", filter_chain);
}

void arial_vlc_init(ArialVlcState *state, mpv_handle *mpv) {
    if (!state) return;

    state->speed = 1.0;
    state->pitch_correction = true;
    state->audio_delay_ms = 0;
    state->sub_delay_ms = 0;

    state->video.brightness = 0.0;
    state->video.contrast = 0.0;
    state->video.saturation = 0.0;
    state->video.gamma = 0.0;
    state->video.hue = 0.0;

    state->eq.preamp = 0.0;
    state->eq.enabled = false;
    for (int i = 0; i < ARIAL_EQ_BANDS; ++i) {
        state->eq.bands[i] = 0.0;
    }

    if (mpv) {
        int pitch_flag = 1;
        mpv_set_property(mpv, "audio-pitch-correction", MPV_FORMAT_FLAG, &pitch_flag);
        arial_vlc_reset_video_filters(state, mpv);
    }
}

void arial_vlc_eq_set_preamp(ArialVlcState *state, mpv_handle *mpv, double gain_db) {
    if (!state) return;
    state->eq.preamp = clamp_double(gain_db, -20.0, 20.0);
    apply_equalizer_filter(state, mpv);
    arial_vlc_show_osd(mpv, "Preamp: %+.1f dB", state->eq.preamp);
}

void arial_vlc_eq_set_band(ArialVlcState *state, mpv_handle *mpv, int band_index, double gain_db) {
    if (!state || band_index < 0 || band_index >= ARIAL_EQ_BANDS) return;
    state->eq.bands[band_index] = clamp_double(gain_db, -20.0, 20.0);
    apply_equalizer_filter(state, mpv);
}

void arial_vlc_eq_set_enabled(ArialVlcState *state, mpv_handle *mpv, bool enabled) {
    if (!state) return;
    state->eq.enabled = enabled;
    apply_equalizer_filter(state, mpv);
    if (enabled) {
        arial_vlc_show_osd(mpv, "Equalizer: Enabled");
    }
}

void arial_vlc_eq_apply_preset_flat(ArialVlcState *state, mpv_handle *mpv) {
    if (!state) return;
    state->eq.preamp = 0.0;
    for (int i = 0; i < ARIAL_EQ_BANDS; ++i) {
        state->eq.bands[i] = 0.0;
    }
    state->eq.enabled = true;
    apply_equalizer_filter(state, mpv);
    arial_vlc_show_osd(mpv, "EQ Preset: Flat");
}

void arial_vlc_eq_apply_preset_rock(ArialVlcState *state, mpv_handle *mpv) {
    if (!state) return;
    /* Classic rock curve: boosted bass & treble, dipped mids */
    const double rock[ARIAL_EQ_BANDS] = {4.8, 3.6, 1.2, 0.0, -1.5, -1.0, 1.5, 3.2, 4.0, 4.5};
    state->eq.preamp = 0.0;
    for (int i = 0; i < ARIAL_EQ_BANDS; ++i) {
        state->eq.bands[i] = rock[i];
    }
    state->eq.enabled = true;
    apply_equalizer_filter(state, mpv);
    arial_vlc_show_osd(mpv, "EQ Preset: Rock");
}

void arial_vlc_set_brightness(ArialVlcState *state, mpv_handle *mpv, double val) {
    if (!state || !mpv) return;
    state->video.brightness = clamp_double(val, -100.0, 100.0);
    int64_t ival = (int64_t)state->video.brightness;
    mpv_set_property_async(mpv, 0, "brightness", MPV_FORMAT_INT64, &ival);
    arial_vlc_show_osd(mpv, "Brightness: %+.0f", state->video.brightness);
}

void arial_vlc_set_contrast(ArialVlcState *state, mpv_handle *mpv, double val) {
    if (!state || !mpv) return;
    state->video.contrast = clamp_double(val, -100.0, 100.0);
    int64_t ival = (int64_t)state->video.contrast;
    mpv_set_property_async(mpv, 0, "contrast", MPV_FORMAT_INT64, &ival);
    arial_vlc_show_osd(mpv, "Contrast: %+.0f", state->video.contrast);
}

void arial_vlc_set_saturation(ArialVlcState *state, mpv_handle *mpv, double val) {
    if (!state || !mpv) return;
    state->video.saturation = clamp_double(val, -100.0, 100.0);
    int64_t ival = (int64_t)state->video.saturation;
    mpv_set_property_async(mpv, 0, "saturation", MPV_FORMAT_INT64, &ival);
    arial_vlc_show_osd(mpv, "Saturation: %+.0f", state->video.saturation);
}

void arial_vlc_set_gamma(ArialVlcState *state, mpv_handle *mpv, double val) {
    if (!state || !mpv) return;
    state->video.gamma = clamp_double(val, -100.0, 100.0);
    int64_t ival = (int64_t)state->video.gamma;
    mpv_set_property_async(mpv, 0, "gamma", MPV_FORMAT_INT64, &ival);
    arial_vlc_show_osd(mpv, "Gamma: %+.0f", state->video.gamma);
}

void arial_vlc_set_hue(ArialVlcState *state, mpv_handle *mpv, double val) {
    if (!state || !mpv) return;
    state->video.hue = clamp_double(val, -100.0, 100.0);
    int64_t ival = (int64_t)state->video.hue;
    mpv_set_property_async(mpv, 0, "hue", MPV_FORMAT_INT64, &ival);
    arial_vlc_show_osd(mpv, "Hue: %+.0f", state->video.hue);
}

void arial_vlc_reset_video_filters(ArialVlcState *state, mpv_handle *mpv) {
    if (!state || !mpv) return;
    arial_vlc_set_brightness(state, mpv, 0.0);
    arial_vlc_set_contrast(state, mpv, 0.0);
    arial_vlc_set_saturation(state, mpv, 0.0);
    arial_vlc_set_gamma(state, mpv, 0.0);
    arial_vlc_set_hue(state, mpv, 0.0);
    arial_vlc_show_osd(mpv, "Video Colors Reset");
}

void arial_vlc_set_audio_delay(ArialVlcState *state, mpv_handle *mpv, int offset_ms) {
    if (!state || !mpv) return;
    state->audio_delay_ms = offset_ms;
    double seconds = (double)offset_ms / 1000.0;
    mpv_set_property_async(mpv, 0, "audio-delay", MPV_FORMAT_DOUBLE, &seconds);
    arial_vlc_show_osd(mpv, "Audio Delay: %+d ms", state->audio_delay_ms);
}

void arial_vlc_set_sub_delay(ArialVlcState *state, mpv_handle *mpv, int offset_ms) {
    if (!state || !mpv) return;
    state->sub_delay_ms = offset_ms;
    double seconds = (double)offset_ms / 1000.0;
    mpv_set_property_async(mpv, 0, "sub-delay", MPV_FORMAT_DOUBLE, &seconds);
    arial_vlc_show_osd(mpv, "Sub Delay: %+d ms", state->sub_delay_ms);
}

void arial_vlc_set_speed(ArialVlcState *state, mpv_handle *mpv, double speed) {
    if (!state || !mpv) return;
    state->speed = clamp_double(speed, 0.25, 4.0);
    mpv_set_property_async(mpv, 0, "speed", MPV_FORMAT_DOUBLE, &state->speed);
    arial_vlc_show_osd(mpv, "Speed: %.2fx", state->speed);
}

void arial_vlc_step_speed(ArialVlcState *state, mpv_handle *mpv, double delta) {
    if (!state || !mpv) return;
    arial_vlc_set_speed(state, mpv, state->speed + delta);
}

void arial_vlc_frame_step(mpv_handle *mpv) {
    if (!mpv) return;
    const char *cmd[] = {"frame-step", NULL};
    mpv_command_async(mpv, 0, cmd);
}

void arial_vlc_frame_back_step(mpv_handle *mpv) {
    if (!mpv) return;
    const char *cmd[] = {"frame-back-step", NULL};
    mpv_command_async(mpv, 0, cmd);
}

void arial_vlc_toggle_ab_loop(mpv_handle *mpv) {
    if (!mpv) return;
    const char *cmd[] = {"ab-loop", NULL};
    mpv_command_async(mpv, 0, cmd);
}
