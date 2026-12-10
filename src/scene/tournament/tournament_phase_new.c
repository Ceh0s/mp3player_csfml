/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a phase added to a tournament: its format chosen in the list (built-in
** ones then those of the author, kept with a name), its settings for
** this phase, and on the right its players: those qualified at once
** (in no phase yet), then the standings of the phase before
*/

#include "mp3player.h"

#include <limits.h>

static const sfColor gray = {180, 180, 180, 255};

    #define LIST_TOP 212
    #define LIST_ROW 60
    #define LIST_ROWS 3

/*
** the category of the seeding of the tournament (TOTAL too)
*/
static int seed_category(library_t const *lib, char const *name)
{
    int cat = category_find(lib, name);

    if (strcmp(name, category_name(lib, CAT_TOTAL)) == 0)
        return CAT_TOTAL;
    return cat >= 0 ? cat : CAT_ALL;
}

static void cand_add(app_t *app, int id, char const *note, int checked)
{
    tourscene_t *scene = app->tourscene;
    tournament_t const *tour = scene->tour;
    arena_t arena = {tour->kind, tournament_board(tour),
        seed_category(app->lib, tour->seed_cat)};
    tour_cand_t *cand = &scene->cands[scene->nb_cands];

    tour_rank_of(app->lib, tour->kind, id, &cand->rank);
    if (!cand->rank.song && !cand->rank.artist)
        return;
    if (board_by_id(app->lib, arena.board))
        elo_score(app->lib, &arena, &cand->rank);
    snprintf(cand->note, sizeof(cand->note), "%s", note);
    cand->checked = checked;
    cand->vrs = -1;
    scene->nb_cands++;
}

/*
** the players qualified at once (in no phase yet, by their seed), then
** those of the phase before in its standings (its qualified ones checked)
*/
void tour_phase_candidates(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tournament_t const *tour = scene->tour;
    int last = tour->nb_phases - 1;
    stage_t *st = &scene->stage;
    char note[48];
    char place[16];

    free(scene->cands);
    scene->nb_cands = 0;
    scene->cands = calloc(tour->nb_players + 1, sizeof(tour_cand_t));
    if (!scene->cands)
        return;
    for (int i = 0; i < tour->nb_players; i++)
        if (tournament_waiting(tour, tour->players[i]))
            cand_add(app, tour->players[i], last >= 0 ? "Qualifié d'office"
                : "", 1);
    if (last >= 0 && stage_build(tour, last, st) == 0)
        for (int i = 0; i < st->nb_players && scene->nb_cands
            < tour->nb_players; i++) {
            place_text(&st->rank[i], place);
            snprintf(note, sizeof(note), "Phase %d : %s", last + 1, place);
            cand_add(app, st->rank[i].id, note, st->rank[i].out == 2);
        }
}

/*
** the format of the list with this name (the phases keep a copy without
** its id), INT_MAX if none: no line of the list is chosen
*/
static int format_named(library_t const *lib, char const *name)
{
    for (int i = 0; i < format_builtin_count(); i++)
        if (strcmp(format_builtin(i)->name, name) == 0)
            return format_builtin(i)->id;
    for (format_t const *fmt = lib->formats; fmt; fmt = fmt->next)
        if (strcmp(fmt->name, name) == 0)
            return fmt->id;
    return INT_MAX;
}

/*
** the next phase planned by the template of the tournament, launched at
** once; returns 1 if it was
*/
int tour_plan_launch(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tournament_t *tour = scene->tour;
    int *players = malloc((tour->nb_players + 1) * sizeof(int));
    format_t fmt;
    char why[96];
    int nb = 0;

    if (!players)
        return 0;
    nb = tournament_plan_next(app->lib, tour, &fmt, players);
    if (nb >= 2 && format_playable(&fmt, nb, why)
        && tournament_phase_add(tour, &fmt, players, nb)) {
        db_save_tournaments(app->lib);
        format_clear(&fmt);
        free(players);
        tour_open(app, tour);
        return 1;
    }
    if (nb > 0)
        format_clear(&fmt);
    free(players);
    return 0;
}

