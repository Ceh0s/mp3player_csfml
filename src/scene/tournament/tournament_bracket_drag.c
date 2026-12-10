/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** matches of a free bracket placed by hand in its editor: a match held
** and moved follows the mouse (on a grid of half a box if it is on) and
** goes to the column and the block (upper or lower bracket) it is dropped
** on; the arrows move the match chosen
** (up / down by a step, left / right to the next column); a zone drawn
** from an empty place groups its matches, moved or removed together
** (custom_group.c)
*/

#include "mp3player.h"

#include <math.h>

#define DRAG_START 8
#define GRID_STEP (TOUR_UNIT / 2)

/*
** a height in a block, on the grid (if it is on), never over its top
*/
static int snap(app_t *app, float y)
{
    if (app->lib->settings.bracket_grid)
        y = roundf(y / GRID_STEP) * GRID_STEP;
    return y < GRID_STEP ? GRID_STEP : y;
}

/*
** the column under the mouse, within those of the bracket
*/
static int column_at(app_t *app, bedit_t const *be)
{
    int col = (app->mouse.x - tour_bedit_col_x(be, 0)) / BEDIT_COL_W;

    if (col < 0)
        return 0;
    return col >= be->fmt->nb_cols ? be->fmt->nb_cols - 1 : col;
}

/*
** the match under the mouse in the preview, -1 if none
*/
static int match_at(app_t *app, bedit_t const *be)
{
    stage_t const *st = &be->stage;
    float box[4] = {0, 0, BEDIT_BOX_W, TOUR_BOX_H};

    if (app->mouse.y < BEDIT_TOP
        || app->mouse.y > tour_bedit_bottom(app))
        return -1;
    for (int i = 0; i < st->nb && i < be->fmt->nb_matches; i++) {
        box[0] = tour_bedit_col_x(be, st->m[i].col);
        box[1] = scroll_y(&be->list, st->m[i].y) - TOUR_BOX_H / 2;
        if (mouse_in_rect(app, box))
            return i;
    }
    return -1;
}

/*
** 2 matches or more grouped: they only move together
*/
int tour_bedit_grouping(bedit_t const *be)
{
    return be->fmt && custom_group_count(be->fmt) >= 2;
}

/*
** the column where the match i is drawn: the one under the mouse while
** it is held (with its group)
*/
int tour_bedit_drawn_col(bedit_t const *be, int i)
{
    int col = be->fmt->matches[i].col;
    int shift = 0;

    if (be->drag < 0 || !be->drag_moved)
        return col;
    if (i == be->drag)
        return be->drag_col;
    if (!be->fmt->matches[i].grouped || !be->fmt->matches[be->drag].grouped)
        return col;
    shift = be->drag_col - be->fmt->matches[be->drag].col;
    return col + shift < 0 ? 0 : col + shift;
}

/*
** top of a block in the preview
*/
static int block_top(bedit_t const *be, int lower)
{
    return lower ? roundf(be->stage.lower_y) : 0;
}

/*
** the block of the grouped matches, -1 if they are in both
*/
static int group_block(format_t const *fmt)
{
    int block = -2;

    for (int i = 0; i < fmt->nb_matches; i++) {
        if (!fmt->matches[i].grouped)
            continue;
        if (block != -2 && block != fmt->matches[i].lower)
            return -1;
        block = fmt->matches[i].lower;
    }
    return block;
}

/*
** the matches held are drawn where the mouse brings them
*/
void tour_bedit_held(bedit_t *be)
{
    stage_t *st = &be->stage;

    if (be->drag < 0 || !be->drag_moved || be->drag >= be->fmt->nb_matches)
        return;
    for (int i = 0; i < st->nb && i < be->fmt->nb_matches; i++) {
        if (i != be->drag && !(be->fmt->matches[i].grouped
                && be->fmt->matches[be->drag].grouped))
            continue;
        st->m[i].y += be->drag_dy;
        if (st->m[i].y + TOUR_UNIT / 2 + 8 > st->height)
            st->height = st->m[i].y + TOUR_UNIT / 2 + 8;
    }
}

