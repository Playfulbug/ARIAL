#include "player.h"
#include <stdio.h>
#include <stdlib.h>

static void on_mpv_render_update(void *ctx) {
    (void)ctx;
    glfwPostEmptyEvent();
}

static void *get_proc_address_mpv(void *ctx, const char *name) {
    (void)ctx;
    union {
        GLFWglproc func_ptr;
        void *obj_ptr;
    } converter;
    converter.func_ptr = glfwGetProcAddress(name);
    return converter.obj_ptr;
}

static void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
    ArialPlayer *player = (ArialPlayer *)glfwGetWindowUserPointer(window);
    if (!player) return;
    player->width = width;
    player->height = height;
    player->ui.window_width = width;
    player->ui.window_height = height;
    glViewport(0, 0, width, height);
}

static void cursor_position_callback(GLFWwindow *window, double xpos, double ypos) {
    ArialPlayer *player = (ArialPlayer *)glfwGetWindowUserPointer(window);
    if (!player) return;
    arial_ui_on_mouse_move(&player->ui, xpos, ypos, glfwGetTime());
}

static void mouse_button_callback(GLFWwindow *window, int button, int action, int mods) {
    (void)mods;
    ArialPlayer *player = (ArialPlayer *)glfwGetWindowUserPointer(window);
    if (!player) return;
    arial_ui_on_mouse_click(&player->ui, player->mpv, &player->vlc, button, action);
}

static void drop_callback(GLFWwindow *window, int count, const char **paths) {
    ArialPlayer *player = (ArialPlayer *)glfwGetWindowUserPointer(window);
    if (player && count > 0 && paths && paths[0]) {
        printf("[ARIAL] File dropped: %s\n", paths[0]);
        arial_player_play(player, paths[0]);
    }
}

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods) {
    (void)scancode;
    (void)mods;
    ArialPlayer *player = (ArialPlayer *)glfwGetWindowUserPointer(window);
    if (!player || (action != GLFW_PRESS && action != GLFW_REPEAT)) return;

    switch (key) {
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            break;
        case GLFW_KEY_O:
            arial_ui_open_file_dialog(player->mpv);
            break;
        case GLFW_KEY_TAB:
            player->ui.fx_drawer_open = !player->ui.fx_drawer_open;
            break;
        case GLFW_KEY_SPACE:
            player->is_paused = !player->is_paused;
            {
                int flag = player->is_paused ? 1 : 0;
                mpv_set_property_async(player->mpv, 0, "pause", MPV_FORMAT_FLAG, &flag);
            }
            break;
        case GLFW_KEY_LEFT_BRACKET:
            arial_vlc_step_speed(&player->vlc, player->mpv, -0.10);
            break;
        case GLFW_KEY_RIGHT_BRACKET:
            arial_vlc_step_speed(&player->vlc, player->mpv, +0.10);
            break;
        case GLFW_KEY_BACKSLASH:
            arial_vlc_set_speed(&player->vlc, player->mpv, 1.0);
            break;
        case GLFW_KEY_J:
            arial_vlc_set_audio_delay(&player->vlc, player->mpv, player->vlc.audio_delay_ms - 50);
            break;
        case GLFW_KEY_K:
            arial_vlc_set_audio_delay(&player->vlc, player->mpv, player->vlc.audio_delay_ms + 50);
            break;
        case GLFW_KEY_1:
            arial_vlc_set_contrast(&player->vlc, player->mpv, player->vlc.video.contrast - 5.0);
            break;
        case GLFW_KEY_2:
            arial_vlc_set_contrast(&player->vlc, player->mpv, player->vlc.video.contrast + 5.0);
            break;
        case GLFW_KEY_0:
            arial_vlc_reset_video_filters(&player->vlc, player->mpv);
            break;
        case GLFW_KEY_PERIOD:
            arial_vlc_frame_step(player->mpv);
            break;
        case GLFW_KEY_COMMA:
            arial_vlc_frame_back_step(player->mpv);
            break;
        case GLFW_KEY_L:
            arial_vlc_toggle_ab_loop(player->mpv);
            break;
        default:
            break;
    }
}

