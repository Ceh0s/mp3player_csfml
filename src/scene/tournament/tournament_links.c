/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** lines of a phase (and of the preview of a free bracket): from the
** right of a match to the side of the match that takes its winner, by a
** vertical of its own (its lane) between the columns; a line through the
** box of another match is drawn only if the long lines are shown
*/

#include "mp3player.h"

static const sfColor line_color = {120, 120, 120, 255};

static void segment(app_t *app, link_geo_t const *g, float const *ends,
    float join)
{
    float sy = scroll_y(g->list, ends[1]);
    float ey = scroll_y(g->list, ends[3]);
    float top = sy < ey ? sy : ey;
    float height = sy < ey ? ey - sy : sy - ey;

    if (!scroll_seen(g->list, top, height + 2))
        return;
    widget_rect(app, (float [4]){ends[0], sy, join - ends[0], 2},
        &line_color);
    widget_rect(app, (float [4]){join, top, 2, height + 2}, &line_color);
    widget_rect(app, (float [4]){join, ey, ends[2] - join, 2}, &line_color);
}

/*
** the line to the side k of the match i
*/
static void side_link(app_t *app, link_geo_t const *g, int i, int k)
{
    stage_t const *st = g->stage;
    tmatch_t const *m = &st->m[i];
    tmatch_t const *src = &st->m[m->from[k]];
    float ends[4] = {g->col0 + src->col * g->col_w + g->box_w, src->y,
        g->col0 + m->col * g->col_w, LINK_ENTRY(m->y, k)};

    if (stage_hidden(st, m->from[k])
        || (m->crowded[k] && !app->lib->settings.bracket_lines))
        return;
    if (ends[0] > 1810 || ends[2] < 120)
        return;
    segment(app, g, ends, ends[2] - 10 - m->lane[k] * 8);
}

void tour_links_draw(app_t *app, link_geo_t const *g)
{
    stage_t const *st = g->stage;

    if (app->wg->mode != WG_DRAW)
        return;
    for (int i = 0; i < st->nb; i++) {
        if (stage_hidden(st, i))
            continue;
        for (int k = 0; k < 2; k++)
            if (st->m[i].from[k] >= 0 && st->m[i].from[k] < st->nb)
                side_link(app, g, i, k);
    }
}
