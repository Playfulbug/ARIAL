#ifndef ARIAL_VLC_CONTROLS_H
#define ARIAL_VLC_CONTROLS_H

#include <mpv/client.h>
#include <stdbool.h>

#define ARIAL_EQ_BANDS 10

/* 10 ISO standard center frequencies (in Hz) */
static const double ARIAL_EQ_FREQUENCIES[ARIAL_EQ_BANDS] = {
    31.25, 62.5, 125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0, 16000.0
};

typedef struct {
    double preamp;                   /* Gain in dB (-20.0 to +20.0) */
    double bands[ARIAL_EQ_BANDS];    /* Gain per band in dB (-20.0 to +20.0) */
    bool enabled;
} ArialEqualizer;

typedef struct {
    double brightness; /* Range: -100 to 100 (Default: 0) */
    double contrast;   /* Range: -100 to 100 (Default: 0) */
    double saturation; /* Range: -100 to 100 (Default: 0) */
    double gamma;      /* Range: -100 to 100 (Default: 0) */
    double hue;        /* Range: -100 to 100 (Default: 0) */
} ArialVideoFilters;

typedef struct {
    double speed;               /* Playback speed: 0.25x - 4.0x */
    bool pitch_correction;      /* Retain pitch on speed changes */
    int audio_delay_ms;         /* Audio sync offset in ms */
    int sub_delay_ms;           /* Subtitle sync offset in ms */
    ArialVideoFilters video;
    ArialEqualizer eq;
} ArialVlcState;

/**
 * Initializes the VLC control bus with default parameters.
 */
void arial_vlc_init(ArialVlcState *state, mpv_handle *mpv);

/**
 * Audio Equalizer controls
 */
void arial_vlc_eq_set_preamp(ArialVlcState *state, mpv_handle *mpv, double gain_db);
void arial_vlc_eq_set_band(ArialVlcState *state, mpv_handle *mpv, int band_index, double gain_db);
void arial_vlc_eq_set_enabled(ArialVlcState *state, mpv_handle *mpv, bool enabled);
void arial_vlc_eq_apply_preset_rock(ArialVlcState *state, mpv_handle *mpv);
void arial_vlc_eq_apply_preset_flat(ArialVlcState *state, mpv_handle *mpv);

/**
 * Video Color Filter adjustments (-100 to +100)
 */
void arial_vlc_set_brightness(ArialVlcState *state, mpv_handle *mpv, double val);
void arial_vlc_set_contrast(ArialVlcState *state, mpv_handle *mpv, double val);
void arial_vlc_set_saturation(ArialVlcState *state, mpv_handle *mpv, double val);
void arial_vlc_set_gamma(ArialVlcState *state, mpv_handle *mpv, double val);
void arial_vlc_set_hue(ArialVlcState *state, mpv_handle *mpv, double val);
void arial_vlc_reset_video_filters(ArialVlcState *state, mpv_handle *mpv);

/**
 * Synchronization Delays (in milliseconds)
 */
void arial_vlc_set_audio_delay(ArialVlcState *state, mpv_handle *mpv, int offset_ms);
void arial_vlc_set_sub_delay(ArialVlcState *state, mpv_handle *mpv, int offset_ms);

/**
 * Playback Speed (0.25x to 4.0x)
 */
void arial_vlc_set_speed(ArialVlcState *state, mpv_handle *mpv, double speed);
void arial_vlc_step_speed(ArialVlcState *state, mpv_handle *mpv, double delta);

/**
 * Frame-by-frame and A-to-B repeat
 */
void arial_vlc_frame_step(mpv_handle *mpv);
void arial_vlc_frame_back_step(mpv_handle *mpv);
void arial_vlc_toggle_ab_loop(mpv_handle *mpv);

/**
 * Helper to display clean OSD toast messages on the video screen
 */
void arial_vlc_show_osd(mpv_handle *mpv, const char *format, ...);

#endif /* ARIAL_VLC_CONTROLS_H */
