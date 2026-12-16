/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** icons of the bottom bar of the library around play / pause / skip:
** stop, back and forward by 10 s, how the queue is played (random
** order, repeat: off / the queue / the song, kept in settings.tsv) and
** the volume (volume_bar.c, on the right of the likes)
*/

#include "mp3player.h"

static void moves(app_t *app, float y)
{
    float stop[4] = {640, y, 56, 56};
    float back[4] = {712, y, 56, 56};
    float forward[4] = {1150, y, 56, 56};

    widget_help(app, stop, "Arrêter");
    widget_help(app, back, "-10 s");
    widget_help(app, forward, "+10 s");
    if (widget_icon(app, stop, ICON_STOP, ICON_OUTLINE))
        player_halt(app);
    if (widget_icon(app, back, ICON_REWIND, ICON_OUTLINE))
        player_seek(app, -SEEK_MS);
    if (widget_icon(app, forward, ICON_FORWARD, ICON_OUTLINE))
        player_seek(app, SEEK_MS);
}

/*
** repeat: dimmed when off, filled for the queue, with a "1" in the middle
** of the loop for the song
*/
static void modes(app_t *app, float y)
{
    settings_t const *set = &app->lib->settings;
    float shuffle[4] = {1236, y, 56, 56};
    float repeat[4] = {1308, y, 56, 56};
    int states[3] = {ICON_DIM, ICON_FILLED, ICON_FILLED};
    char const *repeats[3] = {"Boucle : non", "Boucle : file",
        "Boucle : titre"};

    widget_help(app, shuffle, set->shuffle ? "Aléatoire : oui"
        : "Aléatoire : non");
    widget_help(app, repeat, repeats[set->repeat]);
    if (widget_icon(app, shuffle, ICON_SHUFFLE, set->shuffle ? ICON_FILLED
            : ICON_DIM))
        player_shuffle_toggle(app);
    if (widget_icon(app, repeat, ICON_REPEAT, states[set->repeat]))
        player_repeat_next(app);
    if (set->repeat == REPEAT_ONE)
        widget_text(app, "1", (float [3]){1336 - widget_text_width(app, "1",
            16) / 2, y + 18, 16}, &(sfColor){20, 20, 20, 255});
}

void library_play_modes(app_t *app)
{
    float y = 990 + app->extra_h;

    moves(app, y);
    modes(app, y);
    volume_bar(app, (float [4]){1560, y, 320, 56});
}
