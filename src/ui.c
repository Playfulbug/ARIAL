#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VIRTUAL_W 1280.0
#define VIRTUAL_H 720.0
#define AUTO_HIDE_DELAY 3.0

void arial_ui_init(ArialUI *ui) {
    if (!ui) return;
    ui->visible = true;
    ui->fx_drawer_open = false;
    ui->is_idle = true;
    ui->active_tab = UI_TAB_EQ;
    ui->last_mouse_activity = 0.0;
    ui->mouse_x = 0.0;
    ui->mouse_y = 0.0;
    ui->window_width = 1280;
    ui->window_height = 720;
}

void arial_ui_open_file_dialog(mpv_handle *mpv) {
    if (!mpv) return;

    FILE *fp = popen("zenity --file-selection --title='Select Video File' 2>/dev/null || kdialog --getopenfilename . 2>/dev/null", "r");
    if (!fp) return;

    char selected_path[1024];
    if (fgets(selected_path, sizeof(selected_path), fp) != NULL) {
        selected_path[strcspn(selected_path, "\r\n")] = '\0';
        if (strlen(selected_path) > 0) {
            const char *cmd[] = {"loadfile", selected_path, NULL};
            mpv_command_async(mpv, 0, cmd);
        }
    }
    pclose(fp);
}

void arial_ui_on_mouse_move(ArialUI *ui, double x, double y, double current_time) {
    if (!ui) return;
    ui->mouse_x = x;
    ui->mouse_y = y;
    ui->last_mouse_activity = current_time;
    ui->visible = true;
}

static void format_time(double seconds, char *buf, size_t size) {
    if (seconds < 0.0) seconds = 0.0;
    int total_sec = (int)seconds;
    int h = total_sec / 3600;
    int m = (total_sec % 3600) / 60;
    int s = total_sec % 60;
    if (h > 0) {
        snprintf(buf, size, "%02d:%02d:%02d", h, m, s);
    } else {
        snprintf(buf, size, "%02d:%02d", m, s);
    }
}

