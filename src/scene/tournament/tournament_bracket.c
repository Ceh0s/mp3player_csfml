/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a phase of a tournament drawn as boxes: one column per round, each
** match at the height given by its format and linked to the matches it
** comes from; a match ready to be played is framed, a click plays it;
** the match of the cursor has a white frame (blinking while the arrows
** move it); wider than the screen, it also scrolls in width (x_pos)
*/

#include "mp3player.h"

#include <math.h>

static const sfColor gray = {180, 180, 180, 255};
static const sfColor line_color = {120, 120, 120, 255};
static const sfColor sim_color = {110, 180, 255, 255};

/*
** at least 240 px wide, so that a name can be read
*/
float tour_column_w(stage_t const *st)
{
    float width = 1660.0 / (st->cols > 0 ? st->cols : 1);

    if (width > 320)
        return 320;
    return width < 240 ? 240 : width;
}

/*
** left of the column col on the screen
*/
float tour_column_x(app_t *app, int col)
{
    tourscene_t *scene = app->tourscene;

    return 130 + col * tour_column_w(&scene->stage) - scene->x_pos;
}

/*
** a side of the match m[index]: its score in blue if a game of it was
** simulated
*/
static void side(app_t *app, int index, int s, float const *box)
{
    tourscene_t *scene = app->tourscene;
    tmatch_t const *m = &scene->stage.m[index];
    rank_t const *rank = tour_rank(scene, m->ids[s]);
    sfColor const *color = m->winner == 1 - s ? &gray : &sfWhite;
    int sim = tournament_sim_match(scene->tour, &scene->stage, index);
    float y = box[1] + 3 + s * 30;
    char text[16];

    if (!rank) {
        widget_text(app, m->ids[s] == TOURNEY_BYE ? "Exempt" : "-",
            (float [3]){box[0] + 40, y, 22}, &gray);
        return;
    }
    snprintf(text, sizeof(text), "%d", m->seeds[s] + 1);
    widget_text(app, text, (float [3]){box[0] + 8, y + 3, 18}, &gray);
    widget_fit(app, rank_name(rank), (float [4]){box[0] + 40, y, 22,
        box[2] - 80}, color);
    if (m->ids[1 - s] >= 0) {
        snprintf(text, sizeof(text), "%d", m->wins[s]);
        widget_text(app, text, (float [3]){box[0] + box[2] - 26, y, 22},
            sim ? &sim_color : color);
    }
    if (mouse_in_rect(app, (float [4]){box[0], y, box[2], 30}))
        scene->hover = *rank;
}

/*
** white, apart from the yellow frame of a match ready to be played;
** blinking (about 1.2 s) while the arrows move the cursor
*/
static void cursor_frame(app_t *app, float const *box)
{
    tourscene_t *scene = app->tourscene;
    sfColor white = {255, 255, 255, 255};
    float x = box[0] - 9;
    float y = box[1] - 9;
    float w = box[2] + 18;
    float h = box[3] + 18;

    if (scene->navigate)
        white.a = 128 + 127 * sin(scene->blink / 1200000.0 * 6.2832);
    widget_rect(app, (float [4]){x, y, w, 4}, &white);
    widget_rect(app, (float [4]){x, y + h - 4, w, 4}, &white);
    widget_rect(app, (float [4]){x, y + 4, 4, h - 8}, &white);
    widget_rect(app, (float [4]){x + w - 4, y + 4, 4, h - 8}, &white);
}

/*
** returns 1 if it is now played or its games shown (the phase must not
** be read further)
*/
static int match_box(app_t *app, int index, float const *box)
{
    stage_t *st = &app->tourscene->stage;
    char name[64];

    if (st->m[index].tag && app->wg->mode == WG_DRAW) {
        stage_tag_name(st, index, name);
        widget_fit(app, name, (float [4]){box[0], box[1] - 34, 20, box[2]},
            &gray);
    }
    if (stage_playable(st, index)) {
        if (widget_button(app, box, "")) {
            tour_play(app, index);
            return 1;
        }
        if (app->wg->mode == WG_DRAW)
            widget_box(app, box, 1);
    } else if (tour_info_can(st, index) && app->wg->mode == WG_CLICK
        && mouse_in_rect(app, box)) {
        app->tourscene->info = index;
        app->wg->mode = WG_IDLE;
        return 1;
    } else if (app->wg->mode == WG_DRAW)
        widget_box(app, box, 0);
    if (app->wg->mode != WG_DRAW)
        return 0;
    side(app, index, 0, box);
    side(app, index, 1, box);
    if (index == app->tourscene->cursor)
        cursor_frame(app, box);
    return 0;
}

