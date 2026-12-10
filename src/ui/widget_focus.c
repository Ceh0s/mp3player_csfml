/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a window over a screen used with the keyboard: while it is drawn
** (between focus_begin and focus_end) its buttons note their places; the
** arrows move a frame from one to another, Home and End go to the first
** and the last one, Enter does the click of the mouse on it
*/

#include "mp3player.h"

#include <math.h>

/*
** a frame of 4 px around a box, margin px out of it
*/
void widget_frame(app_t *app, float const *box, float margin,
    sfColor const *color)
{
    float x = box[0] - margin;
    float y = box[1] - margin;
    float w = box[2] + 2 * margin;
    float h = box[3] + 2 * margin;

    widget_rect(app, (float [4]){x, y, w, 4}, color);
    widget_rect(app, (float [4]){x, y + h - 4, w, 4}, color);
    widget_rect(app, (float [4]){x, y + 4, 4, h - 8}, color);
    widget_rect(app, (float [4]){x + w - 4, y + 4, 4, h - 8}, color);
}

/*
** white, blinking in about 1.2 s (time in us)
*/
sfColor focus_color(long time)
{
    sfColor white = {255, 255, 255, 255};

    white.a = 128 + 127 * sin(time / (double)FOCUS_BLINK * 6.2832);
    return white;
}

/*
** called by each button: its place is kept while a window is drawn
*/
void focus_note(app_t *app, float const *rect)
{
    focus_t *focus = &app->focus;

    if (!focus->noting || focus->nb >= FOCUS_MAX)
        return;
    memcpy(focus->rects[focus->nb], rect, sizeof(focus->rects[0]));
    focus->nb++;
}

/*
** id : of the window (not 0); the frame starts on its last button when
** it opens, and goes to the button clicked with the mouse
*/
void focus_begin(app_t *app, int id)
{
    focus_t *focus = &app->focus;

    if (app->wg->mode == WG_CLICK)
        for (int i = 0; i < focus->nb; i++)
            if (mouse_in_rect(app, focus->rects[i]))
                memcpy(focus->at, focus->rects[i], sizeof(focus->at));
    if (app->wg->mode != WG_DRAW)
        return;
    focus->opened = focus->id != id;
    focus->id = id;
    focus->shown = 1;
    focus->noting = 1;
    focus->nb = 0;
}

static float distance(float const *a, float const *b)
{
    float x = a[0] + a[2] / 2 - b[0] - b[2] / 2;
    float y = a[1] + a[3] / 2 - b[1] - b[3] / 2;

    return x * x + y * y;
}

/*
** the button under the frame, the nearest one if it is gone
*/
static int focus_index(focus_t const *focus)
{
    int best = 0;

    for (int i = 1; i < focus->nb; i++)
        if (distance(focus->rects[i], focus->at)
            < distance(focus->rects[best], focus->at))
            best = i;
    return best;
}

static void go_to(focus_t *focus, int index)
{
    memcpy(focus->at, focus->rects[index], sizeof(focus->at));
    focus->blink = 0;
}

void focus_end(app_t *app)
{
    focus_t *focus = &app->focus;
    sfColor color;

    if (!focus->noting)
        return;
    focus->noting = 0;
    if (focus->nb == 0)
        return;
    if (focus->opened)
        go_to(focus, focus->nb - 1);
    memcpy(focus->at, focus->rects[focus_index(focus)], sizeof(focus->at));
    focus->blink = (focus->blink + app->delta_us) % FOCUS_BLINK;
    color = focus_color(focus->blink);
    widget_frame(app, focus->at, 6, &color);
}

/*
** how far the button b is from a in the direction dir ({x, y}), less than
** 0 if it is not there; left and right stay on the same row, up and down
** take the nearest row first
*/
static float gap(float const *a, float const *b, int const *dir)
{
    float x = b[0] + b[2] / 2 - a[0] - a[2] / 2;
    float y = b[1] + b[3] / 2 - a[1] - a[3] / 2;
    int same_row = b[1] < a[1] + a[3] && a[1] < b[1] + b[3];

    if (dir[0] != 0)
        return same_row && x * dir[0] > 0 ? x * dir[0] : -1;
    if (same_row || y * dir[1] <= 0)
        return -1;
    return y * dir[1] * VIEW_W + fabs(x);
}

/*
** returns 1 if the key moves the frame of the window
*/
int focus_key(app_t *app, sfKeyCode code)
{
    focus_t *focus = &app->focus;
    int dir[2] = {(code == sfKeyRight) - (code == sfKeyLeft),
        (code == sfKeyDown) - (code == sfKeyUp)};
    int best = -1;
    float least = 0;
    float far = 0;

    if (focus->nb == 0)
        return 0;
    if (code == sfKeyHome || code == sfKeyEnd) {
        go_to(focus, code == sfKeyHome ? 0 : focus->nb - 1);
        return 1;
    }
    if (dir[0] == 0 && dir[1] == 0)
        return 0;
    for (int i = 0; i < focus->nb; i++) {
        far = gap(focus->at, focus->rects[i], dir);
        if (far >= 0 && (best < 0 || far < least)) {
            best = i;
            least = far;
        }
    }
    if (best >= 0)
        go_to(focus, best);
    return 1;
}

/*
** the click of the mouse in the middle of the frame, given to the window
** (the function that draws it); returns 0 if it was not drawn yet
*/
int focus_click(app_t *app, void (*window)(app_t *app))
{
    sfVector2f mouse = app->mouse;
    float const *at = app->focus.at;

    if (app->focus.nb == 0)
        return 0;
    app->mouse = (sfVector2f){at[0] + at[2] / 2, at[1] + at[3] / 2};
    app->wg->mode = WG_CLICK;
    window(app);
    app->wg->mode = WG_DRAW;
    app->mouse = mouse;
    return 1;
}

/*
** after each drawing of the screen: the window is closed when it was not
** drawn
*/
void focus_check(app_t *app)
{
    if (!app->focus.shown) {
        app->focus.id = 0;
        app->focus.nb = 0;
    }
    app->focus.shown = 0;
}
