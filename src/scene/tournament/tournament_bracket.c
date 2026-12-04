/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** bracket of a tournament: one column per round, each match centered
** between the two it comes from and linked to them; a match ready to
** be played is framed, a click plays it; the match of the cursor has a
** yellow frame (blinking while the arrows move it); wider than the
** screen past 7 rounds, the bracket also scrolls in width (x_pos)
*/

#include "mp3player.h"

#include <math.h>

static const sfColor gray = {180, 180, 180, 255};
static const sfColor line_color = {120, 120, 120, 255};

/*
** at least 240 px wide, so that a name can be read
*/
float tour_column_w(bracket_t const *b)
{
    float width = 1660.0 / b->rounds;

    if (width > 320)
        return 320;
    return width < 240 ? 240 : width;
}

/*
** offset of the middle of the match (round, match) from the top of the
** bracket; the third place goes under the final
*/
float tour_box_center(bracket_t const *b, int round, int match)
{
    float first = (float)match * (1 << round) + ((1 << round) - 1) / 2.0;

    if (round == b->rounds - 1 && match == 1)
        return tour_box_center(b, round, 0) + TOUR_BOX_H + 56;
    return TOUR_UNIT * first + TOUR_UNIT / 2;
}

static void side(app_t *app, tmatch_t const *m, int s, float const *box)
{
    tourscene_t *scene = app->tourscene;
    rank_t const *rank = tour_rank(scene, m->ids[s]);
    sfColor const *color = m->winner == 1 - s ? &gray : &sfWhite;
    float y = box[1] + 3 + s * 30;
    char text[16];

    if (!rank) {
        widget_text(app, m->ids[s] == TOURNEY_BYE ? "Exempt" : "-",
            (float [3]){box[0] + 40, y, 22}, &gray);
        return;
    }
    snprintf(text, sizeof(text), "%d", tour_seed(scene->tour, m->ids[s]));
    widget_text(app, text, (float [3]){box[0] + 8, y + 3, 18}, &gray);
    widget_fit(app, rank_name(rank), (float [4]){box[0] + 40, y, 22,
        box[2] - 80}, color);
    if (m->ids[1 - s] >= 0) {
        snprintf(text, sizeof(text), "%d", m->wins[s]);
        widget_text(app, text, (float [3]){box[0] + box[2] - 26, y, 22},
            color);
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
** returns 1 if it is now played (the bracket must not be read further)
*/
static int match_box(app_t *app, int index, float const *box)
{
    bracket_t *b = &app->tourscene->bracket;

    if (bracket_playable(b, index)) {
        if (widget_button(app, box, "")) {
            tour_play(app, index);
            return 1;
        }
        if (app->wg->mode == WG_DRAW)
            widget_box(app, box, 1);
    } else if (app->wg->mode == WG_DRAW)
        widget_box(app, box, 0);
    if (app->wg->mode != WG_DRAW)
        return 0;
    side(app, &b->m[index], 0, box);
    side(app, &b->m[index], 1, box);
    if (index == app->tourscene->cursor)
        cursor_frame(app, box);
    return 0;
}

/*
** lines from the two matches a match comes from to it
*/
static void links(app_t *app, int round, int match, float x)
{
    tourscene_t *scene = app->tourscene;
    bracket_t const *b = &scene->bracket;
    float top = scroll_y(&scene->list, tour_box_center(b, round - 1,
        match * 2));
    float bottom = scroll_y(&scene->list, tour_box_center(b, round - 1,
        match * 2 + 1));
    float join = x - 20;
    float from = x - 40;

    if (app->wg->mode != WG_DRAW
        || !scroll_seen(&scene->list, top, bottom - top + 2))
        return;
    widget_rect(app, (float [4]){from, top, join - from, 2}, &line_color);
    widget_rect(app, (float [4]){from, bottom, join - from, 2}, &line_color);
    widget_rect(app, (float [4]){join, top, 2, bottom - top}, &line_color);
    widget_rect(app, (float [4]){join, (top + bottom) / 2, 20, 2},
        &line_color);
}

static int round_boxes(app_t *app, int round)
{
    tourscene_t *scene = app->tourscene;
    bracket_t *b = &scene->bracket;
    float width = tour_column_w(b);
    float box[4] = {130 + round * width - scene->x_pos, 0, width - 40,
        TOUR_BOX_H};
    int nb = b->size >> (round + 1);
    int last = round == b->rounds - 1;

    if (last && b->third)
        nb = 2;
    if (box[0] + width < 120 || box[0] - 40 > 1810)
        return 0;
    for (int k = 0; k < nb; k++) {
        box[1] = scroll_y(&scene->list, tour_box_center(b, round, k))
            - TOUR_BOX_H / 2;
        if (round > 0 && k < b->size >> (round + 1))
            links(app, round, k, box[0]);
        if (last && k == 1)
            widget_text(app, "3e place", (float [3]){box[0], box[1] - 28, 20},
                &gray);
        if (scroll_seen(&scene->list, box[1], TOUR_BOX_H)
            && match_box(app, bracket_base(b, round) + k, box))
            return 1;
    }
    return 0;
}

/*
** the names of the rounds over their column; one cut on the left or on
** the right of the bracket is not written
*/
static void titles(app_t *app, tourscene_t const *scene)
{
    bracket_t const *b = &scene->bracket;
    float width = tour_column_w(b);
    float x = 0;
    char name[64];

    for (int r = 0; r < b->rounds; r++) {
        x = 130 + r * width - scene->x_pos;
        if (x < 120 || x + width - 40 > 1810)
            continue;
        bracket_round_name(b, r, 0, name);
        widget_fit(app, name, (float [4]){x, TOUR_TOP - 40, 22, width - 40},
            &gray);
    }
}

/*
** area and height of the bracket given to its scroll (before a jump to
** the cursor too)
*/
void tour_bracket_frame(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    bracket_t *b = &scene->bracket;
    float area[4] = {120, TOUR_TOP, 1690,
        CONTENT_BOTTOM + app->extra_h - TOUR_TOP};
    float content = TOUR_UNIT * b->size / 2;
    float third = tour_box_center(b, b->rounds - 1, 1) + TOUR_BOX_H;

    if (b->third && third > content)
        content = third;
    scroll_frame(&scene->list, area, content + 8);
}

void tour_bracket_rounds(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    bracket_t *b = &scene->bracket;

    titles(app, scene);
    tour_bracket_frame(app);
    scroll_bar_draw(app, &scene->list);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    for (int r = 0; r < b->rounds; r++)
        if (round_boxes(app, r))
            break;
    scroll_rows_end(app);
}
