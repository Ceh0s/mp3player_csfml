/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** players of a tournament, in the order of its seeds: image, name and
** where each one is; a click unfolds its stats bars (its rank in the
** ranking the players came from), in the categories of the pool, or
** those shown on the page of a song when it is "Tout confondu"; the
** switch "Tout déplier" unfolds or folds them all; the stats are read
** when a row unfolded is drawn for the first time
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

    #define ROW_H 64
    #define BAR_ROW 32

/*
** area of the list under the tabs, given its height, and its bar
*/
void tour_list_area(app_t *app, float height)
{
    tourscene_t *scene = app->tourscene;
    float area[4] = {120, TOUR_TOP, 1690,
        CONTENT_BOTTOM + app->extra_h - TOUR_TOP};

    scroll_frame(&scene->list, area, height);
    scroll_bar_draw(app, &scene->list);
}

/*
** stats shown for each player, in the order of display; returns their
** number
*/
static int stats_shown(app_t *app, int *stats)
{
    library_t *lib = app->lib;
    tournament_t const *tour = app->tourscene->tour;
    int nb = 0;
    int stat = 0;

    for (int i = 0; i < NB_STATS; i++) {
        stat = stat_at(lib, i);
        if (stat < 0 || !stat_exists(lib, stat)
            || (stat >= MAX_CATEGORIES && tour->kind == KIND_ARTIST))
            continue;
        if (tour->drawn && (stat >= MAX_CATEGORIES || stat == CAT_ALL
                || !tournament_in_pool(lib, tour, stat)))
            continue;
        if (!tour->drawn && !lib->cats[stat].shown)
            continue;
        stats[nb] = stat;
        nb++;
    }
    return nb;
}

/*
** where the player of this seed is: "Phase 2", "Qualifié d'office"...
*/
static void state_text(tourscene_t const *scene, int seed, char *buf)
{
    tfinal_t const *f = NULL;

    snprintf(buf, 64, " ");
    for (int i = 0; i < scene->tour->nb_players && !f; i++)
        if (scene->final[i].seed == seed)
            f = &scene->final[i];
    if (!f)
        return;
    if (f->phase < 0)
        snprintf(buf, 64, "Qualifié d'office");
    else if (scene->finished && f->place == 1)
        snprintf(buf, 64, "Vainqueur");
    else if (f->out == 1)
        snprintf(buf, 64, "Éliminé en phase %d", f->phase + 1);
    else if (f->out == 2)
        snprintf(buf, 64, "Qualifié en phase %d", f->phase + 1);
    else
        snprintf(buf, 64, "Phase %d", f->phase + 1);
}

/*
** the row of a player: a click folds or unfolds it
*/
static void row(app_t *app, int seed, float y)
{
    tourscene_t *scene = app->tourscene;
    rank_t const *rank = &scene->ranks[seed];
    float rect[4] = {130, y, 1640, ROW_H};
    char text[64];

    if (app->wg->mode == WG_CLICK && mouse_in_rect(app, rect)) {
        scene->unfold[seed] = !scene->unfold[seed];
        app->wg->mode = WG_IDLE;
        return;
    }
    if (mouse_in_rect(app, rect) && (rank->song || rank->artist))
        scene->hover = *rank;
    widget_icon(app, (float [4]){136, y + 14, 36, 36},
        scene->unfold[seed] ? ICON_ASC : ICON_DESC, ICON_OUTLINE);
    snprintf(text, sizeof(text), "%d", seed + 1);
    widget_text(app, text, (float [3]){190, y + 18, 22}, &gray);
    if (rank->song || rank->artist) {
        widget_image(app, image_get(app, rank, 1), (float [4]){250, y + 4,
            56, 56}, rank->artist != NULL);
        widget_rank(app, rank, (float [4]){326, y + 6, 1000, 52}, &sfWhite);
    }
    state_text(scene, seed, text);
    widget_fit(app, text, (float [4]){1400, y + 18, 22, 360}, &gray);
}

/*
** the bars of an unfolded player, its values read the first time
*/
static void bars(app_t *app, int seed, int const *stats, int const *at)
{
    tourscene_t *scene = app->tourscene;
    int *values = &scene->stat_vals[seed * NB_STATS];
    float y = 0;

    if (values[0] == -3)
        stat_values_read(app, scene->tour->board, &scene->ranks[seed],
            values);
    for (int i = 0; i < at[0]; i++) {
        y = at[1] + i * BAR_ROW;
        widget_fit(app, stat_name(app->lib, stats[i]),
            (float [4]){330, y, 20, 300}, &gray);
        stat_bar(app, scene->tour->board, stats[i], values[stats[i]],
            (float [4]){650, y + 8, 560, 12});
    }
}

/*
** the switch over the list: on unfolds every player, off folds them
*/
static int unfold_switch(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    if (!widget_switch(app, (float [4]){1500, 262, 280, 32},
            scene->unfold_all, "Tout déplier"))
        return 0;
    scene->unfold_all = !scene->unfold_all;
    memset(scene->unfold, scene->unfold_all, scene->tour->nb_players);
    return 1;
}

void tour_participants_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int stats[NB_STATS];
    int nb = stats_shown(app, stats);
    float unfolded = nb * BAR_ROW + 16;
    float top = 0;
    float y = 0;

    if (unfold_switch(app))
        return;
    for (int seed = 0; seed < scene->tour->nb_players; seed++)
        top += ROW_H + (scene->unfold[seed] ? unfolded : 0);
    tour_list_area(app, top);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    top = 0;
    for (int seed = 0; seed < scene->tour->nb_players; seed++) {
        y = scroll_y(&scene->list, top);
        if (scroll_seen(&scene->list, y, ROW_H))
            row(app, seed, y);
        if (scene->unfold[seed] && scroll_seen(&scene->list, y + ROW_H,
                unfolded))
            bars(app, seed, stats, (int [2]){nb, y + ROW_H});
        top += ROW_H + (scene->unfold[seed] ? unfolded : 0);
    }
    scroll_rows_end(app);
}
