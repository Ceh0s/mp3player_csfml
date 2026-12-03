/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** bracket of a tournament: one column per round, each match centered
** between the two it comes from and linked to them; a match ready to
** be played is framed, a click plays it
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};
static const sfColor line_color = {120, 120, 120, 255};

static float column_w(bracket_t const *b)
{
    float width = 1660.0 / b->rounds;

    return width > 320 ? 320 : width;
}

/*
** offset of the middle of the match (round, match) from the top of the
** bracket; the third place goes under the final
*/
static float center(bracket_t const *b, int round, int match)
{
    float first = (float)(match << round) + ((1 << round) - 1) / 2.0;

    if (round == b->rounds - 1 && match == 1)
        return center(b, round, 0) + TOUR_BOX_H + 56;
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
    return 0;
}

/*
** lines from the two matches a match comes from to it
*/
static void links(app_t *app, int round, int match, float x)
{
    tourscene_t *scene = app->tourscene;
    float top = scroll_y(&scene->list, center(&scene->bracket, round - 1,
        match * 2));
    float bottom = scroll_y(&scene->list, center(&scene->bracket,
        round - 1, match * 2 + 1));
    float join = x - 20;
    float from = x - 40;

    if (app->wg->mode != WG_DRAW)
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
    float width = column_w(b);
    float box[4] = {130 + round * width, 0, width - 40, TOUR_BOX_H};
    int nb = b->size >> (round + 1);
    int last = round == b->rounds - 1;

    if (last && b->third)
        nb = 2;
    for (int k = 0; k < nb; k++) {
        box[1] = scroll_y(&scene->list, center(b, round, k)) - TOUR_BOX_H / 2;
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

static void titles(app_t *app, bracket_t const *b)
{
    char name[64];

    for (int r = 0; r < b->rounds; r++) {
        bracket_round_name(b, r, 0, name);
        widget_fit(app, name, (float [4]){130 + r * column_w(b), TOUR_TOP - 40,
            22, column_w(b) - 40}, &gray);
    }
}

void tour_bracket_rounds(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    bracket_t *b = &scene->bracket;
    float area[4] = {120, TOUR_TOP, 1690,
        CONTENT_BOTTOM + app->extra_h - TOUR_TOP};
    float content = TOUR_UNIT * b->size / 2;
    float third = center(b, b->rounds - 1, 1) + TOUR_BOX_H;

    if (b->third && third > content)
        content = third;
    titles(app, b);
    scroll_frame(&scene->list, area, content + 8);
    scroll_bar_draw(app, &scene->list);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    for (int r = 0; r < b->rounds; r++)
        if (round_boxes(app, r))
            break;
    scroll_rows_end(app);
}
