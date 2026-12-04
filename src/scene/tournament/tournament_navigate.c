/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** choosing a match of the bracket with the keyboard: the action key
** (Tab unless changed in the settings) starts it, the arrows move the
** cursor from a match ready to be played to another, Enter plays it,
** Escape or the action key stops it
*/

#include "mp3player.h"

#include <math.h>

/*
** matches shown in a round (the last one has the third place under it)
*/
static int round_matches(bracket_t const *b, int round)
{
    if (round == b->rounds - 1 && b->third)
        return 2;
    return b->size >> (round + 1);
}

/*
** next match ready to be played up (step = -1) or down (1) in the round
** of the cursor; -1 if none
*/
static int vertical(bracket_t const *b, int cursor, int step)
{
    int round = 0;
    int match = 0;
    int base = 0;

    bracket_place(b, cursor, &round, &match);
    base = bracket_base(b, round);
    for (int k = match + step; k >= 0 && k < round_matches(b, round);
        k += step)
        if (bracket_playable(b, base + k))
            return base + k;
    return -1;
}

/*
** match ready to be played in the round before (step = -1) or after (1),
** the nearest in height of the cursor; -1 if none
*/
static int horizontal(bracket_t const *b, int cursor, int step)
{
    int round = 0;
    int match = 0;
    int best = -1;
    float y = 0;
    float gap = 0;
    float best_gap = 0;

    bracket_place(b, cursor, &round, &match);
    y = tour_box_center(b, round, match);
    round += step;
    if (round < 0 || round >= b->rounds)
        return -1;
    for (int k = 0; k < round_matches(b, round); k++) {
        if (!bracket_playable(b, bracket_base(b, round) + k))
            continue;
        gap = fabs(tour_box_center(b, round, k) - y);
        if (best < 0 || gap < best_gap) {
            best = bracket_base(b, round) + k;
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
    bracket_t const *b = &scene->bracket;

    if (scene->navigate) {
        scene->navigate = 0;
        return;
    }
    if (scene->cursor < 0 || scene->cursor >= b->size
        || !bracket_playable(b, scene->cursor))
        scene->cursor = bracket_next(b);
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
    bracket_t const *b = &scene->bracket;
    int to = -1;

    if (!scene->navigate || scene->cursor < 0)
        return 0;
    if (code == sfKeyEnter) {
        tour_play(app, scene->cursor);
        return 1;
    }
    if (code == sfKeyUp || code == sfKeyDown)
        to = vertical(b, scene->cursor, code == sfKeyUp ? -1 : 1);
    else if (code == sfKeyLeft || code == sfKeyRight)
        to = horizontal(b, scene->cursor, code == sfKeyLeft ? -1 : 1);
    else
        return 0;
    if (to >= 0) {
        scene->cursor = to;
        scene->blink = 0;
        tour_follow(app, 1);
    }
    return 1;
}
