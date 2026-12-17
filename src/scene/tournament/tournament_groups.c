/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a phase in groups: the table of each group on the left of its matches
** (place, name, matches won - lost, games won - lost), in the order of
** its tie-breakers; a line under its qualified places (the table of a
** swiss phase too)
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
** the player at the place k (0 = the first) of its table, in white
** while k < lit and it is not out; k_lit[2] : its seed in the whole phase
** (its origin is written before the phase is launched)
*/
static void row(app_t *app, tplace_t const *p, int const *k_lit,
    float const *rect)
{
    tourscene_t *scene = app->tourscene;
    rank_t const *rank = tour_rank(scene, p->id);
    sfColor const *color = &gray;
    int k = k_lit[0];
    char text[32];

    if (k < k_lit[1] && p->out != 1)
        color = &sfWhite;
    tour_find_fill(app, rank, rect);
    snprintf(text, sizeof(text), "%d", k + 1);
    widget_text(app, text, (float [3]){rect[0] + 10, rect[1] + 6, 20}, &gray);
    if (rank) {
        widget_image(app, image_get(app, rank, 1), (float [4]){rect[0] + 44,
            rect[1] + 5, 26, 26}, rank->artist != NULL);
        widget_fit(app, rank_name(rank), (float [4]){rect[0] + 76,
            rect[1] + 4, 22, rect[2] - 252}, color);
    }
    else if (tour_seed_text(&scene->origins, k_lit[2], text))
        widget_text(app, text, (float [3]){rect[0] + 44, rect[1] + 4, 22},
            &gray);
    snprintf(text, sizeof(text), "%d-%d", p->wins, p->losses);
    widget_text(app, text, (float [3]){rect[0] + rect[2] - 160, rect[1] + 4,
        22}, color);
    snprintf(text, sizeof(text), "%+d", p->games);
    widget_text(app, text, (float [3]){rect[0] + rect[2] - 90, rect[1] + 4,
        22}, color);
    if (rank && mouse_in_rect(app, rect))
        scene->hover = *rank;
}

/*
** st : the phase, or a part of it; at : first of its players in places, their number, those in white,
** the line under them (none if 0); y : its top on the screen; the lines
** out of sight are not drawn
*/
void tour_table(app_t *app, stage_t const *st, int const *at, float y)
{
    tourscene_t *scene = app->tourscene;
    float x = tour_column_x(app, 0);
    float width = 2 * tour_column_w(&scene->stage) - 40;
    float rect[4] = {x, 0, width, 36};
    int seed = 0;

    widget_box(app, (float [4]){x, y, width, 30 + at[1] * 36}, 0);
    header(app, x, y + 4, width);
    for (int k = 0; k < at[1]; k++) {
        rect[1] = y + 30 + k * 36;
        if (!scroll_seen(&scene->list, rect[1], 36))
            continue;
        seed = st->places[at[0] + k];
        row(app, &st->rank[st->places[st->nb_players + seed]],
            (int [3]){k, at[2], st == &scene->stage ? seed
            : scene->stage.places[st->first_seed + seed]}, rect);
    }
    if (at[3] > 0 && at[3] < at[1])
        widget_rect(app, (float [4]){x + 6, y + 30 + at[3] * 36,
            width - 12, 2}, &line_color);
}

static void table(app_t *app, int g, float y)
{
    stage_t const *st = &app->tourscene->stage;
    tgroup_t const *group = &st->groups[g];
    char name[32];

    group_name(g, name);
    widget_text(app, name, (float [3]){tour_column_x(app, 0), y + 4, 24},
        &sfWhite);
    tour_table(app, st, (int [4]){group->first, group->nb, st->fmt.advance,
        st->fmt.advance}, y + 40);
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