/*
** the format and the players planned by the template, if any: only they
** are checked
*/
static void planned(app_t *app, tourscene_t *scene)
{
    int *players = malloc((scene->tour->nb_players + 1) * sizeof(int));
    format_t fmt;
    int nb = 0;
    rank_t const *rank = NULL;

    if (players)
        nb = tournament_plan_next(app->lib, scene->tour, &fmt, players);
    if (nb > 0) {
        format_clear(&scene->fmt);
        scene->fmt = fmt;
        for (int i = 0; i < scene->nb_cands; i++) {
            rank = &scene->cands[i].rank;
            scene->cands[i].checked = 0;
            for (int k = 0; k < nb && !scene->cands[i].checked; k++)
                scene->cands[i].checked = players[k] == (rank->song
                    ? rank->song->id : rank->artist->id);
        }
    }
    free(players);
}

void tour_phase_start(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tournament_t const *tour = scene->tour;

    preview_stop(app);
    scene->mode = TOUR_PHASE;
    format_set(&scene->fmt, format_builtin(0));
    if (tour->nb_phases > 0)
        format_set(&scene->fmt, &tour->phases[tour->nb_phases - 1].fmt);
    scene->fmt_saving = 0;
    scene->fmt_ask = 0;
    scene->swap = -1;
    scene->anchor = -1;
    scene->navigate = 0;
    tour_phase_candidates(app);
    planned(app, scene);
    scene->fmt_pick = format_named(app->lib, scene->fmt.name);
    scene->quick = scene->nb_cands / 2 > 2 ? scene->nb_cands / 2 : 2;
    scroll_jump(&scene->list, 0);
    scroll_jump(&scene->flist, 0);
}

/*
** a planned phase is left after the last one
*/
int tour_plan_left(app_t *app)
{
    tournament_t const *tour = app->tourscene->tour;
    tplan_t const *plan = tournament_plan(app->lib, tour);

    return plan && plan->nb_phases > tour->nb_phases;
}

/*
** the last phase has just been played: the next one planned is launched
** and shown, or its screen opens when it cannot be (it says why);
** returns 1 if the screen changed
*/
int tour_phase_follow(app_t *app)
{
    if (!app->tourscene->last_done || !tour_plan_left(app))
        return 0;
    if (!tour_plan_launch(app))
        tour_phase_start(app);
    return 1;
}

/*
** back to the page of the tournament (its phases played again)
*/
void tour_phase_leave(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    free(scene->cands);
    scene->cands = NULL;
    scene->nb_cands = 0;
    app->search.text[0] = '\0';
    tour_open(app, scene->tour);
}

/*
** a custom format: its pencil opens it, its bin removes it (two clicks);
** returns 1 if the list changed
*/
static int custom_icons(app_t *app, format_t const *fmt, float y)
{
    tourscene_t *scene = app->tourscene;

    if (widget_icon_tip(app, (float [4]){760, y + 4, 44, 44}, ICON_EDIT,
            "Modifier")) {
        tour_formats_open(app, fmt->id, TOUR_PHASE);
        return 1;
    }
    if (scene->fmt_ask == fmt->id) {
        if (!widget_button(app, (float [4]){815, y, 75, 52}, "Oui"))
            return 0;
        format_remove(app->lib, fmt);
        db_save_formats(app->lib);
        scene->fmt_ask = 0;
        return 1;
    }
    if (widget_icon_tip(app, (float [4]){820, y + 4, 44, 44}, ICON_TRASH,
            "Supprimer"))
        scene->fmt_ask = fmt->id;
    return 0;
}

/*
** returns 1 if the list changed
*/
static int format_row(app_t *app, format_t const *fmt, int nb)
{
    tourscene_t *scene = app->tourscene;
    float y = scroll_y(&scene->flist, nb * LIST_ROW);

    if (!scroll_seen(&scene->flist, y, 52))
        return 0;
    if (tour_choice(app, (float [4]){130, y, 610, 52}, fmt->name,
            scene->fmt_pick == fmt->id)) {
        format_set(&scene->fmt, fmt);
        scene->fmt_pick = fmt->id;
        scene->fmt_ask = 0;
        scene->fmt_saving = 0;
    }
    return fmt->id > 0 && custom_icons(app, fmt, y);
}

