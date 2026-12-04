/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the bracket follows its cursor (after a match, with the arrows), and
** its scroll in width when it has more than 7 rounds: Shift + wheel,
** left and right arrows, sliding as the scroll of the lists
*/

#include "mp3player.h"

#include <math.h>

/* left and width of the bracket on the screen (as its scroll area) */
static const float area_x = 120;
static const float area_w = 1690;

static float x_max(bracket_t const *b)
{
    float hidden = b->rounds * tour_column_w(b) - area_w + 10;

    return hidden > 0 ? hidden : 0;
}

static float x_bounded(bracket_t const *b, float x)
{
    if (x > x_max(b))
        x = x_max(b);
    return x < 0 ? 0 : x;
}

/*
** pixels > 0 goes right
*/
void tour_x_by(app_t *app, float pixels)
{
    tourscene_t *scene = app->tourscene;

    scene->x_to = x_bounded(&scene->bracket, scene->x_to + pixels);
}

/*
** a part of the distance left at each tick, as scroll_update
*/
void tour_x_update(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    float left = 0;

    scene->x_to = x_bounded(&scene->bracket, scene->x_to);
    left = scene->x_to - scene->x_pos;
    scene->x_pos += left * (1 - exp(-app->delta_us / SCROLL_US));
    if (fabs(scene->x_to - scene->x_pos) < 1)
        scene->x_pos = scene->x_to;
    if (scene->x_pos != scene->x_to)
        app->tick_loop = TICK_SMOOTH;
}

/*
** target is the place aimed at; slide : 0 to go there at once
*/
static void go_y(scroll_t *list, float target, int slide)
{
    if (slide)
        scroll_by(list, target - list->to);
    else
        scroll_snap(list, target);
}

static void go_x(tourscene_t *scene, float target, int slide)
{
    scene->x_to = x_bounded(&scene->bracket, target);
    if (!slide)
        scene->x_pos = scene->x_to;
}

/*
** the match of the cursor is brought to the middle of the screen if it
** is not wholly seen (where the screen goes, not where it is now)
*/
void tour_follow(app_t *app, int slide)
{
    tourscene_t *scene = app->tourscene;
    bracket_t const *b = &scene->bracket;
    float width = tour_column_w(b);
    int round = 0;
    int match = 0;
    float y = 0;
    float x = 0;

    if (scene->cursor < 0 || scene->cursor >= b->size)
        return;
    tour_bracket_frame(app);
    bracket_place(b, scene->cursor, &round, &match);
    y = tour_box_center(b, round, match);
    if (y - TOUR_BOX_H / 2 - 8 < scene->list.to
        || y + TOUR_BOX_H / 2 + 8 > scene->list.to + scene->list.area[3])
        go_y(&scene->list, y - scene->list.area[3] / 2, slide);
    x = 130 + round * width - area_x;
    if (x - 8 < scene->x_to || x + width - 32 > scene->x_to + area_w)
        go_x(scene, x + (width - 40) / 2 - area_w / 2, slide);
}
