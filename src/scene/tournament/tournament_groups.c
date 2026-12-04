/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a phase in groups: the table of each group on the left of its matches
** (place, name, matches won - lost, games won - lost), in the order of
** its tie-breakers; a line under its qualified places
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};
static const sfColor line_color = {120, 120, 120, 255};

static void header(app_t *app, float x, float y, float width)
{
    widget_text(app, "V-D", (float [3]){x + width - 160, y, 20}, &gray);
    widget_text(app, "Manches", (float [3]){x + width - 90, y, 20}, &gray);
}

/*
** the player at the place k (0 = the first) of its group
*/
static void row(app_t *app, tplace_t const *p, int k, float const *rect)
{
    tourscene_t *scene = app->tourscene;
    stage_t const *st = &scene->stage;
    rank_t const *rank = tour_rank(scene, p->id);
    sfColor const *color = k < st->fmt.advance ? &sfWhite : &gray;
    char text[32];

    snprintf(text, sizeof(text), "%d", k + 1);
    widget_text(app, text, (float [3]){rect[0] + 10, rect[1] + 6, 20}, &gray);
    if (rank)
        widget_fit(app, rank_name(rank), (float [4]){rect[0] + 44, rect[1] + 4,
            22, rect[2] - 220}, color);
    snprintf(text, sizeof(text), "%d-%d", p->wins, p->losses);
    widget_text(app, text, (float [3]){rect[0] + rect[2] - 160, rect[1] + 4,
        22}, color);
    snprintf(text, sizeof(text), "%+d", p->games);
    widget_text(app, text, (float [3]){rect[0] + rect[2] - 90, rect[1] + 4,
        22}, color);
    if (rank && mouse_in_rect(app, rect))
        scene->hover = *rank;
}

static void table(app_t *app, int g, float y)
{
    stage_t const *st = &app->tourscene->stage;
    tgroup_t const *group = &st->groups[g];
    float x = tour_column_x(app, 0);
    float width = 2 * tour_column_w(st) - 40;
    float rect[4] = {x, 0, width, 36};
    char name[32];
    int seed = 0;

    group_name(g, name);
    widget_text(app, name, (float [3]){x, y + 4, 24}, &sfWhite);
    widget_box(app, (float [4]){x, y + 40, width, 30 + group->nb * 36}, 0);
    header(app, x, y + 44, width);
    for (int k = 0; k < group->nb; k++) {
        seed = st->places[group->first + k];
        rect[1] = y + 70 + k * 36;
        row(app, &st->rank[st->places[st->nb_players + seed]], k, rect);
    }
    if (st->fmt.advance < group->nb)
        widget_rect(app, (float [4]){x + 6, y + 70 + st->fmt.advance * 36,
            width - 12, 2}, &line_color);
}

void tour_groups_draw(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    stage_t const *st = &scene->stage;
    float y = 0;

    if (st->fmt.type != FMT_GROUPS || app->wg->mode != WG_DRAW)
        return;
    for (int g = 0; g < st->nb_groups; g++) {
        y = scroll_y(&scene->list, st->groups[g].top);
        if (scroll_seen(&scene->list, y, st->groups[g].height))
            table(app, g, y);
    }
}
