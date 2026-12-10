/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the players a bracket sends to the next phase (stage_qualified.c), each
** alone in a box linked to the match that qualifies it, "-" until it is
** played; nothing to play there: only a right click (its page)
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};
static const sfColor line_color = {120, 120, 120, 255};
static const sfColor green = {90, 190, 110, 255};

/*
** 1 if a column of the upper (lower = 0) or lower bracket has such a box
*/
int tour_qualified_column(stage_t const *st, int col, int lower)
{
    int under = 0;

    for (int i = 0; i < st->nb; i++) {
        under = st->lower_y > 0 && st->m[i].y >= st->lower_y;
        if (st->m[i].out_col == col && col > 0 && under == lower)
            return 1;
    }
    return 0;
}

/*
** the line from the match m to its box; none from a match not drawn (a
** player qualified by a bye)
*/
static void link_draw(app_t *app, int index, float const *box)
{
    stage_t const *st = &app->tourscene->stage;
    tmatch_t const *m = &st->m[index];
    float x = tour_column_x(app, m->col) + box[2];

    if (stage_hidden(st, index) || (m->out_col > m->col + 1
            && !app->lib->settings.bracket_lines))
        return;
    widget_rect(app, (float [4]){x, box[1] + box[3] / 2 - 1, box[0] - x, 2},
        &line_color);
}

static void box_draw(app_t *app, tmatch_t const *m, float const *box)
{
    tourscene_t *scene = app->tourscene;
    rank_t const *rank = m->winner >= 0
        ? tour_rank(scene, m->ids[m->winner]) : NULL;

    widget_box(app, box, 0);
    widget_rect(app, (float [4]){box[0], box[1], 4, box[3]}, &green);
    if (!rank) {
        widget_text(app, "-", (float [3]){box[0] + 46, box[1] + 3, 22},
            &gray);
        return;
    }
    widget_image(app, image_get(app, rank, 1), (float [4]){box[0] + 12,
        box[1] + 4, 26, 26}, rank->artist != NULL);
    widget_fit(app, rank_name(rank), (float [4]){box[0] + 46, box[1] + 3, 22,
        box[2] - 54}, &sfWhite);
    if (mouse_in_rect(app, box))
        scene->hover = *rank;
}

/*
** links : 1 for the lines (under the boxes of the matches), 0 for the
** boxes
*/
void tour_qualified_draw(app_t *app, int links)
{
    tourscene_t *scene = app->tourscene;
    stage_t const *st = &scene->stage;
    tmatch_t const *m = NULL;
    float box[4] = {0, 0, tour_column_w(st) - 40, QUALIFIED_H};

    for (int i = 0; i < st->nb && app->wg->mode == WG_DRAW; i++) {
        m = &st->m[i];
        if (m->out_col == 0 || (m->winner >= 0
                && m->ids[m->winner] == TOURNEY_BYE))
            continue;
        box[0] = tour_column_x(app, m->out_col);
        box[1] = scroll_y(&scene->list, m->y) - QUALIFIED_H / 2;
        if (!scroll_seen(&scene->list, box[1], QUALIFIED_H))
            continue;
        if (links)
            link_draw(app, i, box);
        else
            box_draw(app, m, box);
    }
}
