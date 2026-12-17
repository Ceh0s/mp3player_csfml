/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** phases of a template or of a tournament being created dragged to
** another place: "Phase N" pressed, moved by more than 10 pixels and let
** go where it goes (a yellow line shows it); the move is done at the next
** image, by the editor itself (tournament_plan_edit.c), so the creation
** sees its phases change as with a click
*/

#include "mp3player.h"

/*
** pixels from the top of the phases to the mouse, scroll included
*/
static float mouse_offset(app_t *app)
{
    scroll_t const *rows = &app->tourscene->plan_rows;

    return app->mouse.y - rows->area[1] + (int)rows->pos;
}

/*
** place under the mouse: before the phase whose upper half holds it
*/
static int drop_place(app_t *app)
{
    int nb = app->tourscene->plan_seen->nb_phases;
    float pos = (mouse_offset(app) + PLAN_ROW / 2.0) / PLAN_ROW;
    int place = pos < 0 ? 0 : (int)pos;

    return place > nb ? nb : place;
}

static int moved_enough(app_t *app)
{
    float dx = app->mouse.x - app->wg->press.x;
    float dy = app->mouse.y - app->wg->press.y;

    return dx * dx + dy * dy > 100;
}

/*
** left button pressed: a phase is held if it is on its "Phase N"
*/
void tour_plan_press(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    float const *area = scene->plan_rows.area;
    float offset = mouse_offset(app);
    int k = offset < 0 ? -1 : (int)(offset / PLAN_ROW);

    scene->plan_drag = 0;
    scene->plan_drop = 0;
    if (!scene->plan_seen || app->mouse.y < area[1]
        || app->mouse.y > area[1] + area[3] || app->mouse.x < PLAN_X
        || app->mouse.x > PLAN_X + PLAN_HANDLE_W || k < 0
        || k >= scene->plan_seen->nb_phases
        || offset - k * PLAN_ROW > 52)
        return;
    scene->plan_drag = k + 1;
}

/*
** left button let go: returns 1 if a phase was dragged (the release is
** then not a click)
*/
int tour_plan_release(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    if (scene->plan_drag == 0 || !scene->plan_seen || !moved_enough(app)) {
        scene->plan_drag = 0;
        return 0;
    }
    scene->plan_drop = drop_place(app) + 1;
    return 1;
}

/*
** the phase let go goes to its place (called before the phases are drawn)
*/
void tour_plan_drop(app_t *app, tplan_t *plan)
{
    tourscene_t *scene = app->tourscene;

    if (scene->plan_drop > 0 && scene->plan_drag > 0)
        plan_phase_move(plan, scene->plan_drag - 1, scene->plan_drop - 1);
    if (scene->plan_drop > 0 || !app->left_down) {
        scene->plan_drag = 0;
        scene->plan_drop = 0;
    }
}

/*
** the phase held is lit, a line shows where it will go
*/
void tour_plan_drag_draw(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    scroll_t const *rows = &scene->plan_rows;
    sfColor held = {255, 200, 0, 60};
    sfColor line = {255, 200, 0, 255};
    float rect[4] = {PLAN_X - 10, 0, 902, PLAN_ROW};

    if (app->wg->mode != WG_DRAW || scene->plan_drag == 0
        || !app->left_down || !moved_enough(app))
        return;
    rect[1] = scroll_y(rows, (scene->plan_drag - 1) * PLAN_ROW) - 4;
    widget_rect(app, rect, &held);
    rect[1] = scroll_y(rows, drop_place(app) * PLAN_ROW) - 6;
    if (rect[1] < rows->area[1])
        rect[1] = rows->area[1];
    rect[3] = 4;
    widget_rect(app, rect, &line);
}

/*
** a phase held above or under the list scrolls it, DRAG_SPEED pixels per
** second
*/
void tour_plan_drag_scroll(app_t *app)
{
    scroll_t *rows = &app->tourscene->plan_rows;
    float pixels = DRAG_SPEED * app->delta_us / 1000000.0;

    if (app->tourscene->plan_drag == 0 || !app->left_down)
        return;
    if (app->mouse.y < rows->area[1])
        scroll_by(rows, -pixels);
    else if (app->mouse.y > rows->area[1] + rows->area[3])
        scroll_by(rows, pixels);
}
