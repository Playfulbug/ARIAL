#ifndef ARIAL_PLAYER_H
#define ARIAL_PLAYER_H

#include <stdbool.h>
#include <GLFW/glfw3.h>
#include <mpv/client.h>
#include <mpv/render_gl.h>
#include "vlc_controls.h"
#include "ui.h"

typedef struct {
    GLFWwindow *window;
    mpv_handle *mpv;
    mpv_render_context *mpv_gl;
    ArialVlcState vlc;
    ArialUI ui;
    int width;
    int height;
    bool should_close;
    bool is_paused;
} ArialPlayer;

int arial_player_init(ArialPlayer *player, int width, int height, const char *title);
int arial_player_play(ArialPlayer *player, const char *uri);
void arial_player_run(ArialPlayer *player);
void arial_player_cleanup(ArialPlayer *player);

#endif /* ARIAL_PLAYER_H */