void arial_ui_update(ArialUI *ui, mpv_handle *mpv, ArialVlcState *vlc, double current_time) {
    if (!ui || !mpv || !vlc) return;

    double time_pos = 0.0;
    double duration = 0.0;
    int64_t is_paused = 0;
    char *media_title = NULL;

    mpv_get_property(mpv, "time-pos", MPV_FORMAT_DOUBLE, &time_pos);
    mpv_get_property(mpv, "duration", MPV_FORMAT_DOUBLE, &duration);
    mpv_get_property(mpv, "pause", MPV_FORMAT_INT64, &is_paused);
    mpv_get_property(mpv, "media-title", MPV_FORMAT_STRING, &media_title);

    ui->is_idle = (duration <= 0.0 && time_pos <= 0.0);

    /* Auto-hide controls when video is playing and mouse is still */
    if (!ui->is_idle && !ui->fx_drawer_open && (current_time - ui->last_mouse_activity > AUTO_HIDE_DELAY)) {
        if (ui->visible) {
            ui->visible = false;
            const char *cmd[] = {"osd-overlay", "1", "none", NULL};
            mpv_command_async(mpv, 0, cmd);
        }
        if (media_title) mpv_free(media_title);
        return;
    }

    char ass[4096];
    int len = 0;

    /* 1. TOP BAR / MENU */
    len += snprintf(ass + len, sizeof(ass) - (size_t)len,
        "{\\an7\\pos(0,0)\\1c&H101014&\\1a&H20&\\p1}m 0 0 l 1280 0 l 1280 44 l 0 44{\\p0}\n");

    /* Logo and Header Actions */
    len += snprintf(ass + len, sizeof(ass) - (size_t)len,
        "{\\an7\\pos(24,10)\\fs22\\b1\\1c&H00D0FF&}AIR  "
        "{\\1c&H444455&}|   "
        "{\\fs16\\b1\\1c&HEEEEEE&}[ 📂 Open File ]   "
        "{\\1c&HE5A020&}[ ⚙ VLC FX ]\n");

    /* Title on top right */
    if (media_title && strlen(media_title) > 0) {
        len += snprintf(ass + len, sizeof(ass) - (size_t)len,
            "{\\an9\\pos(1256,12)\\fs16\\1c&HAAAAAA&}%s\n", media_title);
    }

    /* 2. IDLE STANDBY SCREEN (When no video is playing) */
    if (ui->is_idle) {
        len += snprintf(ass + len, sizeof(ass) - (size_t)len,
            "{\\an5\\pos(640,280)\\fs60\\b1\\1c&H00D0FF&}A  I  R\n"
            "{\\fs18\\1c&H888899&}Minimalist Desktop Video Player\n\n\n"
            "{\\an5\\pos(640,400)\\fs22\\b1\\1c&H00FF99&}[ 📂 Click Here to Open Video File ]\n\n"
            "{\\fs16\\1c&H666677&}or Drag and Drop any video file right into this window\n");
    } else {
        /* 3. BOTTOM PLAYBACK BAR (When video is playing) */
        char time_str[32];
        char dur_str[32];
        format_time(time_pos, time_str, sizeof(time_str));
        format_time(duration, dur_str, sizeof(dur_str));

        double progress = (duration > 0.0) ? (time_pos / duration) : 0.0;
        if (progress > 1.0) progress = 1.0;
        int bar_width = 1200;
        int filled_width = (int)(progress * bar_width);

        len += snprintf(ass + len, sizeof(ass) - (size_t)len,
            "{\\an1\\pos(0,720)\\1c&H101014&\\1a&H20&\\p1}m 0 0 l 1280 0 l 1280 72 l 0 72{\\p0}\n");

        /* Scrubber Track */
        len += snprintf(ass + len, sizeof(ass) - (size_t)len,
            "{\\an1\\pos(40,706)\\1c&H444455&\\1a&H40&\\p1}m 0 0 l %d 0 l %d 6 l 0 6{\\p0}\n",
            bar_width, bar_width);

        /* Scrubber Progress Fill */
        if (filled_width > 0) {
            len += snprintf(ass + len, sizeof(ass) - (size_t)len,
                "{\\an1\\pos(40,706)\\1c&H00D0FF&\\1a&H00&\\p1}m 0 0 l %d 0 l %d 6 l 0 6{\\p0}\n",
                filled_width, filled_width);
        }

        /* Controls Row */
        const char *play_icon = is_paused ? "[ ▶ Play ]" : "[ ⏸ Pause ]";
        len += snprintf(ass + len, sizeof(ass) - (size_t)len,
            "{\\an7\\pos(40,656)\\fs18\\b1\\1c&HFFFFFF&}%s   "
            "{\\1c&H9999AA&}%s / %s"
            "{\\an9\\pos(1240,656)\\fs18\\b1\\1c&HE5A020&}[ ⚙ VLC Controls ]\n",
            play_icon, time_str, dur_str);
    }

    /* 4. VLC FX DRAWER */
    if (ui->fx_drawer_open) {
        len += snprintf(ass + len, sizeof(ass) - (size_t)len,
            "{\\an7\\pos(300,100)\\1c&H14141A&\\1a&H10&\\p1}m 0 0 l 680 0 l 680 480 l 0 480{\\p0}\n"
            "{\\an7\\pos(320,118)\\fs24\\b1\\1c&HFFFFFF&}VLC Media Toolset"
            "{\\an9\\pos(960,118)\\fs24\\b1\\1c&H5555FF&}[X]\n");

        const char *eq_col   = (ui->active_tab == UI_TAB_EQ)    ? "{\\1c&H00D0FF&}" : "{\\1c&H888888&}";
        const char *vid_col  = (ui->active_tab == UI_TAB_VIDEO) ? "{\\1c&H00D0FF&}" : "{\\1c&H888888&}";
        const char *sync_col = (ui->active_tab == UI_TAB_SYNC)  ? "{\\1c&H00D0FF&}" : "{\\1c&H888888&}";
        const char *spd_col  = (ui->active_tab == UI_TAB_SPEED) ? "{\\1c&H00D0FF&}" : "{\\1c&H888888&}";

        len += snprintf(ass + len, sizeof(ass) - (size_t)len,
            "{\\an7\\pos(320,165)\\fs19\\b1}%s[ Equalizer ]   %s[ Video FX ]   %s[ Audio/Sub Sync ]   %s[ Speed ]\n",
            eq_col, vid_col, sync_col, spd_col);

        if (ui->active_tab == UI_TAB_EQ) {
            const char *state_txt = vlc->eq.enabled ? "ACTIVE" : "OFF";
            len += snprintf(ass + len, sizeof(ass) - (size_t)len,
                "{\\an7\\pos(320,220)\\fs18\\1c&HFFFFFF&}10-Band Graphic Equalizer (%s)\n"
                "{\\an7\\pos(320,260)\\fs18\\1c&HEEEEEE&}Presets:  "
                "{\\1c&H00FF99&}[ Flat ]    {\\1c&H00D0FF&}[ Rock ]    {\\1c&HFF6666&}[ Turn Off ]\n"
                "{\\an7\\pos(320,320)\\fs16\\1c&H888899&}31Hz  62Hz  125Hz 250Hz 500Hz  1kHz  2kHz  4kHz  8kHz 16kHz\n"
                "{\\an7\\pos(320,350)\\fs16\\1c&H00D0FF&}%+.0f  %+.0f  %+.0f  %+.0f  %+.0f  %+.0f  %+.0f  %+.0f  %+.0f  %+.0f dB\n"
                "{\\an7\\pos(320,410)\\fs18\\1c&HFFFFFF&}Preamp Gain: %+.1f dB   "
                "{\\1c&HE5A020&}[ -1dB ]   [ +1dB ]\n",
                state_txt,
                vlc->eq.bands[0], vlc->eq.bands[1], vlc->eq.bands[2], vlc->eq.bands[3], vlc->eq.bands[4],
                vlc->eq.bands[5], vlc->eq.bands[6], vlc->eq.bands[7], vlc->eq.bands[8], vlc->eq.bands[9],
                vlc->eq.preamp);
        } else if (ui->active_tab == UI_TAB_VIDEO) {
            len += snprintf(ass + len, sizeof(ass) - (size_t)len,
                "{\\an7\\pos(320,220)\\fs18\\1c&HFFFFFF&}Live Video Filters\n"
                "{\\an7\\pos(320,265)\\fs18\\1c&HEEEEEE&}Contrast:   %+.0f   {\\1c&H00D0FF&}[ -5 ]   [ +5 ]\n"
                "{\\an7\\pos(320,315)\\fs18\\1c&HEEEEEE&}Brightness: %+.0f   {\\1c&H00D0FF&}[ -5 ]   [ +5 ]\n"
                "{\\an7\\pos(320,365)\\fs18\\1c&HEEEEEE&}Saturation: %+.0f   {\\1c&H00D0FF&}[ -5 ]   [ +5 ]\n"
                "{\\an7\\pos(320,430)\\fs18\\1c&HFF8888&}[ Reset All Filters to 0 ]\n",
                vlc->video.contrast, vlc->video.brightness, vlc->video.saturation);
        } else if (ui->active_tab == UI_TAB_SYNC) {
            len += snprintf(ass + len, sizeof(ass) - (size_t)len,
                "{\\an7\\pos(320,220)\\fs18\\1c&HFFFFFF&}Track Synchronization Delay\n"
                "{\\an7\\pos(320,270)\\fs18\\1c&HEEEEEE&}Audio Delay: %+d ms   {\\1c&H00D0FF&}[ -50ms ]  [ +50ms ]  [ Reset ]\n"
                "{\\an7\\pos(320,340)\\fs18\\1c&HEEEEEE&}Sub Delay:   %+d ms   {\\1c&H00D0FF&}[ -50ms ]  [ +50ms ]  [ Reset ]\n",
                vlc->audio_delay_ms, vlc->sub_delay_ms);
        } else if (ui->active_tab == UI_TAB_SPEED) {
            len += snprintf(ass + len, sizeof(ass) - (size_t)len,
                "{\\an7\\pos(320,220)\\fs18\\1c&HFFFFFF&}Playback Speed (Pitch Preserved)\n"
                "{\\an7\\pos(320,270)\\fs24\\1c&H00D0FF&}Current: %.2fx\n"
                "{\\an7\\pos(320,335)\\fs18\\1c&HEEEEEE&}[ 0.50x ]   [ 0.75x ]   [ 1.00x ]   [ 1.25x ]   [ 1.50x ]   [ 2.00x ]\n",
                vlc->speed);
        }
    }

    if (media_title) mpv_free(media_title);

    const char *cmd[] = {
        "osd-overlay",
        "1",
        "ass-events",
        ass,
        "1280",
        "720",
        "1",
        NULL
    };
    mpv_command_async(mpv, 0, cmd);
}

