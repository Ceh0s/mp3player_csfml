/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** players of a tournament as cards on 4 columns, in the order of their
** seeds (like Liquipedia): image, name, how the player came in ("Phase
** 1", "Qualifié d'office"), then a band with its seed and where it is;
** a click on the top of a card unfolds it on two tabs: its stats bars
** (its rank in the ranking the players came from, in the categories of
** the pool, or those shown on the page of a song when it is "Tout
** confondu"), and the artists of a song or the songs of an artist; the
** switch "Tout déplier" unfolds or folds them all; the stats are read
** when an unfolded card is drawn for the first time
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};
static const sfColor card_color = {34, 34, 38, 235};
static const sfColor band_color = {48, 48, 54, 235};
static const sfColor row_color = {42, 42, 48, 235};
static const sfColor tab_color = {72, 72, 80, 255};

    #define COLUMNS 4
    #define GAP 12
    #define CARD_W 406
    #define HEAD_H 72
    #define BAND_H 40
    #define TABS_H 48
    #define ROW_H 40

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
** the song of the row if this link is a row of the second tab of the card of rank: an
** artist of the song, or a present song of the artist
*/
static song_t *link_row(library_t *lib, rank_t const *rank,
    link_t const *link, artist_t **artist)
{
    song_t *song = NULL;

    if (rank->song) {
        if (link->song_id != rank->song->id)
            return NULL;
        *artist = artist_by_id(lib, link->artist_id);
        return *artist ? rank->song : NULL;
    }
    song = song_by_id(lib, link->song_id);
    if (!rank->artist || link->artist_id != rank->artist->id || !song
        || !song->present || song->merged_into)
        return NULL;
    return song;
}

/*
** number of rows of the second tab of a card, counted once
*/
static int list_count(app_t *app, int seed)
{
    tourscene_t *scene = app->tourscene;
    artist_t *artist = NULL;
    int nb = 0;

    if (scene->list_count[seed] >= 0)
        return scene->list_count[seed];
    for (link_t *link = app->lib->links; link; link = link->next)
        nb += link_row(app->lib, &scene->ranks[seed], link, &artist) != NULL;
    scene->list_count[seed] = nb;
    return nb;
}

static float card_height(app_t *app, int seed, int nb_stats)
{
    tourscene_t *scene = app->tourscene;
    int rows = nb_stats;

    if (!scene->unfold[seed])
        return HEAD_H + BAND_H;
    if (scene->card_tab[seed])
        rows = list_count(app, seed);
    if (rows < 1)
        rows = 1;
    return HEAD_H + BAND_H + TABS_H + rows * ROW_H + 8;
}

/*
** how the player came in: in the first phase, or later as qualified
** without playing before ("Qualifié d'office", also while it waits)
*/
static char const *entry_text(tournament_t const *tour, int seed)
{
    if (tour->nb_phases > 0 && phase_has(&tour->phases[0],
            tour->players[seed]))
        return "Phase 1";
    return "Qualifié d'office";
}

/*
** seed and where the player is: "Tête de série 3 · Phase 2"
*/
static void band_text(tourscene_t const *scene, tfinal_t const *f, char *buf)
{
    int seed = f->seed + 1;

    if (f->phase < 0)
        snprintf(buf, 96, "Tête de série %d", seed);
    else if (scene->finished && f->place == 1)
        snprintf(buf, 96, "Tête de série %d · Vainqueur", seed);
    else if (f->out == 1)
        snprintf(buf, 96, "Tête de série %d · Éliminé en phase %d", seed,
            f->phase + 1);
    else if (f->out == 2)
        snprintf(buf, 96, "Tête de série %d · Qualifié en phase %d", seed,
            f->phase + 1);
    else
        snprintf(buf, 96, "Tête de série %d · Phase %d", seed, f->phase + 1);
}

/*
** top of a card: image, name, entry, arrow; a click folds or unfolds it
*/
static void head(app_t *app, int seed, float const *at)
{
    tourscene_t *scene = app->tourscene;
    rank_t const *rank = &scene->ranks[seed];
    char const *text = entry_text(scene->tour, seed);
    float width = 0;

    width = widget_text_width(app, text, 16) + 20;
    if (rank->song || rank->artist) {
        widget_image(app, image_get(app, rank, 1), (float [4]){at[0] + 10,
            at[1] + 10, 52, 52}, rank->artist != NULL);
        widget_rank(app, rank, (float [4]){at[0] + 74, at[1] + 10,
            CARD_W - 130 - width, 52}, &sfWhite);
    }
    widget_rect(app, (float [4]){at[0] + CARD_W - 52 - width, at[1] + 22,
        width, 28}, &band_color);
    widget_text(app, text, (float [3]){at[0] + CARD_W - 42 - width,
        at[1] + 26, 16}, &sfWhite);
    widget_icon(app, (float [4]){at[0] + CARD_W - 40, at[1] + 22, 28, 28},
        scene->unfold[seed] ? ICON_ASC : ICON_DESC, ICON_OUTLINE);
}

/*
** the two tabs of an unfolded card; returns 1 when one is clicked
*/
static int tabs(app_t *app, int seed, float x, float y)
{
    tourscene_t *scene = app->tourscene;
    char const *names[2] = {"Stats",
        scene->ranks[seed].song ? "Artistes" : "Titres"};
    float half = (CARD_W - 16) / 2;
    float rect[4] = {0, y + 4, half, 36};

    for (int i = 0; i < 2; i++) {
        rect[0] = x + 8 + i * half;
        if (app->wg->mode == WG_CLICK && mouse_in_rect(app, rect)) {
            scene->card_tab[seed] = i;
            app->wg->mode = WG_IDLE;
            return 1;
        }
        if (scene->card_tab[seed] == i)
            widget_rect(app, rect, &tab_color);
        widget_text(app, names[i], (float [3]){rect[0] + half / 2
            - widget_text_width(app, names[i], 18) / 2, y + 12, 18},
            &sfWhite);
    }
    return 0;
}

/*
** the stats bars of an unfolded card, its values read the first time
*/
static void stat_rows(app_t *app, int seed, int const *stats, float const *at)
{
    tourscene_t *scene = app->tourscene;
    int *values = &scene->stat_vals[seed * NB_STATS];
    float y = 0;

    if (values[0] == -3)
        stat_values_read(app, scene->tour->board, &scene->ranks[seed],
            values);
    for (int i = 0; i < at[2]; i++) {
        y = at[1] + i * ROW_H;
        if (i % 2 == 0)
            widget_rect(app, (float [4]){at[0], y, CARD_W, ROW_H},
                &row_color);
        widget_fit(app, stat_name(app->lib, stats[i]),
            (float [4]){at[0] + 14, y + 10, 18, 150}, &gray);
        stat_bar(app, scene->tour->board, stats[i], values[stats[i]],
            (float [4]){at[0] + 176, y + 14, CARD_W - 246, 12});
    }
}

/*
** the artists of a song (and their role), or the songs of an artist
*/
static void list_rows(app_t *app, int seed, float x, float y)
{
    rank_t const *rank = &app->tourscene->ranks[seed];
    char const *roles[NB_ROLES] = {"", "featuring", "remix"};
    artist_t *artist = NULL;
    song_t *song = NULL;
    int i = 0;

    for (link_t *link = app->lib->links; link; link = link->next) {
        song = link_row(app->lib, rank, link, &artist);
        if (!song)
            continue;
        if (i % 2 == 0)
            widget_rect(app, (float [4]){x, y, CARD_W, ROW_H}, &row_color);
        widget_fit(app, rank->song ? artist->name : song_title(song),
            (float [4]){x + 14, y + 8, 20, CARD_W - (rank->song ? 130 : 28)},
            &sfWhite);
        if (rank->song && link->role > 0 && link->role < NB_ROLES)
            widget_text(app, roles[link->role], (float [3]){x + CARD_W - 104,
                y + 11, 16}, &gray);
        y += ROW_H;
        i++;
    }
    if (i == 0)
        widget_text(app, "-", (float [3]){x + 14, y + 8, 20}, &gray);
}

/*
** a card from its top left corner; returns 1 if it was clicked
*/
static int card(app_t *app, tfinal_t const *f, int const *stats, float *at)
{
    tourscene_t *scene = app->tourscene;
    int seed = f->seed;
    float h = card_height(app, seed, at[2]);
    float y = at[1] + HEAD_H + BAND_H;
    char text[96];

    if (mouse_in_rect(app, (float [4]){at[0], at[1], CARD_W, h})
        && (scene->ranks[seed].song || scene->ranks[seed].artist))
        scene->hover = scene->ranks[seed];
    if (app->wg->mode == WG_CLICK
        && mouse_in_rect(app, (float [4]){at[0], at[1], CARD_W, HEAD_H})) {
        scene->unfold[seed] = !scene->unfold[seed];
        app->wg->mode = WG_IDLE;
        return 1;
    }
    widget_rect(app, (float [4]){at[0], at[1], CARD_W, h}, &card_color);
    head(app, seed, at);
    widget_rect(app, (float [4]){at[0] + 8, at[1] + HEAD_H, CARD_W - 16,
        BAND_H - 4}, &band_color);
    band_text(scene, f, text);
    widget_fit(app, text, (float [4]){at[0] + 18, at[1] + HEAD_H + 8, 18,
        CARD_W - 36}, &sfWhite);
    if (!scene->unfold[seed])
        return 0;
    if (tabs(app, seed, at[0], y))
        return 1;
    if (scene->card_tab[seed])
        list_rows(app, seed, at[0], y + TABS_H);
    else
        stat_rows(app, seed, stats, (float [3]){at[0], y + TABS_H, at[2]});
    return 0;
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

/*
** height of the row of cards starting at seed first
*/
static float row_height(app_t *app, int first, int nb_stats)
{
    int nb = app->tourscene->tour->nb_players;
    float h = 0;
    float card = 0;

    for (int seed = first; seed < first + COLUMNS && seed < nb; seed++) {
        card = card_height(app, seed, nb_stats);
        h = card > h ? card : h;
    }
    return h;
}

/*
** the final standing of each seed, to find it without a search
*/
static void final_of_seeds(tourscene_t const *scene, int *of_seed)
{
    for (int i = 0; i < scene->tour->nb_players; i++)
        of_seed[scene->final[i].seed] = i;
}

/*
** the cards of the row starting at seed first; returns 1 if one was
** clicked; at = {y of the row, number of stats}
*/
static int draw_row(app_t *app, int first, int const *of_seed,
    int const *stats, float const *at)
{
    tourscene_t *scene = app->tourscene;
    int nb = scene->tour->nb_players;
    float corner[3] = {0, at[0], at[1]};

    for (int seed = first; seed < first + COLUMNS && seed < nb; seed++) {
        corner[0] = 130 + (seed - first) * (CARD_W + GAP);
        if (card(app, &scene->final[of_seed[seed]], stats, corner))
            return 1;
    }
    return 0;
}

void tour_participants_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int nb = scene->tour->nb_players;
    int stats[NB_STATS];
    int nb_stats = stats_shown(app, stats);
    int *of_seed = malloc((nb + 1) * sizeof(int));
    float total = 0;
    float h = 0;
    float y = 0;

    if (!of_seed || unfold_switch(app)) {
        free(of_seed);
        return;
    }
    final_of_seeds(scene, of_seed);
    for (int first = 0; first < nb; first += COLUMNS)
        total += row_height(app, first, nb_stats) + GAP;
    tour_list_area(app, total);
    if (scroll_rows_begin(app, &scene->list)) {
        total = 0;
        for (int first = 0; first < nb; first += COLUMNS) {
            h = row_height(app, first, nb_stats);
            y = scroll_y(&scene->list, total);
            if (scroll_seen(&scene->list, y, h) && draw_row(app, first,
                    of_seed, stats, (float [2]){y, nb_stats}))
                break;
            total += h + GAP;
        }
        scroll_rows_end(app);
    }
    free(of_seed);
}
