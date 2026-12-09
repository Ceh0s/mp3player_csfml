/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** volume bar, on every screen where a song can be heard (player bar,
** "En écoute", battle, duplicates, page of a song): the mute icon, a
** cursor to click or drag (scale in decibels: player_volume_level) and
** the value; kept in settings.tsv when it is let go
*/

#include "mp3player.h"

static const sfColor gray = {200, 200, 200, 255};
static const sfColor yellow = {255, 200, 0, 255};

    #define ICON_W 48
    #define TEXT_W 76

static int volume_at(app_t *app, float const *bar)
{
    float ratio = (app->mouse.x - bar[0]) / bar[2];

    if (ratio < 0)
        return 0;
    return ratio > 1 ? 100 : (int)(ratio * 100 + 0.5f);
}

static void volume_set(app_t *app, int volume)
{
    settings_t *set = &app->lib->settings;

    if (volume == set->volume && !set->mute)
        return;
    set->volume = volume;
    set->mute = 0;
    player_volume_apply(app);
}

/*
** a press on the bar (or near it) holds its cursor, which sets the
** volume while it moves; its release is not a click (app->scroll_held)
*/
static void cursor_drag(app_t *app, float const *zone, float const *bar)
{
    player_t *player = app->player;
    int down = sfMouse_isButtonPressed(sfMouseLeft);

    if (down && !player->vol_was_down && mouse_in_rect(app, zone))
        player->vol_drag = 1;
    player->vol_was_down = down;
    if (!player->vol_drag)
        return;
    app->scroll_held = 1;
    volume_set(app, volume_at(app, bar));
    if (!down) {
        player->vol_drag = 0;
        db_save_settings(app->lib);
    }
}

static void mute_icon(app_t *app, float const *rect)
{
    settings_t const *set = &app->lib->settings;
    float icon[4] = {rect[0], rect[1] + (rect[3] - ICON_W) / 2, ICON_W,
        ICON_W};

    widget_help(app, icon, set->mute ? "Remettre le son" : "Couper le son");
    if (widget_icon(app, icon, set->mute ? ICON_MUTE : ICON_VOLUME,
            set->mute ? ICON_FILLED : ICON_OUTLINE))
        player_mute_toggle(app);
}

/*
** rect : the whole widget (icon, bar, value)
*/
void volume_bar(app_t *app, float const *rect)
{
    settings_t const *set = &app->lib->settings;
    float bar[4] = {rect[0] + ICON_W + 16, rect[1] + rect[3] / 2 - 3,
        rect[2] - ICON_W - 32 - TEXT_W, 6};
    float zone[4] = {bar[0] - 10, rect[1], bar[2] + 20, rect[3]};
    float done[4] = {bar[0], bar[1], 0, bar[3]};
    char label[16];

    mute_icon(app, rect);
    if (app->wg->mode == WG_CLICK && mouse_in_rect(app, zone)) {
        app->wg->mode = WG_IDLE;
        volume_set(app, volume_at(app, bar));
        db_save_settings(app->lib);
        return;
    }
    if (app->wg->mode != WG_DRAW)
        return;
    cursor_drag(app, zone, bar);
    widget_rect(app, bar, &(sfColor){70, 70, 70, 255});
    done[2] = set->mute ? 0 : bar[2] * set->volume / 100;
    widget_rect(app, done, &yellow);
    widget_dot(app, bar[0] + done[2], bar[1] + bar[3] / 2,
        app->player->vol_drag ? 11 : 8, set->mute ? &gray : &yellow);
    snprintf(label, sizeof(label), set->mute ? "muet" : "%d %%",
        set->volume);
    widget_text(app, label, (float [3]){bar[0] + bar[2] + 16,
        rect[1] + rect[3] / 2 - 14, 22}, &gray);
}