/*
** the grouped matches stay where they are drawn, d pixels lower (higher
** if d < 0) but never over the top of their block; lower : block they go
** to (-1 = each keeps its own), all of them or they do not move
*/
static void group_place(bedit_t *be, float d, int lower)
{
    format_t *fmt = be->fmt;
    size_t size = fmt->nb_matches * sizeof(bmatch_t);
    bmatch_t *before = malloc(size + 1);
    int least = GRID_STEP;
    bmatch_t *m = NULL;

    if (!before)
        return;
    memcpy(before, fmt->matches, size);
    for (int i = 0; i < be->stage.nb && i < fmt->nb_matches; i++) {
        m = &fmt->matches[i];
        if (!m->grouped)
            continue;
        m->y = roundf(be->stage.m[i].y + d) - block_top(be, lower < 0
            ? m->lower : lower);
        least = m->y < least ? m->y : least;
    }
    for (int i = 0; i < fmt->nb_matches; i++)
        if (fmt->matches[i].grouped)
            fmt->matches[i].y += GRID_STEP - least;
    if (lower >= 0 && custom_group_lower(fmt, lower) == 84)
        memcpy(fmt->matches, before, size);
    free(before);
}

/*
** the grouped matches go cols columns to the right (to the left if < 0),
** a column at a time, all of them or none
*/
static void group_shift(bedit_t *be, int cols)
{
    int step = cols > 0 ? 1 : -1;

    for (int k = 0; k != cols; k += step)
        if (custom_group_shift(be->fmt, step) == 84)
            return;
}

/*
** the zone between the press and the mouse
*/
void tour_bedit_zone_rect(app_t *app, bedit_t const *be, float *rect)
{
    rect[0] = fminf(be->press[0], app->mouse.x);
    rect[1] = fminf(be->press[1], app->mouse.y);
    rect[2] = fabsf(app->mouse.x - be->press[0]);
    rect[3] = fabsf(app->mouse.y - be->press[1]);
}

static int overlap(float const *a, float const *b)
{
    return a[0] < b[0] + b[2] && b[0] < a[0] + a[2]
        && a[1] < b[1] + b[3] && b[1] < a[1] + a[3];
}

/*
** the zone let go: the matches it touches are grouped (one alone is
** only chosen)
*/
static void zone_end(app_t *app, bedit_t *be)
{
    stage_t const *st = &be->stage;
    float rect[4];
    float box[4] = {0, 0, BEDIT_BOX_W, TOUR_BOX_H};
    int last = -1;

    tour_bedit_zone_rect(app, be, rect);
    custom_group_clear(be->fmt);
    for (int i = 0; i < st->nb && i < be->fmt->nb_matches; i++) {
        box[0] = tour_bedit_col_x(be, st->m[i].col);
        box[1] = scroll_y(&be->list, st->m[i].y) - TOUR_BOX_H / 2;
        if (overlap(box, rect)) {
            be->fmt->matches[i].grouped = 1;
            last = i;
        }
    }
    be->sel = -1;
    if (custom_group_count(be->fmt) == 1) {
        custom_group_clear(be->fmt);
        be->sel = last;
    }
    be->side = -1;
    be->col_sel = -1;
    be->del_ask = 0;
}

/*
** a zone drawn from an empty place of the preview (not on its slider)
*/
static int in_preview(app_t *app)
{
    return app->mouse.x >= 120 && app->mouse.x <= 1810
        && app->mouse.y >= BEDIT_TOP
        && app->mouse.y <= tour_bedit_bottom(app);
}

static void zone_hold(app_t *app, bedit_t *be, int down)
{
    float moved = fabsf(app->mouse.y - be->press[1])
        + fabsf(app->mouse.x - be->press[0]);

    if (!down) {
        if (be->zone == 2)
            zone_end(app, be);
        be->zone = 0;
        return;
    }
    if (be->zone == 1 && moved >= DRAG_START)
        be->zone = 2;
    if (be->zone == 2)
        app->scroll_held = 1;
}

/*
** let go: a match alone is moved as a group of one, then chosen
*/
static void drop(bedit_t *be)
{
    format_t *fmt = be->fmt;
    int alone = !fmt->matches[be->drag].grouped;
    int cols = be->drag_col - fmt->matches[be->drag].col;

    fmt->matches[be->drag].grouped = 1;
    group_place(be, 0, group_block(fmt) < 0 ? -1 : be->drag_low);
    group_shift(be, cols);
    for (int i = 0; alone && i < fmt->nb_matches; i++)
        if (fmt->matches[i].grouped)
            be->sel = i;
    if (alone)
        custom_group_clear(fmt);
    be->side = -1;
    be->drag = -1;
}

