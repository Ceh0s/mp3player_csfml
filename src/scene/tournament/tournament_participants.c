/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** players of a tournament as cards on 4 columns (like Liquipedia), in
** sections by the phase where they came in ("En attente" : in none yet),
** each in the order of the seeds: image, name, then a band saying how
** the player got in ("Invité"); a click on the top of a card unfolds it
** on two tabs: its stats bars (its rank in the ranking of the arena,
** chosen over the list as on the page of a song, in the categories of the pool, or those shown on the page of a
** song when it is "Tout confondu"), and the artists of a song or the
** songs of an artist; the switch "Tout déplier" unfolds or folds them
** all; the stats are read when an unfolded card is drawn for the first
** time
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
    #define TITLE_H 48

/*
** the cards in their sections: order = seeds, section after section,
** start[k] = first index of the section k in order (the phase k, the
** last one : those waiting), start[nb_sections] = all of them
*/
typedef struct cards_s {
    int *order;
    int *start;
    int nb_sections;
    int const *stats;
    int nb_stats;
} cards_t;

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
** top of a card: image, name, arrow; a click folds or unfolds it
*/
static void head(app_t *app, int seed, float const *at)
{
    tourscene_t *scene = app->tourscene;
    rank_t const *rank = &scene->ranks[seed];

    if (rank->song || rank->artist) {
        widget_image(app, image_get(app, rank, 1), (float [4]){at[0] + 10,
            at[1] + 10, 52, 52}, rank->artist != NULL);
        widget_rank(app, rank, (float [4]){at[0] + 74, at[1] + 10,
            CARD_W - 126, 52}, &sfWhite);
    }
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
** "VRS - name of its region", or how it got in
*/
static void entry_text(app_t *app, int seed, char *text)
{
    tournament_t const *tour = app->tourscene->tour;
    board_t *region = NULL;

    if (tour->entry[seed] == ENTRY_VRS && tour->region[seed] != REGION_NONE)
        region = board_by_id(app->lib, tour->region[seed]);
    if (region)
        snprintf(text, NAME_LEN + 16, "%s  -  %s",
            entry_name(tour->entry[seed]), region->name);
    else
        snprintf(text, NAME_LEN + 16, "%s", entry_name(tour->entry[seed]));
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
        stat_values_read(app, app->arena.board, &scene->ranks[seed], values);
    for (int i = 0; i < at[2]; i++) {
        y = at[1] + i * ROW_H;
        if (i % 2 == 0)
            widget_rect(app, (float [4]){at[0], y, CARD_W, ROW_H},
                &row_color);
        widget_fit(app, stat_name(app->lib, stats[i]),
            (float [4]){at[0] + 14, y + 10, 18, 150}, &gray);
        stat_bar(app, app->arena.board, stats[i], values[stats[i]],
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
static int card(app_t *app, int seed, cards_t const *cards, float *at)
{
    tourscene_t *scene = app->tourscene;
    float h = card_height(app, seed, cards->nb_stats);
    char band[NAME_LEN + 16];
    float y = at[1] + HEAD_H + BAND_H;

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
    tour_find_fill(app, &scene->ranks[seed], (float [4]){at[0], at[1],
        CARD_W, HEAD_H});
    tour_find_frame(app, seed, (float [4]){at[0], at[1], CARD_W, h});
    head(app, seed, at);
    widget_rect(app, (float [4]){at[0] + 8, at[1] + HEAD_H, CARD_W - 16,
        BAND_H - 4}, &band_color);
    entry_text(app, seed, band);
    widget_fit(app, band, (float [4]){at[0] + 18, at[1] + HEAD_H + 8, 18,
        CARD_W - 36}, &sfWhite);
    if (!scene->unfold[seed])
        return 0;
    if (tabs(app, seed, at[0], y))
        return 1;
    if (scene->card_tab[seed])
        list_rows(app, seed, at[0], y + TABS_H);
    else
        stat_rows(app, seed, cards->stats, (float [3]){at[0], y + TABS_H,
            cards->nb_stats});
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
** the ranking the stats are read in: every value is read again
*/
static void stats_board(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    if (!board_picker(app, 130, 262, (float [2]){22, 620}))
        return;
    for (int i = 0; i < scene->tour->nb_players * NB_STATS; i++)
        scene->stat_vals[i] = -3;
}

/*
** the seeds sorted by the phase where they came in (counting sort, the
** order of the seeds kept in each section); returns 84 on failure
*/
static int sections(tournament_t const *tour, cards_t *cards)
{
    int nb = tour->nb_players;
    int *where = malloc((nb + 1) * sizeof(int));
    int *next = NULL;

    cards->nb_sections = tour->nb_phases + 1;
    cards->order = malloc((nb + 1) * sizeof(int));
    cards->start = calloc(cards->nb_sections + 1, sizeof(int));
    next = calloc(cards->nb_sections + 1, sizeof(int));
    if (!where || !cards->order || !cards->start || !next
        || tournament_phases_of(tour, where, 1) == 84) {
        free(where);
        free(next);
        return 84;
    }
    for (int i = 0; i < nb; i++) {
        where[i] = where[i] < 0 ? tour->nb_phases : where[i];
        cards->start[where[i] + 1]++;
    }
    for (int k = 0; k < cards->nb_sections; k++) {
        cards->start[k + 1] += cards->start[k];
        next[k] = cards->start[k];
    }
    for (int i = 0; i < nb; i++) {
        cards->order[next[where[i]]] = i;
        next[where[i]]++;
    }
    free(where);
    free(next);
    return 0;
}

/*
** height of the row of cards order[first] to order[end - 1] (at most
** COLUMNS of them)
*/
static float row_height(app_t *app, cards_t const *cards, int first, int end)
{
    float h = 0;
    float card = 0;

    for (int i = first; i < first + COLUMNS && i < end; i++) {
        card = card_height(app, cards->order[i], cards->nb_stats);
        h = card > h ? card : h;
    }
    return h;
}

/*
** the title of the section k: its phase and its format, or "En attente"
*/
static void title(app_t *app, int k, float y)
{
    tournament_t const *tour = app->tourscene->tour;
    char text[TOURNEY_NAME + 32];
    char label[TOURNEY_NAME];

    if (k < tour->nb_phases)
        snprintf(text, sizeof(text), "Phase %d : %s", k + 1,
            format_label(app->lib, &tour->phases[k].fmt, label));
    else
        snprintf(text, sizeof(text), "En attente");
    widget_fit(app, text, (float [4]){130, y + 8, 26, 1640}, &sfWhite);
}

/*
** the cards of a row; returns 1 if one was clicked
*/
static int draw_row(app_t *app, cards_t const *cards, int const *range,
    float y)
{
    float corner[2] = {0, y};

    for (int i = range[0]; i < range[0] + COLUMNS && i < range[1]; i++) {
        corner[0] = 130 + (i - range[0]) * (CARD_W + GAP);
        if (card(app, cards->order[i], cards, corner))
            return 1;
    }
    return 0;
}

/*
** the sections from the top: their height when draw is 0, else they are
** drawn (-1 if a card was clicked)
*/
static float walk(app_t *app, cards_t const *cards, int draw)
{
    scroll_t *list = &app->tourscene->list;
    float total = 0;
    float h = 0;
    int end = 0;

    for (int k = 0; k < cards->nb_sections; k++) {
        end = cards->start[k + 1];
        if (cards->start[k] == end)
            continue;
        if (draw && scroll_seen(list, scroll_y(list, total), TITLE_H))
            title(app, k, scroll_y(list, total));
        total += TITLE_H;
        for (int i = cards->start[k]; i < end; i += COLUMNS) {
            h = row_height(app, cards, i, end);
            for (int c = i; !draw && c < i + COLUMNS && c < end; c++)
                tour_find_add(app, &app->tourscene->ranks[cards->order[c]],
                    (float [2]){total, h}, cards->order[c]);
            if (draw && scroll_seen(list, scroll_y(list, total), h)
                && draw_row(app, cards, (int [2]){i, end},
                    scroll_y(list, total)))
                return -1;
            total += h + GAP;
        }
    }
    return total;
}

void tour_participants_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int stats[NB_STATS];
    cards_t cards = {NULL, NULL, 0, stats, 0};

    cards.nb_stats = stats_shown(app, stats);
    stats_board(app);
    if (!unfold_switch(app) && sections(scene->tour, &cards) == 0) {
        tour_list_area(app, walk(app, &cards, 0));
        if (scroll_rows_begin(app, &scene->list)) {
            walk(app, &cards, 1);
            scroll_rows_end(app);
        }
    }
    free(cards.order);
    free(cards.start);
}
