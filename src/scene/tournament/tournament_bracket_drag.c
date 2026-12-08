/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** matches of a free bracket placed by hand in its editor: a match held
** and moved follows the mouse (on a grid of half a box if it is on) and
** goes to the column it is dropped on; the arrows move the match chosen
** (up / down by a step, left / right to the next column)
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
    be->fmt->matches[be->drag].y = snap(app, be->drag_y
        + app->mouse.y - be->press[1]);
    be->drag_col = column_at(app, be);
}

/*
** a press on a match holds it (not with Shift, which links); its release
** after a move is not a click (app->scroll_held)
*/
void tour_bedit_drag(app_t *app)
{
    bedit_t *be = &app->tourscene->bedit;
    int down = sfMouse_isButtonPressed(sfMouseLeft);

    if (!be->fmt || be->col_edit >= 0) {
        be->was_down = down;
        return;
    }
    if (down && !be->was_down && !sfKeyboard_isKeyPressed(sfKeyLShift)
        && !sfKeyboard_isKeyPressed(sfKeyRShift)) {
        be->drag = match_at(app, be);
        be->drag_moved = 0;
        be->press[0] = app->mouse.x;
        be->press[1] = app->mouse.y;
        if (be->drag >= 0) {
            be->drag_y = be->stage.m[be->drag].y;
            be->drag_col = be->fmt->matches[be->drag].col;
        }
    }
    be->was_down = down;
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
** the arrows move the match chosen; returns 1 if the key is used
*/
int tour_bedit_arrow(app_t *app, sfKeyCode code)
{
    bedit_t *be = &app->tourscene->bedit;
    bmatch_t *m = NULL;
    float y = 0;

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
