/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** "Classement VRS" (vrs.c): the songs or the artists by their VRS
** points, in a region (a ranking or a playlist: its members only, their
** places counted between them) or all of them ("Général"); the three
** factors in percent (100 % = the VRS_NORM-th player), what each column
** counts written under its name; or the mixed ranking (vrs_mixed.c: part of the
** VRS, Elo in a category of the region); or the historical ranking
** (every tournament in full) or the peak ranking (vrs_peak.c: the best
** points, lead or sum of both reached, and the best place); or the
** statistics of the players (tournament_records.c); right click : the page of the
** song or artist
*/

#include <math.h>
#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

    #define ROW_H 64

/*
** the VRS of a kind, built again (also used by the final standings)
*/
int tour_vrs_load(app_t *app, elo_kind_t kind)
{
    tourscene_t *scene = app->tourscene;

    free(scene->vrs);
    scene->nb_vrs = vrs_build(app->lib, kind, &scene->vrs);
    scene->vrs_kind = kind;
    if (scene->nb_vrs < 0) {
        scene->nb_vrs = 0;
        return 84;
    }
    return 0;
}

/*
** the mixed scores of the players, Elo in the category of the arena in
** this ranking; the VRS is then sorted by them
*/
void tour_vrs_mix(app_t *app, int board)
{
    tourscene_t *scene = app->tourscene;
    arena_t arena = {scene->vrs_kind, board, app->arena.category};

    vrs_mix(app->lib, &arena, app->lib->settings.mix_weight, scene->vrs,
        scene->nb_vrs);
    vrs_sort_mixed(scene->vrs, scene->nb_vrs);
}

/*
** "1 234": the points of a player, "-" if it is not in the VRS
*/
void vrs_points_text(vrs_t const *vrs, int nb, int id, char *buf,
    size_t size)
{
    vrs_t const *found = vrs_find(vrs, nb, id);

    if (found)
        snprintf(buf, size, "%ld", lround(found->points));
    else
        snprintf(buf, size, "-");
}

static int by_int(void const *a, void const *b)
{
    return (*(int const *)a > *(int const *)b)
        - (*(int const *)a < *(int const *)b);
}

/*
** the mixed ranking is shown (only with the VRS of today)
*/
static int shows_mixed(app_t *app)
{
    return app->lib->settings.vrs_mixed
        && app->tourscene->vrs_view == VRS_NOW;
}

/*
** the VRS of the view chosen
*/
static void view_load(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    vrs_span_t all = {0, 1};

    tour_records_free(scene);
    if (scene->vrs_view == VRS_STATS) {
        tour_records_load(app);
        return;
    }
    if (scene->vrs_view == VRS_NOW) {
        tour_vrs_load(app, scene->vrs_kind);
        if (app->lib->settings.vrs_mixed)
            tour_vrs_mix(app, scene->vrs_board);
        return;
    }
    free(scene->vrs);
    if (scene->vrs_view == VRS_PEAK)
        scene->nb_vrs = vrs_peak(app->lib, scene->vrs_kind, scene->peak_by,
            &scene->vrs);
    else
        scene->nb_vrs = vrs_build_span(app->lib, scene->vrs_kind, &all,
            &scene->vrs);
    if (scene->nb_vrs < 0)
        scene->nb_vrs = 0;
}

/*
** members : ids of the region sorted (NULL : all of them)
*/
static void keep_rows(tourscene_t *scene, int const *members, int nb)
{
    scene->nb_vrs_rows = 0;
    for (int i = 0; i < scene->nb_vrs; i++)
        if (!members || bsearch(&scene->vrs[i].id, members, nb,
            sizeof(int), &by_int)) {
            scene->vrs_rows[scene->nb_vrs_rows] = i;
            scene->nb_vrs_rows++;
        }
}

/*
** ids of the songs or artists of a ranking, sorted (to free); NULL for the
** general one (all of them) or if the memory is missing
*/
int *tour_region_members(app_t *app, elo_kind_t kind, int board, int *nb)
{
    arena_t arena = {kind, board, CAT_ALL};
    pool_t pool = {NULL, 0};
    int *members = NULL;

    *nb = 0;
    if (board == BOARD_GENERAL)
        return NULL;
    pool_build(app->lib, &arena, &pool);
    members = malloc((pool.nb + 1) * sizeof(int));
    for (int i = 0; members && i < pool.nb; i++)
        members[i] = rank_id(&pool.items[i]);
    if (members)
        qsort(members, pool.nb, sizeof(int), &by_int);
    *nb = pool.nb;
    free(pool.items);
    return members;
}

