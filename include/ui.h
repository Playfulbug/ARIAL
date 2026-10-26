#ifndef ARIAL_UI_H
#define ARIAL_UI_H

#include <stdbool.h>
#include <mpv/client.h>
#include "vlc_controls.h"

typedef enum {
    UI_TAB_EQ = 0,
    UI_TAB_VIDEO = 1,
    UI_TAB_SYNC = 2,
    UI_TAB_SPEED = 3
} UiTab;

typedef struct {
    bool visible;
    bool fx_drawer_open;
    bool is_idle;
    UiTab active_tab;
    double last_mouse_activity;
    double mouse_x;
    double mouse_y;
    int window_width;
    int window_height;
} ArialUI;

void arial_ui_init(ArialUI *ui);
void arial_ui_update(ArialUI *ui, mpv_handle *mpv, ArialVlcState *vlc, double current_time);
void arial_ui_on_mouse_move(ArialUI *ui, double x, double y, double current_time);
bool arial_ui_on_mouse_click(ArialUI *ui, mpv_handle *mpv, ArialVlcState *vlc, int button, int action);
void arial_ui_open_file_dialog(mpv_handle *mpv);

#endif /* ARIAL_UI_H */
