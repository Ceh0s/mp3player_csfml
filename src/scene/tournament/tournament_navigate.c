/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** choosing a match of a phase with the keyboard: the action key (Tab
** unless changed in the settings) starts it, the arrows move the cursor
** from a match ready to be played to another (up and down in its
** column, left and right to the nearest in the next column that has
** one), Enter plays it, Escape or the action key stops it
*/

#include "mp3player.h"

#include <math.h>

/*
** next match ready to be played above (step = -1) or below (1) the
** cursor in its column; -1 if none
*/
static int vertical(stage_t const *st, int cursor, int step)
{
    tmatch_t const *from = &st->m[cursor];
    float gap = 0;
    float best_gap = 0;
    int best = -1;

    for (int i = 0; i < st->nb; i++) {
        if (i == cursor || st->m[i].col != from->col
            || !stage_playable(st, i))
            continue;
        gap = (st->m[i].y - from->y) * step;
        if (gap <= 0)
            continue;
        if (best < 0 || gap < best_gap) {
            best = i;
            best_gap = gap;
        }
    }
    return best;
}

/*
** match ready to be played in the nearest column on the left (step =
** -1) or on the right (1) that has one, the nearest in height; -1 if none
*/
static int horizontal(stage_t const *st, int cursor, int step)
{
    tmatch_t const *from = &st->m[cursor];
    int best = -1;
    float gap = 0;
    float best_gap = 0;

    for (int col = from->col + step; col >= 0 && col < st->cols && best < 0;
        col += step)
        for (int i = 0; i < st->nb; i++) {
            if (st->m[i].col != col || !stage_playable(st, i))
                continue;
            gap = fabs(st->m[i].y - from->y);
            if (best < 0 || gap < best_gap) {
                best = i;
                best_gap = gap;
            }
        }
    return best;
}

/*
** on, the cursor goes to the next match if it is not on one ready to be
** played; never on when none is left
*/
void tour_navigate_toggle(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    stage_t const *st = &scene->stage;

    if (scene->navigate) {
        scene->navigate = 0;
        return;
    }
    if (!stage_playable(st, scene->cursor))
        scene->cursor = stage_next(st);
    if (scene->cursor < 0)
        return;
    scene->navigate = 1;
    scene->blink = 0;
    tour_follow(app, 1);
}

/*
** keys while the cursor is moved; returns 1 if the key was used
*/
int tour_navigate_key(app_t *app, sfKeyCode code)
{
    tourscene_t *scene = app->tourscene;
    stage_t const *st = &scene->stage;
    int to = -1;

    if (!scene->navigate || scene->cursor < 0 || scene->cursor >= st->nb)
        return 0;
    if (code == sfKeyEnter) {
        tour_play(app, scene->cursor);
        return 1;
    }
    if (code == sfKeyUp || code == sfKeyDown)
        to = vertical(st, scene->cursor, code == sfKeyUp ? -1 : 1);
    else if (code == sfKeyLeft || code == sfKeyRight)
        to = horizontal(st, scene->cursor, code == sfKeyLeft ? -1 : 1);
    else
        return 0;
    if (to >= 0) {
        scene->cursor = to;
        scene->blink = 0;
        tour_follow(app, 1);
    }
    return 1;
}