/*
** the rows of the region chosen, by their points or their mixed scores
*/
static void region_rows(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int *members = NULL;
    int nb = 0;

    if (scene->vrs_view == VRS_STATS) {
        scroll_jump(&scene->list, 0);
        tour_records_build(app);
        return;
    }
    free(scene->vrs_rows);
    scene->vrs_rows = malloc((scene->nb_vrs + 1) * sizeof(int));
    scene->nb_vrs_rows = 0;
    scroll_jump(&scene->list, 0);
    if (!scene->vrs_rows)
        return;
    if (scene->vrs_board == BOARD_GENERAL) {
        keep_rows(scene, NULL, 0);
        return;
    }
    members = tour_region_members(app, scene->vrs_kind, scene->vrs_board,
        &nb);
    if (members)
        keep_rows(scene, members, nb);
    free(members);
}

void tour_vrs_open(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    scene->mode = TOUR_VRS;
    scene->vrs_board = BOARD_GENERAL;
    scene->vrs_kind = app->arena.kind;
    scene->vrs_view = VRS_NOW;
    view_load(app);
    region_rows(app);
}

/*
** shown again as it was left (tournament_keep.c)
*/
void tour_vrs_restore(app_t *app, vrs_keep_t const *keep)
{
    tourscene_t *scene = app->tourscene;

    scene->mode = TOUR_VRS;
    scene->vrs_kind = keep->kind;
    scene->vrs_board = board_by_id(app->lib, keep->board) ? keep->board
        : BOARD_GENERAL;
    scene->vrs_view = keep->view;
    scene->peak_by = keep->peak_by;
    view_load(app);
    region_rows(app);
    scroll_jump(&scene->list, keep->scroll);
}

/*
** the mixed ranking: part of the VRS (by 10 %), category of the Elo (the
** one of the arena, TOTAL too); returns 1 if one changed
*/
static int mix_row(app_t *app)
{
    settings_t *set = &app->lib->settings;
    int *cat = &app->arena.category;
    int old[2] = {set->mix_weight, *cat};
    int typed = 0;

    if (widget_button(app, (float [4]){450, 110, 48, 52}, "-")
        && set->mix_weight > 0)
        set->mix_weight -= 10;
    widget_text(app, "VRS", (float [3]){508, 120, 24}, &sfWhite);
    typed = widget_pick_number(app, (float [4]){556, 110, 56, 52},
        set->mix_weight, 0, 100);
    if (typed >= 0)
        set->mix_weight = typed;
    widget_text(app, "%", (float [3]){614, 120, 24}, &sfWhite);
    if (widget_button(app, (float [4]){644, 110, 48, 52}, "+")
        && set->mix_weight < 100)
        set->mix_weight += 10;
    if (widget_button(app, (float [4]){706, 110, 52, 52}, "<"))
        *cat = tour_next_category(app->lib, *cat, -1);
    *cat = tour_category_pick(app, (float [4]){762, 110, 330, 52}, *cat);
    if (widget_button(app, (float [4]){1098, 110, 52, 52}, ">"))
        *cat = tour_next_category(app->lib, *cat, 1);
    if (old[0] == set->mix_weight && old[1] == *cat)
        return 0;
    db_save_settings(app->lib);
    return 1;
}

/*
** what the peak ranking is of; returns 1 if it changed
*/
static int peak_row(app_t *app)
{
    static char const *const names[] = {"Combiné", "Points", "Avance"};
    peak_by_t *by = &app->tourscene->peak_by;
    peak_by_t old = *by;

    for (int i = 0; i < 3; i++)
        if (tour_choice(app, (float [4]){640 + i * 170, 110, 160, 52},
                names[i], (int)old == i))
            *by = i;
    return *by != old;
}