int arial_player_init(ArialPlayer *player, int width, int height, const char *title) {
    if (!player) return -1;

    player->width = width;
    player->height = height;
    player->should_close = false;
    player->is_paused = false;

    if (!glfwInit()) {
        fprintf(stderr, "[ERROR] Failed to initialize GLFW\n");
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    player->window = glfwCreateWindow(width, height, title, NULL, NULL);
    if (!player->window) {
        fprintf(stderr, "[ERROR] Failed to create GLFW window\n");
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(player->window);
    glfwSetWindowUserPointer(player->window, player);
    glfwSetFramebufferSizeCallback(player->window, framebuffer_size_callback);
    glfwSetCursorPosCallback(player->window, cursor_position_callback);
    glfwSetMouseButtonCallback(player->window, mouse_button_callback);
    glfwSetDropCallback(player->window, drop_callback);
    glfwSetKeyCallback(player->window, key_callback);
    glfwSwapInterval(1);

    player->mpv = mpv_create();
    if (!player->mpv) {
        fprintf(stderr, "[ERROR] Failed to create mpv context\n");
        glfwDestroyWindow(player->window);
        glfwTerminate();
        return -1;
    }

    /* THE CRITICAL FIX: Explicitly disable mpv's standalone window and bind to libmpv */
    mpv_set_option_string(player->mpv, "vo", "libmpv");
    mpv_set_option_string(player->mpv, "idle", "yes");
    mpv_set_option_string(player->mpv, "keep-open", "yes");
    mpv_set_option_string(player->mpv, "osc", "no");
    mpv_set_option_string(player->mpv, "osd-bar", "no");
    mpv_set_option_string(player->mpv, "hwdec", "auto-safe");
    mpv_set_option_string(player->mpv, "terminal", "yes");

    if (mpv_initialize(player->mpv) < 0) {
        fprintf(stderr, "[ERROR] Failed to initialize mpv core\n");
        mpv_terminate_destroy(player->mpv);
        glfwDestroyWindow(player->window);
        glfwTerminate();
        return -1;
    }

    mpv_opengl_init_params gl_init_params = {
        .get_proc_address = get_proc_address_mpv,
        .get_proc_address_ctx = NULL,
    };

    mpv_render_param params[] = {
        {MPV_RENDER_PARAM_API_TYPE, MPV_RENDER_API_TYPE_OPENGL},
        {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &gl_init_params},
        {MPV_RENDER_PARAM_INVALID, NULL}
    };

    if (mpv_render_context_create(&player->mpv_gl, player->mpv, params) < 0) {
        fprintf(stderr, "[ERROR] Failed to initialize mpv OpenGL context\n");
        mpv_terminate_destroy(player->mpv);
        glfwDestroyWindow(player->window);
        glfwTerminate();
        return -1;
    }

    mpv_render_context_set_update_callback(player->mpv_gl, on_mpv_render_update, NULL);

    arial_vlc_init(&player->vlc, player->mpv);
    arial_ui_init(&player->ui);
    player->ui.window_width = width;
    player->ui.window_height = height;

    return 0;
}

int arial_player_play(ArialPlayer *player, const char *uri) {
    if (!player || !player->mpv || !uri) return -1;
    const char *cmd[] = {"loadfile", uri, NULL};
    return mpv_command_async(player->mpv, 0, cmd);
}

void arial_player_run(ArialPlayer *player) {
    if (!player || !player->window || !player->mpv_gl) return;

    while (!glfwWindowShouldClose(player->window)) {
        glfwWaitEventsTimeout(0.016);

        while (1) {
            mpv_event *event = mpv_wait_event(player->mpv, 0);
            if (event->event_id == MPV_EVENT_NONE) break;
        }

        glClearColor(0.07f, 0.07f, 0.09f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        arial_ui_update(&player->ui, player->mpv, &player->vlc, glfwGetTime());

        int fbo_width, fbo_height;
        glfwGetFramebufferSize(player->window, &fbo_width, &fbo_height);

        mpv_opengl_fbo fbo = {
            .fbo = 0,
            .w = fbo_width,
            .h = fbo_height,
            .internal_format = 0
        };

        mpv_render_param render_params[] = {
            {MPV_RENDER_PARAM_OPENGL_FBO, &fbo},
            {MPV_RENDER_PARAM_FLIP_Y, (int[]){1}},
            {MPV_RENDER_PARAM_INVALID, NULL}
        };

        mpv_render_context_render(player->mpv_gl, render_params);
        glfwSwapBuffers(player->window);
    }
}

void arial_player_cleanup(ArialPlayer *player) {
    if (!player) return;

    if (player->mpv_gl) {
        mpv_render_context_free(player->mpv_gl);
    }
    if (player->mpv) {
        mpv_terminate_destroy(player->mpv);
    }
    if (player->window) {
        glfwDestroyWindow(player->window);
    }
    glfwTerminate();
}
