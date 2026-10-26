#include "player.h"
#include <stdio.h>

int main(int argc, char *argv[]) {
    ArialPlayer player;

    printf("[ARIAL] Starting AIR Media Player...\n");

    if (arial_player_init(&player, 1280, 720, "AIR Media Player") != 0) {
        fprintf(stderr, "[FATAL] Failed to initialize AIR engine.\n");
        return 1;
    }

    /* Only plays if you pass a file via CLI (e.g. ./arial ~/Videos/movie.mp4). Otherwise starts clean in standby! */
    if (argc > 1) {
        printf("[ARIAL] Loading local file: %s\n", argv[1]);
        arial_player_play(&player, argv[1]);
    }

    arial_player_run(&player);

    arial_player_cleanup(&player);
    printf("[ARIAL] Terminated cleanly.\n");

    return 0;
}