/*
** "VRS" or "Mixte" (kept: it also chooses how the tournaments from the
** VRS invite and seed), "Historique", "Peak", "Stats"; returns 1 if it changed
*/
static int mode_row(app_t *app)
{
    settings_t *set = &app->lib->settings;
    int *view = &app->tourscene->vrs_view;
    int old[2] = {set->vrs_mixed, *view};

    if (tour_choice(app, (float [4]){1170, 110, 100, 52}, "VRS",
            *view == VRS_NOW && !set->vrs_mixed)) {
        set->vrs_mixed = 0;
        *view = VRS_NOW;
    }
    if (tour_choice(app, (float [4]){1280, 110, 110, 52}, "Mixte",
            *view == VRS_NOW && set->vrs_mixed)) {
        set->vrs_mixed = 1;
        *view = VRS_NOW;
    }
    if (tour_choice(app, (float [4]){1400, 110, 160, 52}, "Historique",
            *view == VRS_HISTORY))
        *view = VRS_HISTORY;
    if (tour_choice(app, (float [4]){1570, 110, 100, 52}, "Peak",
            *view == VRS_PEAK))
        *view = VRS_PEAK;
    if (tour_choice(app, (float [4]){1680, 110, 110, 52}, "Stats",
            *view == VRS_STATS))
        *view = VRS_STATS;
    if (old[0] != set->vrs_mixed)
        db_save_settings(app->lib);
    return old[0] != set->vrs_mixed || old[1] != *view;
}

/*
** the playlist at index (0 = none, then the playlists in their order)
*/
static playlist_t *reserve_at(library_t *lib, int index)
{
    playlist_t *list = lib->playlists;

    for (int i = 1; list && i < index; i++)
        list = list->next;
    return index > 0 ? list : NULL;
}

static void reserve_name(app_t *app, int index, char *buf)
{
    playlist_t const *list = reserve_at(app->lib, index);

    snprintf(buf, PICK_NAME, "%s", list ? list->name : "aucune");
}

/*
** "Réserve : playlist": its members absent from the VRS of today come in
** it at the lowest points (vrs_reserve.c); returns 1 if it changed
*/
static int reserve_row(app_t *app)
{
    settings_t *set = &app->lib->settings;
    playlist_t const *list = playlist_by_id(app->lib, set->vrs_reserve);
    pick_t pick = {1, 0, &reserve_name};
    float rect[4] = {1480, 190, 310, 52};
    char text[96];
    int chosen = 0;

    for (playlist_t const *p = app->lib->playlists; p; p = p->next) {
        if (list == p)
            pick.current = pick.nb;
        pick.nb++;
    }
    snprintf(text, sizeof(text), "Réserve : %s", list ? list->name
        : "aucune");
    if (app->wg->mode == WG_DRAW)
        widget_box(app, rect, 0);
    chosen = widget_pick_list(app, rect, text, &pick);
    widget_help(app, rect, "Ses titres absents du VRS y restent, au plus "
        "bas");
    if (chosen < 0 || (chosen > 0 ? reserve_at(app->lib, chosen) : NULL)
        == list)
        return 0;
    set->vrs_reserve = chosen > 0 ? reserve_at(app->lib, chosen)->id : 0;
    db_save_settings(app->lib);
    return 1;
}

static void top(app_t *app, tourscene_t *scene)
{
    board_t *board = board_by_id(app->lib, scene->vrs_board);
    int old[2] = {scene->vrs_kind, scene->vrs_board};
    int changed = mode_row(app);

    widget_text(app, "Classement VRS", (float [3]){130, 115, 40}, &sfWhite);
    if (shows_mixed(app))
        changed |= mix_row(app);
    if (scene->vrs_view == VRS_PEAK)
        changed |= peak_row(app);
    if (tour_choice(app, (float [4]){130, 190, 240, 52}, "Musiques",
            scene->vrs_kind == KIND_SONG))
        scene->vrs_kind = KIND_SONG;
    if (tour_choice(app, (float [4]){390, 190, 240, 52}, "Artistes",
            scene->vrs_kind == KIND_ARTIST))
        scene->vrs_kind = KIND_ARTIST;
    widget_text(app, "Région", (float [3]){700, 200, 24}, &gray);
    if (widget_button(app, (float [4]){800, 190, 52, 52}, "<"))
        scene->vrs_board = previous_board(app->lib, board);
    scene->vrs_board = board_pick(app, (float [4]){862, 190, 530, 52},
        scene->vrs_board, board ? board->name : "?");
    if (widget_button(app, (float [4]){1400, 190, 52, 52}, ">"))
        scene->vrs_board = next_board(app->lib, board);
    if (scene->vrs_view == VRS_NOW)
        changed |= reserve_row(app);
    changed |= old[0] != scene->vrs_kind;
    if (changed || (shows_mixed(app) && old[1] != scene->vrs_board))
        view_load(app);
    if (changed || old[1] != scene->vrs_board)
        region_rows(app);
}

