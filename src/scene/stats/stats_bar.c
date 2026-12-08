/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** choices of the statistics screen (called to draw them and to handle
** a click): songs or artists, playlist, Elo column, order, then the
** period (two dates) and the search
*/

#include "mp3player.h"

/*
** the artists are sorted by the length of their songs first, the songs
** by time listened
*/
static void switch_view(stats_opt_t *opt)
{
    opt->artists = !opt->artists;
    if (opt->artists) {
        opt->sort = STAT_SORT_LENGTH;
        opt->ascending = 0;
    } else if (opt->sort == STAT_SORT_LENGTH
        || opt->sort == STAT_SORT_SONGS) {
        opt->sort = STAT_SORT_TIME;
    }
}

/*
** the playlist after (step = 1) or before (-1) the one shown, 0 being
** "Général" (every present song)
*/
static void next_scope(app_t *app, int step)
{
    int ids[65] = {0};
    int count = 1;
    int at = 0;

    for (playlist_t *pl = app->lib->playlists; pl && count < 65;
        pl = pl->next) {
        at = pl->id == app->stats_opt.playlist_id ? count : at;
        ids[count] = pl->id;
        count++;
    }
    app->stats_opt.playlist_id = ids[(at + step + count) % count];
    app->stats->dirty = 1;
}

/*
** "Général", then the playlists
*/
static playlist_t *scope_at(library_t const *lib, int index)
{
    playlist_t *pl = lib->playlists;

    for (int i = 1; pl && i < index; i++)
        pl = pl->next;
    return index == 0 ? NULL : pl;
}

static void scope_name(app_t *app, int index, char *buf)
{
    playlist_t const *pl = scope_at(app->lib, index);

    snprintf(buf, PICK_NAME, "%s", pl ? pl->name : "Général");
}

static void scope_pick(app_t *app, float y, char const *shown)
{
    pick_t pick = {1, 0, &scope_name};
    playlist_t const *pl = NULL;
    int chosen = 0;

    for (pl = app->lib->playlists; pl && pick.nb < 65; pl = pl->next) {
        if (pl->id == app->stats_opt.playlist_id)
            pick.current = pick.nb;
        pick.nb++;
    }
    chosen = widget_pick_list(app, (float [4]){430, y, 334, 52}, shown,
        &pick);
    if (chosen < 0)
        return;
    pl = scope_at(app->lib, chosen);
    app->stats_opt.playlist_id = pl ? pl->id : 0;
    app->stats->dirty = 1;
}

static void scope(app_t *app, float y)
{
    playlist_t *pl = playlist_by_id(app->lib, app->stats_opt.playlist_id);
    char name[64];

    if (widget_button(app, (float [4]){370, y, 52, 52}, "<"))
        next_scope(app, -1);
    utf8_cut(name, pl ? pl->name : "Général", 22);
    scope_pick(app, y, name);
    if (widget_button(app, (float [4]){770, y, 52, 52}, ">"))
        next_scope(app, 1);
}

static void elo_button(app_t *app, float y)
{
    stats_opt_t *opt = &app->stats_opt;
    float rect[4] = {840, y, 330, 52};
    char label[64];

    snprintf(label, sizeof(label), "Elo : %s", opt->elo == 0 ? "aucun"
        : category_name(app->lib, opt->elo - 1));
    widget_help(app, rect, "Elo du classement Général");
    if (!widget_button(app, rect, label))
        return;
    if (opt->elo == CAT_TOTAL + 1)
        opt->elo = 0;
    else if (opt->elo == app->lib->nb_cats)
        opt->elo = CAT_TOTAL + 1;
    else
        opt->elo++;
    app->stats->dirty = 1;
}

static void sort_buttons(app_t *app, float y)
{
    char const *sorts[NB_STAT_SORTS] = {"Tri : temps d'écoute",
        "Tri : écoutes", "Tri : skips", "Tri : Elo", "Tri : nom",
        "Tri : durée", "Tri : titres"};
    stats_opt_t *opt = &app->stats_opt;

    if (widget_button(app, (float [4]){1190, y, 330, 52}, sorts[opt->sort])) {
        opt->sort = (opt->sort + 1) % NB_STAT_SORTS;
        if (opt->sort == STAT_SORT_ELO && opt->elo == 0)
            opt->sort++;
        if (opt->sort == STAT_SORT_SONGS && !opt->artists)
            opt->sort = STAT_SORT_TIME;
        app->stats->dirty = 1;
    }
    if (widget_icon_tip(app, (float [4]){1540, y, 52, 52}, opt->ascending
            ? ICON_ASC : ICON_DESC, opt->ascending ? "Croissant"
            : "Décroissant")) {
        opt->ascending = !opt->ascending;
        app->stats->dirty = 1;
    }
}

void stats_bar(app_t *app)
{
    stats_opt_t *opt = &app->stats_opt;
    float y = 180;

    widget_text(app, "Statistiques d'écoute", (float [3]){130, 115, 40},
        &sfWhite);
    if (widget_button(app, (float [4]){130, y, 220, 52}, opt->artists
            ? "Artistes" : "Titres")) {
        switch_view(opt);
        app->stats->dirty = 1;
    }
    scope(app, y);
    elo_button(app, y);
    sort_buttons(app, y);
}