static void formats(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    float area[4] = {120, LIST_TOP, 780, LIST_ROW * LIST_ROWS - 8};
    int nb = format_builtin_count();

    for (format_t const *fmt = app->lib->formats; fmt; fmt = fmt->next)
        nb++;
    widget_text(app, "Format", (float [3]){130, 176, 24}, &sfWhite);
    scroll_frame(&scene->flist, area, nb * LIST_ROW - 8);
    scroll_bar_draw(app, &scene->flist);
    if (!scroll_rows_begin(app, &scene->flist))
        return;
    for (int i = 0; i < format_builtin_count(); i++)
        format_row(app, format_builtin(i), i);
    nb = format_builtin_count();
    for (format_t const *fmt = app->lib->formats; fmt; fmt = fmt->next) {
        if (format_row(app, fmt, nb))
            break;
        nb++;
    }
    scroll_rows_end(app);
}

/*
** its format kept in the list under the name typed
*/
static void save_format(app_t *app, float y)
{
    tourscene_t *scene = app->tourscene;
    format_t *added = NULL;

    if (!scene->fmt_saving) {
        if (widget_icon_button(app, (float [4]){130, y, 520, 56}, ICON_SAVE,
                "Enregistrer comme format")) {
            scene->fmt_saving = 1;
            scene->fmt.name[0] = '\0';
        }
        return;
    }
    widget_field(app, (float [4]){130, y, 640, 56}, scene->fmt.name,
        !app->search.focus);
    if (!widget_icon_tip(app, (float [4]){790, y + 6, 44, 44}, ICON_CHECK,
            "Enregistrer") || scene->fmt.name[0] == '\0')
        return;
    scene->fmt.id = 0;
    added = format_add(app->lib, &scene->fmt);
    if (added) {
        format_set(&scene->fmt, added);
        scene->fmt_pick = added->id;
        db_save_formats(app->lib);
    }
    scene->fmt_saving = 0;
}

/*
** the checked players become those of the phase, in their order
*/
static void launch(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int *players = malloc((scene->nb_cands + 1) * sizeof(int));
    int nb = 0;
    rank_t const *rank = NULL;

    if (!players)
        return;
    for (int i = 0; i < scene->nb_cands; i++) {
        rank = &scene->cands[i].rank;
        if (!scene->cands[i].checked)
            continue;
        players[nb] = rank->song ? rank->song->id : rank->artist->id;
        nb++;
    }
    if (tournament_phase_add(scene->tour, &scene->fmt, players, nb))
        db_save_tournaments(app->lib);
    free(players);
    tour_phase_leave(app);
}

/*
** a swiss phase resolved for the players checked: when it starts to
** qualify and to put out, right of "Enregistrer comme format"
*/
static void swiss_line(app_t *app, tourscene_t const *scene, float y)
{
    format_t fmt = scene->fmt;
    char line[128];

    if (fmt.type != FMT_SWISS || tour_checked(scene) < 2
        || scene->fmt_saving)
        return;
    format_resolve(&fmt, tour_checked(scene));
    for (int part = 0; part < 2; part++) {
        swiss_info(&fmt, part, line);
        widget_fit(app, line, (float [4]){680, y + part * 28, 20, 730},
            &gray);
    }
}

static void bottom(app_t *app, tourscene_t *scene)
{
    float y = 840 + app->extra_h;
    float go[4] = {1430, y, 350, 56};
    char why[96];
    int ok = format_playable(&scene->fmt, tour_checked(scene), why);

    save_format(app, y);
    if (app->wg->mode == WG_DRAW)
        swiss_line(app, scene, y);
    if (!ok)
        widget_fit(app, why, (float [4]){go[0], y - 36, 20, go[2]},
            &(sfColor){255, 110, 110, 255});
    if (tour_checked(scene) < 2 || !ok) {
        if (app->wg->mode == WG_DRAW)
            widget_icon(app, (float [4]){go[0] + 8, y + 4, 48, 48},
                ICON_CHECK, ICON_DIM);
        widget_text(app, "Lancer la phase", (float [3]){go[0] + 70, y + 14,
            24}, &gray);
        return;
    }
    if (widget_icon_button(app, go, ICON_CHECK, "Lancer la phase"))
        launch(app);
}

void tour_phase_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    char title[64];

    snprintf(title, sizeof(title), "Phase %d", scene->tour->nb_phases + 1);
    widget_text(app, title, (float [3]){130, 115, 40}, &sfWhite);
    formats(app);
    if (scene->mode != TOUR_PHASE)
        return;
    tour_format_settings(app, &scene->fmt, 130, 404);
    tour_players_view(app);
    bottom(app, scene);
    if (scene->mode == TOUR_PHASE && widget_back(app))
        tour_phase_leave(app);
}