/*
** a column: its name, and under it what it counts
*/
static void title(app_t *app, float x, char const *name, char const *what)
{
    widget_text(app, name, (float [3]){x, 254, 20}, &sfWhite);
    widget_text(app, what, (float [3]){x, 282, 16}, &gray);
}

static void mixed_header(app_t *app)
{
    char text[CAT_NAME_LEN + 16];

    title(app, 1000, "Mixte", "Moyenne des deux rangs");
    snprintf(text, sizeof(text), "Compte pour %d %%",
        app->lib->settings.mix_weight);
    title(app, 1240, "Points VRS", text);
    snprintf(text, sizeof(text), "%s", category_name(app->lib,
        app->arena.category));
    title(app, 1480, "Elo", text);
}

static void header(app_t *app)
{
    widget_text(app, "Place", (float [3]){150, 254, 20}, &sfWhite);
    if (app->tourscene->vrs_view == VRS_PEAK) {
        title(app, 920, "Combiné", "Points + avance");
        title(app, 1060, "Points", "Score VRS");
        title(app, 1170, "Avance", "Sur le top 5");
        title(app, 1300, "Tournoi du record", "Atteint après");
        title(app, 1550, "Meilleure place VRS", "Atteinte après");
        return;
    }
    if (shows_mixed(app)) {
        mixed_header(app);
        return;
    }
    title(app, 1000, "Points", "Score VRS");
    title(app, 1130, "Gains", "Récompenses gagnées");
    title(app, 1340, "Gains battus", "Gains des joueurs battus");
    title(app, 1580, "Adversaires", "Joueurs différents battus");
    widget_text(app, "100 % = niveau du 5e", (float [3]){1710, 258, 16},
        &gray);
}

/*
** what the rows are sorted by, rounded: the points, the mixed score to
** a tenth, or the peak
*/
static long shown_value(app_t *app, int row)
{
    vrs_t const *v = &app->tourscene->vrs[app->tourscene->vrs_rows[row]];

    if (shows_mixed(app))
        return lround(v->mixed * 10);
    if (app->tourscene->vrs_view == VRS_PEAK)
        return lround(v->peak);
    return lround(v->points);
}

/*
** the place in the region: shared with the row above by the same
** rounded value
*/
static int region_place(app_t *app, int row)
{
    int place = row + 1;

    while (row > 0 && shown_value(app, row) == shown_value(app, row - 1)) {
        row--;
        place = row + 1;
    }
    return place;
}

static void factor(app_t *app, double value, float x, float y)
{
    char text[16];

    snprintf(text, sizeof(text), "%ld %%", lround(value * 100));
    widget_text(app, text, (float [3]){x, y + 18, 22}, &gray);
}

/*
** "78,4 %", the points, the Elo ("-" without a battle)
*/
static void mixed_columns(app_t *app, vrs_t const *v, float y)
{
    char text[32];
    char *dot = NULL;

    snprintf(text, sizeof(text), "%.1f %%", v->mixed);
    dot = strchr(text, '.');
    if (dot)
        *dot = ',';
    widget_text(app, text, (float [3]){1000, y + 16, 26}, &sfWhite);
    snprintf(text, sizeof(text), "%ld", lround(v->points));
    widget_text(app, text, (float [3]){1240, y + 18, 22}, &gray);
    if (v->elo >= 0)
        snprintf(text, sizeof(text), "%ld", lround(v->elo));
    else
        snprintf(text, sizeof(text), "-");
    widget_text(app, text, (float [3]){1480, y + 18, 22}, &gray);
}

/*
** a number of the peak ranking: in white and bigger if the rows are
** sorted by it
*/
static void peak_number(app_t *app, char const *text, int sorted,
    float const *pos)
{
    widget_text(app, text, (float [3]){pos[0], pos[1] + (sorted ? 16 : 18),
        sorted ? 26 : 22}, sorted ? &sfWhite : &gray);
}

