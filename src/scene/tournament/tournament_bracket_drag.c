/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** matches of a free bracket placed by hand in its editor: a match held
** and moved follows the mouse (on a grid of half a box if it is on) and
** goes to the column it is dropped on; the arrows move the match chosen
** (up / down by a step, left / right to the next column); a zone drawn
** from an empty place groups its matches, moved or removed together
** (custom_group.c)
*/

#include "mp3player.h"

#include <math.h>

#define DRAG_START 8
#define GRID_STEP (TOUR_UNIT / 2)

/*
** a height on the grid (if it is on), never over the top of the bracket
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
        || app->mouse.y > BEDIT_BOTTOM + app->extra_h)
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
** the grouped matches go d pixels lower (higher if d < 0), never over
** the top of the bracket
*/
static void group_lift(bedit_t *be, float d)
{
    stage_t const *st = &be->stage;
    float top = -1;

    for (int i = 0; i < st->nb && i < be->fmt->nb_matches; i++)
        if (be->fmt->matches[i].grouped && (top < 0 || st->m[i].y < top))
            top = st->m[i].y;
    if (top >= 0 && top + d < GRID_STEP)
        d = GRID_STEP - top;
    for (int i = 0; i < st->nb && i < be->fmt->nb_matches; i++)
        if (be->fmt->matches[i].grouped)
            be->fmt->matches[i].y = roundf(st->m[i].y + d);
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
        && app->mouse.y <= BEDIT_BOTTOM + app->extra_h;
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
** the match i goes to the column col, one column at a time; stops where
** a move is refused (a source would come after it); returns its index
*/
static int to_column(format_t *fmt, int i, int col)
{
    int step = col > fmt->matches[i].col ? 1 : -1;
    int before = 0;

    while (fmt->matches[i].col != col) {
        before = fmt->matches[i].col;
        i = custom_move(fmt, i, step, 1);
        if (fmt->matches[i].col == before)
            break;
    }
    return i;
}

static void drop(bedit_t *be)
{
    if (be->fmt->matches[be->drag].grouped)
        group_shift(be, be->drag_col - be->fmt->matches[be->drag].col);
    else
        be->sel = to_column(be->fmt, be->drag, be->drag_col);
    be->side = -1;
    be->drag = -1;
}

static void hold(app_t *app, bedit_t *be)
{
    float moved = fabsf(app->mouse.y - be->press[1])
        + fabsf(app->mouse.x - be->press[0]);

    if (!be->drag_moved && moved < DRAG_START)
        return;
    be->drag_moved = 1;
    app->scroll_held = 1;
    if (be->fmt->matches[be->drag].grouped)
        group_lift(be, snap(app, be->drag_y + app->mouse.y - be->press[1])
            - be->stage.m[be->drag].y);
    else
        be->fmt->matches[be->drag].y = snap(app, be->drag_y
            + app->mouse.y - be->press[1]);
    be->drag_col = column_at(app, be);
}

/*
** a press on a match holds it (with its group if it is grouped; a match
** out of the group leaves it), not with Shift, which links; a press on an
** empty place draws a zone; their release after a move is not a click
** (app->scroll_held)
*/
static void press(app_t *app, bedit_t *be)
{
    be->drag = match_at(app, be);
    be->drag_moved = 0;
    be->press[0] = app->mouse.x;
    be->press[1] = app->mouse.y;
    if (be->drag >= 0) {
        if (!be->fmt->matches[be->drag].grouped)
            custom_group_clear(be->fmt);
        be->del_ask = 0;
        be->drag_y = be->stage.m[be->drag].y;
        be->drag_col = be->fmt->matches[be->drag].col;
    } else if (in_preview(app))
        be->zone = 1;
}

void tour_bedit_drag(app_t *app)
{
    bedit_t *be = &app->tourscene->bedit;
    int down = sfMouse_isButtonPressed(sfMouseLeft);

    if (!be->fmt || be->col_edit >= 0) {
        be->was_down = down;
        return;
    }
    if (down && !be->was_down && !sfKeyboard_isKeyPressed(sfKeyLShift)
        && !sfKeyboard_isKeyPressed(sfKeyRShift))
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
        group_lift(be, code == sfKeyUp ? -GRID_STEP : GRID_STEP);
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
    y = be->stage.m[be->sel].y;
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