bool arial_ui_on_mouse_click(ArialUI *ui, mpv_handle *mpv, ArialVlcState *vlc, int button, int action) {
    if (!ui || !mpv || !vlc || button != 0 || action != 1) return false;

    double vx = (ui->mouse_x / (double)ui->window_width) * VIRTUAL_W;
    double vy = (ui->mouse_y / (double)ui->window_height) * VIRTUAL_H;

    /* 1. TOP BAR CLICKS */
    if (vy >= 0.0 && vy <= 44.0) {
        if (vx >= 90.0 && vx <= 220.0) {
            arial_ui_open_file_dialog(mpv);
            return true;
        }
        if (vx >= 230.0 && vx <= 360.0) {
            ui->fx_drawer_open = !ui->fx_drawer_open;
            return true;
        }
    }

    /* 2. IDLE SCREEN BUTTON */
    if (ui->is_idle) {
        if (vy >= 370.0 && vy <= 430.0 && vx >= 400.0 && vx <= 880.0) {
            arial_ui_open_file_dialog(mpv);
            return true;
        }
        return false;
    }

    /* 3. TIMELINE SCRUBBER */
    if (vy >= 696.0 && vy <= 720.0 && vx >= 40.0 && vx <= 1240.0) {
        double ratio = (vx - 40.0) / 1200.0;
        double duration = 0.0;
        mpv_get_property(mpv, "duration", MPV_FORMAT_DOUBLE, &duration);
        if (duration > 0.0) {
            double target = ratio * duration;
            char target_str[32];
            snprintf(target_str, sizeof(target_str), "%f", target);
            const char *seek_cmd[] = {"seek", target_str, "absolute", NULL};
            mpv_command_async(mpv, 0, seek_cmd);
        }
        return true;
    }

    /* 4. PLAY/PAUSE */
    if (vy >= 646.0 && vy <= 690.0 && vx >= 40.0 && vx <= 150.0) {
        int64_t paused = 0;
        mpv_get_property(mpv, "pause", MPV_FORMAT_INT64, &paused);
        int64_t toggle = !paused;
        mpv_set_property_async(mpv, 0, "pause", MPV_FORMAT_INT64, &toggle);
        return true;
    }

    /* 5. BOTTOM BAR FX TOGGLE */
    if (vy >= 646.0 && vy <= 690.0 && vx >= 1050.0 && vx <= 1240.0) {
        ui->fx_drawer_open = !ui->fx_drawer_open;
        return true;
    }

    /* 6. INSIDE VLC DRAWER */
    if (ui->fx_drawer_open && vx >= 300.0 && vx <= 980.0 && vy >= 100.0 && vy <= 580.0) {
        if (vx >= 920.0 && vy <= 145.0) {
            ui->fx_drawer_open = false;
            return true;
        }

        if (vy >= 155.0 && vy <= 195.0) {
            if (vx >= 320.0 && vx <= 430.0) ui->active_tab = UI_TAB_EQ;
            else if (vx >= 440.0 && vx <= 570.0) ui->active_tab = UI_TAB_VIDEO;
            else if (vx >= 580.0 && vx <= 750.0) ui->active_tab = UI_TAB_SYNC;
            else if (vx >= 760.0 && vx <= 870.0) ui->active_tab = UI_TAB_SPEED;
            return true;
        }

        if (ui->active_tab == UI_TAB_EQ) {
            if (vy >= 250.0 && vy <= 290.0) {
                if (vx >= 380.0 && vx <= 460.0) arial_vlc_eq_apply_preset_flat(vlc, mpv);
                else if (vx >= 480.0 && vx <= 560.0) arial_vlc_eq_apply_preset_rock(vlc, mpv);
                else if (vx >= 575.0 && vx <= 700.0) arial_vlc_eq_set_enabled(vlc, mpv, false);
            } else if (vy >= 395.0 && vy <= 435.0) {
                if (vx >= 520.0 && vx <= 600.0) arial_vlc_eq_set_preamp(vlc, mpv, vlc->eq.preamp - 1.0);
                else if (vx >= 610.0 && vx <= 690.0) arial_vlc_eq_set_preamp(vlc, mpv, vlc->eq.preamp + 1.0);
            }
            return true;
        } else if (ui->active_tab == UI_TAB_VIDEO) {
            if (vy >= 250.0 && vy <= 290.0) {
                if (vx >= 450.0 && vx <= 520.0) arial_vlc_set_contrast(vlc, mpv, vlc->video.contrast - 5.0);
                else if (vx >= 530.0 && vx <= 600.0) arial_vlc_set_contrast(vlc, mpv, vlc->video.contrast + 5.0);
            } else if (vy >= 300.0 && vy <= 340.0) {
                if (vx >= 450.0 && vx <= 520.0) arial_vlc_set_brightness(vlc, mpv, vlc->video.brightness - 5.0);
                else if (vx >= 530.0 && vx <= 600.0) arial_vlc_set_brightness(vlc, mpv, vlc->video.brightness + 5.0);
            } else if (vy >= 350.0 && vy <= 390.0) {
                if (vx >= 450.0 && vx <= 520.0) arial_vlc_set_saturation(vlc, mpv, vlc->video.saturation - 5.0);
                else if (vx >= 530.0 && vx <= 600.0) arial_vlc_set_saturation(vlc, mpv, vlc->video.saturation + 5.0);
            } else if (vy >= 420.0 && vy <= 460.0) {
                arial_vlc_reset_video_filters(vlc, mpv);
            }
            return true;
        } else if (ui->active_tab == UI_TAB_SYNC) {
            if (vy >= 260.0 && vy <= 300.0) {
                if (vx >= 510.0 && vx <= 600.0) arial_vlc_set_audio_delay(vlc, mpv, vlc->audio_delay_ms - 50);
                else if (vx >= 610.0 && vx <= 700.0) arial_vlc_set_audio_delay(vlc, mpv, vlc->audio_delay_ms + 50);
                else if (vx >= 710.0 && vx <= 800.0) arial_vlc_set_audio_delay(vlc, mpv, 0);
            } else if (vy >= 330.0 && vy <= 370.0) {
                if (vx >= 510.0 && vx <= 600.0) arial_vlc_set_sub_delay(vlc, mpv, vlc->sub_delay_ms - 50);
                else if (vx >= 610.0 && vx <= 700.0) arial_vlc_set_sub_delay(vlc, mpv, vlc->sub_delay_ms + 50);
                else if (vx >= 710.0 && vx <= 800.0) arial_vlc_set_sub_delay(vlc, mpv, 0);
            }
            return true;
        } else if (ui->active_tab == UI_TAB_SPEED) {
            if (vy >= 325.0 && vy <= 365.0) {
                if (vx >= 320.0 && vx <= 400.0) arial_vlc_set_speed(vlc, mpv, 0.50);
                else if (vx >= 410.0 && vx <= 490.0) arial_vlc_set_speed(vlc, mpv, 0.75);
                else if (vx >= 500.0 && vx <= 580.0) arial_vlc_set_speed(vlc, mpv, 1.00);
                else if (vx >= 590.0 && vx <= 670.0) arial_vlc_set_speed(vlc, mpv, 1.25);
                else if (vx >= 680.0 && vx <= 760.0) arial_vlc_set_speed(vlc, mpv, 1.50);
                else if (vx >= 770.0 && vx <= 850.0) arial_vlc_set_speed(vlc, mpv, 2.00);
            }
            return true;
        }
    }

    return false;
}