/*
** the record: points + lead, points and lead of that day, and its
** tournament; then the best place and its tournament
*/
static void peak_columns(app_t *app, vrs_t const *v, float y)
{
    tournament_t const *tour = tournament_by_id(app->lib, v->peak_tour);
    char text[TOURNEY_NAME + 16];

    peak_by_t by = app->tourscene->peak_by;

    snprintf(text, sizeof(text), "%ld", lround(v->points + v->lead));
    peak_number(app, text, by == PEAK_BOTH, (float [2]){920, y});
    snprintf(text, sizeof(text), "%ld", lround(v->points));
    peak_number(app, text, by == PEAK_POINTS, (float [2]){1060, y});
    snprintf(text, sizeof(text), "%+ld", lround(v->lead));
    peak_number(app, text, by == PEAK_LEAD, (float [2]){1170, y});
    widget_fit(app, tour ? tour->name : "-", (float [4]){1300, y + 18, 22,
        230}, &gray);
    tour = tournament_by_id(app->lib, v->place_tour);
    snprintf(text, sizeof(text), "%d   %s", v->place, tour ? tour->name
        : "");
    widget_fit(app, text, (float [4]){1550, y + 18, 22, 230}, &gray);
}

static void row(app_t *app, int i, float y)
{
    tourscene_t *scene = app->tourscene;
    vrs_t const *v = &scene->vrs[scene->vrs_rows[i]];
    rank_t rank;
    char text[32];

    tour_rank_of(app->lib, scene->vrs_kind, v->id, &rank);
    tour_find_fill(app, &rank, (float [4]){124, y, 1660, ROW_H});
    tour_find_frame(app, i, (float [4]){124, y, 1660, ROW_H});
    snprintf(text, sizeof(text), "%d", region_place(app, i));
    widget_text(app, text, (float [3]){150, y + 16, 26}, &sfWhite);
    if (!rank.song && !rank.artist)
        return;
    if (mouse_in_rect(app, (float [4]){130, y, 1640, ROW_H}))
        scene->hover = rank;
    widget_image(app, image_get(app, &rank, 1), (float [4]){250, y + 4,
        56, 56}, rank.artist != NULL);
    widget_rank(app, &rank, (float [4]){326, y + 6, scene->vrs_view
        == VRS_PEAK ? 570 : 640, 52}, &sfWhite);
    if (app->tourscene->vrs_view == VRS_PEAK) {
        peak_columns(app, v, y);
        return;
    }
    if (shows_mixed(app)) {
        mixed_columns(app, v, y);
        return;
    }
    snprintf(text, sizeof(text), "%ld", lround(v->points));
    widget_text(app, text, (float [3]){1000, y + 16, 26}, &sfWhite);
    factor(app, v->offered, 1130, y);
    factor(app, v->collected, 1340, y);
    factor(app, v->network, 1580, y);
}

/*
** the rows found by the search (tournament_find.c)
*/
static void find_rows(app_t *app, tourscene_t *scene)
{
    rank_t rank;

    if (!tour_find_on(app))
        return;
    for (int i = 0; i < scene->nb_vrs_rows; i++) {
        tour_rank_of(app->lib, scene->vrs_kind,
            scene->vrs[scene->vrs_rows[i]].id, &rank);
        tour_find_add(app, &rank, (float [2]){i * ROW_H, ROW_H}, i);
    }
}

static void rows(app_t *app, tourscene_t *scene)
{
    float y = 0;

    find_rows(app, scene);
    tour_list_area(app, scene->nb_vrs_rows * ROW_H);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    for (int i = 0; i < scene->nb_vrs_rows; i++) {
        y = scroll_y(&scene->list, i * ROW_H);
        if (scroll_seen(&scene->list, y, ROW_H))
            row(app, i, y);
    }
    scroll_rows_end(app);
}

void tour_vrs_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    top(app, scene);
    if (scene->mode != TOUR_VRS)
        return;
    tour_find_bottom(app);
    if (scene->vrs_view == VRS_STATS) {
        tour_records_view(app);
        return;
    }
    if (scene->nb_vrs_rows == 0)
        widget_text(app, scene->nb_vrs == 0 ? "Aucun tournoi terminé."
            : "Personne de cette région.", (float [3]){130, TOUR_TOP, 26},
            &gray);
    else if (app->wg->mode == WG_DRAW) {
        header(app);
        rows(app, scene);
    }
    if (widget_back(app))
        tour_back_to_list(app);
}