/*
** the match held follows the mouse: on the grid of the block under it (a
** group in both blocks does not change of block)
*/
static void hold(app_t *app, bedit_t *be)
{
    bmatch_t const *m = &be->fmt->matches[be->drag];
    float y = be->drag_y + app->mouse.y - be->press[1];
    float moved = fabsf(app->mouse.y - be->press[1])
        + fabsf(app->mouse.x - be->press[0]);
    int top = 0;

    if (!be->drag_moved && moved < DRAG_START)
        return;
    be->drag_moved = 1;
    app->scroll_held = 1;
    be->drag_low = be->stage.lower_y > 0
        && y >= be->stage.lower_y - CUSTOM_LOWER_GAP / 2;
    if (m->grouped && group_block(be->fmt) < 0)
        be->drag_low = m->lower;
    top = block_top(be, be->drag_low);
    be->drag_dy = top + snap(app, y - top) - be->drag_y;
    be->drag_col = column_at(app, be);
}

/*
** a press on a match holds it (with its group if it is grouped; a match
** out of the group leaves it), not with Shift, which links; a press on an
** empty place (even with Shift) draws a zone; their release after a move is not a click
** (app->scroll_held)
*/
static void press(app_t *app, bedit_t *be)
{
    be->drag = match_at(app, be);
    if (be->drag >= 0 && (sfKeyboard_isKeyPressed(sfKeyLShift)
            || sfKeyboard_isKeyPressed(sfKeyRShift))) {
        be->drag = -1;
        return;
    }
    be->drag_moved = 0;
    be->press[0] = app->mouse.x;
    be->press[1] = app->mouse.y;
    if (be->drag >= 0) {
        if (!be->fmt->matches[be->drag].grouped)
            custom_group_clear(be->fmt);
        be->del_ask = 0;
        be->drag_y = be->stage.m[be->drag].y;
        be->drag_dy = 0;
        be->drag_col = be->fmt->matches[be->drag].col;
        be->drag_low = be->fmt->matches[be->drag].lower;
    } else if (in_preview(app))
        be->zone = 1;
}

void tour_bedit_drag(app_t *app)
{
    bedit_t *be = &app->tourscene->bedit;
    int down = app->left_down;

    if (!be->fmt || be->col_edit >= 0) {
        be->was_down = down;
        return;
    }
    if (down && !be->was_down)
        press(app, be);
    be->was_down = down;
    if (be->zone) {
        zone_hold(app, be, down);
        return;
    }
    if (be->drag < 0 || be->drag >= be->fmt->nb_matches) {
        be->drag = -1;
        return;
    }
    if (down)
        hold(app, be);
    else if (be->drag_moved) {
        app->scroll_held = 1;
        drop(be);
    } else
        be->drag = -1;
}

/*
** the arrows move the grouped matches; returns 1 if the key is used
*/
static int group_arrow(bedit_t *be, sfKeyCode code)
{
    if (code == sfKeyUp || code == sfKeyDown) {
        group_place(be, code == sfKeyUp ? -GRID_STEP : GRID_STEP, -1);
        return 1;
    }
    if (code == sfKeyLeft || code == sfKeyRight) {
        group_shift(be, code == sfKeyLeft ? -1 : 1);
        return 1;
    }
    return 0;
}

/*
** the arrows move the match chosen, or the group; returns 1 if the key
** is used
*/
int tour_bedit_arrow(app_t *app, sfKeyCode code)
{
    bedit_t *be = &app->tourscene->bedit;
    bmatch_t *m = NULL;
    float y = 0;

    if (be->fmt && be->col_edit < 0 && tour_bedit_grouping(be))
        return group_arrow(be, code);
    if (!be->fmt || be->col_edit >= 0 || be->sel < 0
        || be->sel >= be->fmt->nb_matches || be->sel >= be->stage.nb)
        return 0;
    m = &be->fmt->matches[be->sel];
    y = be->stage.m[be->sel].y - block_top(be, m->lower);
    if (code == sfKeyUp || code == sfKeyDown) {
        m->y = snap(app, y + (code == sfKeyUp ? -GRID_STEP : GRID_STEP));
        return 1;
    }
    if (code == sfKeyLeft || code == sfKeyRight) {
        be->sel = custom_move(be->fmt, be->sel, code == sfKeyLeft ? -1 : 1,
            1);
        be->side = -1;
        return 1;
    }
    return 0;
}