/*
** lines from the matches it comes from (their right) to the match m
** (its left, at x)
*/
static void links(app_t *app, tmatch_t const *m, float x)
{
    tourscene_t *scene = app->tourscene;
    stage_t const *st = &scene->stage;
    float y = scroll_y(&scene->list, m->y);
    float join = x - 20;
    float top = y;
    float bottom = y;
    float from_y = 0;
    float right = 0;
    int from[2] = {m->from[0], m->from[1]};

    for (int k = 0; k < 2; k++)
        if (from[k] >= 0 && stage_hidden(st, from[k]))
            from[k] = -1;
    if (app->wg->mode != WG_DRAW || (from[0] < 0 && from[1] < 0))
        return;
    for (int k = 0; k < 2; k++) {
        if (from[k] < 0)
            continue;
        from_y = scroll_y(&scene->list, st->m[from[k]].y);
        top = from_y < top ? from_y : top;
        bottom = from_y > bottom ? from_y : bottom;
    }
    if (!scroll_seen(&scene->list, top, bottom - top + 2))
        return;
    for (int k = 0; k < 2; k++)
        if (from[k] >= 0) {
            from_y = scroll_y(&scene->list, st->m[from[k]].y);
            right = tour_column_x(app, st->m[from[k]].col)
                + tour_column_w(st) - 40;
            widget_rect(app, (float [4]){right, from_y, join - right, 2},
                &line_color);
        }
    widget_rect(app, (float [4]){join, top, 2, bottom - top + 2},
        &line_color);
    widget_rect(app, (float [4]){join, y, 20, 2}, &line_color);
}

/*
** returns 1 if a match is now played
*/
static int boxes(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    stage_t *st = &scene->stage;
    float width = tour_column_w(st);
    float box[4] = {0, 0, width - 40, TOUR_BOX_H};

    for (int i = 0; i < st->nb; i++) {
        if (stage_hidden(st, i))
            continue;
        box[0] = tour_column_x(app, st->m[i].col);
        if (box[0] + width < 120 || box[0] - 40 > 1810)
            continue;
        box[1] = scroll_y(&scene->list, st->m[i].y) - TOUR_BOX_H / 2;
        links(app, &st->m[i], box[0]);
        if (scroll_seen(&scene->list, box[1] - 30, TOUR_BOX_H + 30)
            && match_box(app, i, box))
            return 1;
    }
    return 0;
}

/*
** the names of the columns over them; one cut on the left or on the
** right of the phase is not written
*/
static void titles(app_t *app, stage_t const *st)
{
    float width = tour_column_w(st);
    float x = 0;
    char name[64];

    for (int c = 0; c < st->cols; c++) {
        x = tour_column_x(app, c);
        if (x < 120 || x + width - 40 > 1810)
            continue;
        stage_column_name(st, c, 0, name);
        widget_fit(app, name, (float [4]){x, TOUR_TOP - 40, 22, width - 40},
            &gray);
    }
}

/*
** the lower bracket under the upper one: its title and the names of its
** columns, scrolling with it
*/
static void lower_titles(app_t *app, stage_t const *st)
{
    tourscene_t *scene = app->tourscene;
    float width = tour_column_w(st);
    float y = scroll_y(&scene->list, st->lower_y);
    float x = 0;
    char name[64];

    if (st->lower_y <= 0 || app->wg->mode != WG_DRAW
        || !scroll_seen(&scene->list, y - 70, 70))
        return;
    widget_text(app, "Bracket du bas", (float [3]){130 - scene->x_pos,
        y - 70, 24}, &sfWhite);
    for (int c = 0; c < st->cols; c++) {
        x = tour_column_x(app, c);
        stage_column_name(st, c, 1, name);
        if (x >= 120 && x + width - 40 <= 1810 && name[0] != ' ')
            widget_fit(app, name, (float [4]){x, y - 36, 20, width - 40},
                &gray);
    }
}

/*
** area and height of the phase given to its scroll (before a jump to
** the cursor too)
*/
void tour_bracket_frame(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    float area[4] = {120, TOUR_TOP, 1690,
        CONTENT_BOTTOM + app->extra_h - TOUR_TOP};

    scroll_frame(&scene->list, area, scene->stage.height);
}

void tour_bracket_rounds(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    titles(app, &scene->stage);
    tour_bracket_frame(app);
    scroll_bar_draw(app, &scene->list);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    lower_titles(app, &scene->stage);
    tour_groups_draw(app);
    tour_swiss_draw(app);
    boxes(app);
    scroll_rows_end(app);
}
