/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** simulation of a tournament (tournament_sim.c): a window over its page
** chooses what the games are drawn by, how far it goes and in which part
** of the phase (stage_part.c: upper or lower bracket, a group, a record of
** a swiss round); the games
** are then played a few at each tick (20 ms at most) so that the screen
** never freezes, Escape stops; right after, "Annuler la simulation"
** takes back its games and the phases it added
*/

#include <time.h>
#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};
static const sfColor panel_color = {25, 25, 30, 245};

    #define SIM_TICK_MS 20
    #define SIM_PANEL_X 560
    #define SIM_PANEL_Y 250

/*
** column of the next match of the part, the first one if it has none
*/
static int first_column(stage_t const *st, int part)
{
    int next = stage_next_part(st, part);

    return next >= 0 ? st->m[next].col : 0;
}

/*
** the column chosen is never before the first one to play
*/
static void set_part(app_t *app, int part)
{
    stage_t const *st = &app->tourscene->stage;
    sim_keep_t *keep = &app->sim_keep;
    int first = first_column(st, part);

    keep->part = part;
    if (keep->col >= st->cols)
        keep->col = st->cols - 1;
    if (keep->col < first)
        keep->col = first;
}

static void set_scope(app_t *app, int scope)
{
    app->tourscene->sim_scope = scope;
    if (app->lib->settings.sim_scope == scope)
        return;
    app->lib->settings.sim_scope = scope;
    db_save_settings(app->lib);
}

/*
** a match is left to play in the last phase
*/
int tour_sim_ready(tourscene_t const *scene)
{
    return scene->tour->nb_phases > 0 && !scene->last_done
        && !scene->sim_running;
}

/*
** the window opens on the last phase with the choices made before (the
** keyboard cursor stays on its match); a part or a column already played
** gives way to the next one, "Fin du tournoi" to the end of the phase
** when no other phase is planned
*/
void tour_sim_open(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    sim_keep_t *keep = &app->sim_keep;
    int last = scene->tour->nb_phases - 1;

    if (scene->tab != last || scene->page != TOUR_PAGE_PHASE)
        tour_show_phase(app, last);
    if (keep->tour != scene->tour->id || keep->phase != last)
        *keep = (sim_keep_t){scene->tour->id, last, 0, PART_ALL};
    set_part(app, stage_part_follow(&scene->stage, keep->part));
    scene->sim_scope = app->lib->settings.sim_scope;
    if (scene->sim_scope == SIM_TOURNEY && !tour_plan_left(app))
        scene->sim_scope = SIM_PHASE;
    scene->sim_open = 1;
    scene->remove_ask = 0;
}

/*
** "Ronde 2", "Demi-finales": the name of the column (first over the lower
** bracket simulated alone, if any, else over the first one that has one)
*/
static void column_name(stage_t const *st, int col, int part, char *buf)
{
    int lower = (st->fmt.type == FMT_DOUBLE || st->fmt.type == FMT_CUSTOM)
        && part >= PART_LOWER ? part - PART_UPPER : 0;

    if (st->nb_parts > 0) {
        if (part > 0 && part <= st->nb_parts)
            st = &st->parts[part - 1];
        lower = 0;
    }
    stage_column_name(st, col, lower, buf);
    for (int k = 0; k <= LOWER_MAX && strcmp(buf, " ") == 0; k++)
        stage_column_name(st, col, k, buf);
}

/*
** the part of the index-th row of the list of the parts (PART_ALL first)
*/
static int part_at(stage_t const *st, int index)
{
    int *parts = malloc((st->nb + 3) * sizeof(int));
    int part = PART_ALL;

    if (!parts)
        return PART_ALL;
    parts[0] = PART_ALL;
    if (index < 1 + stage_parts(st, parts + 1))
        part = parts[index];
    free(parts);
    return part;
}

static void part_pick_name(app_t *app, int index, char *buf)
{
    char name[64];

    stage_part_name(&app->tourscene->stage, part_at(&app->tourscene->stage,
        index), name);
    snprintf(buf, PICK_NAME, "%s", name);
}

static void part_pick(app_t *app, tourscene_t *scene, float const *rect,
    char const *shown)
{
    int *parts = malloc((scene->stage.nb + 3) * sizeof(int));
    pick_t pick = {1, 0, &part_pick_name};
    int chosen = 0;

    if (!parts)
        return;
    parts[0] = PART_ALL;
    pick.nb = 1 + stage_parts(&scene->stage, parts + 1);
    for (int i = 0; i < pick.nb; i++)
        if (parts[i] == app->sim_keep.part)
            pick.current = i;
    free(parts);
    chosen = widget_pick_list(app, rect, shown, &pick);
    if (chosen >= 0)
        set_part(app, part_at(&scene->stage, chosen));
}

/*
** the columns from the first one with a match to play
*/
static void column_pick_name(app_t *app, int index, char *buf)
{
    tourscene_t *scene = app->tourscene;
    int first = first_column(&scene->stage, app->sim_keep.part);
    char name[64];

    column_name(&scene->stage, first + index, app->sim_keep.part, name);
    snprintf(buf, PICK_NAME, "%s", name);
}

/*
** the arrows of the column choose "Jusqu'à" too
*/
static void scope_row(app_t *app, tourscene_t *scene, float y)
{
    int first = first_column(&scene->stage, app->sim_keep.part);
    char name[64];
    pick_t pick;
    int chosen = 0;

    if (tour_choice(app, (float [4]){600, y, 300, 52}, "Ce match",
            scene->sim_scope == SIM_MATCH))
        set_scope(app, SIM_MATCH);
    if (tour_choice(app, (float [4]){600, y + 64, 200, 52}, "Jusqu'à",
            scene->sim_scope == SIM_UPTO))
        set_scope(app, SIM_UPTO);
    if (widget_button(app, (float [4]){820, y + 64, 52, 52}, "<")) {
        set_scope(app, SIM_UPTO);
        app->sim_keep.col -= app->sim_keep.col > first;
    }
    column_name(&scene->stage, app->sim_keep.col, app->sim_keep.part, name);
    pick = (pick_t){scene->stage.cols - first, app->sim_keep.col - first,
        &column_pick_name};
    chosen = widget_pick_list(app, (float [4]){878, y + 64, 344, 52}, name,
        &pick);
    if (chosen >= 0) {
        set_scope(app, SIM_UPTO);
        app->sim_keep.col = first + chosen;
    }
    if (widget_button(app, (float [4]){1230, y + 64, 52, 52}, ">")) {
        set_scope(app, SIM_UPTO);
        app->sim_keep.col += app->sim_keep.col < scene->stage.cols - 1;
    }
    if (tour_choice(app, (float [4]){600, y + 128, 300, 52},
            "Fin de la phase", scene->sim_scope == SIM_PHASE))
        set_scope(app, SIM_PHASE);
    if (tour_plan_left(app) && tour_choice(app, (float [4]){600, y + 192, 300,
            52}, "Fin du tournoi", scene->sim_scope == SIM_TOURNEY))
        set_scope(app, SIM_TOURNEY);
}

/*
** the part after (step 1) or before (-1) the one chosen among those
** offered, "Tout" between the last one and the first one
*/
static int next_part(stage_t const *st, int part, int step)
{
    int *parts = malloc((st->nb + 3) * sizeof(int));
    int nb = 0;
    int at = 0;

    if (!parts)
        return PART_ALL;
    parts[0] = PART_ALL;
    nb = 1 + stage_parts(st, parts + 1);
    for (int i = 0; i < nb; i++)
        if (parts[i] == part)
            at = i;
    part = parts[(at + step + nb) % nb];
    free(parts);
    return part;
}

/*
** returns 1 if the phase has parts (the row is shown); the whole
** tournament is always simulated whole
*/
static int part_row(app_t *app, tourscene_t *scene, float y)
{
    int *parts = malloc((scene->stage.nb + 2) * sizeof(int));
    int nb = parts ? stage_parts(&scene->stage, parts) : 0;
    char name[64];

    free(parts);
    if (nb == 0)
        return 0;
    widget_text(app, "Partie", (float [3]){600, y + 12, 22}, &gray);
    if (scene->sim_scope == SIM_TOURNEY) {
        widget_text(app, "Tout", (float [3]){886, y + 10, 24}, &gray);
        return 1;
    }
    if (widget_button(app, (float [4]){820, y, 52, 52}, "<"))
        set_part(app, next_part(&scene->stage, app->sim_keep.part, -1));
    stage_part_name(&scene->stage, app->sim_keep.part, name);
    part_pick(app, scene, (float [4]){878, y, 344, 52}, name);
    if (widget_button(app, (float [4]){1230, y, 52, 52}, ">"))
        set_part(app, next_part(&scene->stage, app->sim_keep.part, 1));
    return 1;
}

static void base_row(app_t *app, float y)
{
    int *base = &app->lib->settings.sim_base;
    int old = *base;

    if (tour_choice(app, (float [4]){600, y, 210, 52}, "Catégories",
            *base == SIM_CATEGORIES))
        *base = SIM_CATEGORIES;
    if (tour_choice(app, (float [4]){822, y, 130, 52}, "VRS",
            *base == SIM_VRS))
        *base = SIM_VRS;
    if (tour_choice(app, (float [4]){964, y, 170, 52}, "Les deux",
            *base == SIM_BOTH))
        *base = SIM_BOTH;
    if (tour_choice(app, (float [4]){1146, y, 154, 52}, "Mixte",
            *base == SIM_MIXED))
        *base = SIM_MIXED;
    if (old != *base)
        db_save_settings(app->lib);
}

/*
** where the Elo of its players are read: the ranking they came from, that
** of the arena when they came from the VRS (the general one often has
** very few battles)
*/
int tour_elo_board(app_t *app, tournament_t const *tour)
{
    return tour->board == BOARD_VRS ? app->arena.board : tour->board;
}

/*
** the match to simulate alone: the one under the keyboard cursor, else
** the next one
*/
static void start(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    stage_t const *st = &scene->stage;
    int index = stage_next(st);

    if (scene->navigate && stage_playable(st, scene->cursor))
        index = scene->cursor;
    if (index < 0)
        return;
    scene->sim_round = st->m[index].round;
    scene->sim_match = st->m[index].match;
    if (app->lib->settings.sim_base != SIM_CATEGORIES)
        tour_vrs_load(app, scene->tour->kind);
    if (app->lib->settings.sim_base == SIM_MIXED)
        tour_vrs_mix(app, tour_elo_board(app, scene->tour));
    scene->sim_tour = scene->tour->id;
    scene->sim_before[0] = scene->tour->nb_games;
    scene->sim_before[1] = scene->tour->nb_phases;
    scene->sim_count = 0;
    scene->sim_open = 0;
    scene->navigate = 0;
    scene->sim_running = 1;
}

/*
** on the page of a tournament: the key of the simulation opens the window
** (its cursor on "Lancer") or closes it; in it the arrows, Home and End
** move the cursor and Enter clicks on it; returns 1 if the key was used
*/
int tour_sim_key(app_t *app, sfKeyCode code)
{
    tourscene_t *scene = app->tourscene;
    int simulate = (int)code == app->lib->settings.keys[SC_SIMULATE];

    if (scene->sim_open) {
        if (simulate)
            scene->sim_open = 0;
        else if (!focus_key(app, code) && code == sfKeyEnter
            && !focus_click(app, &tour_sim_panel))
            start(app);
        return 1;
    }
    if (!simulate || scene->renaming || scene->info >= 0)
        return 0;
    if (tour_sim_ready(scene))
        tour_sim_open(app);
    return 1;
}

/*
** the window is shorter without "Fin du tournoi", longer with a part to
** choose
*/
void tour_sim_panel(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    float low = tour_plan_left(app) ? 0 : 64;
    int *parts = malloc((scene->stage.nb + 2) * sizeof(int));

    if (parts && stage_parts(&scene->stage, parts) > 0)
        low -= 64;
    free(parts);
    if (app->wg->mode == WG_DRAW)
        widget_rect(app, (float [4]){SIM_PANEL_X, SIM_PANEL_Y, 760,
            600 - low}, &panel_color);
    focus_begin(app, FOCUS_SIM);
    widget_text(app, "Simuler", (float [3]){600, SIM_PANEL_Y + 30, 32},
        &sfWhite);
    if (widget_icon_tip(app, (float [4]){SIM_PANEL_X + 772, SIM_PANEL_Y, 48, 48},
            ICON_CLOSE, "Fermer")) {
        scene->sim_open = 0;
        return;
    }
    widget_text(app, "Probabilités", (float [3]){600, SIM_PANEL_Y + 100, 22},
        &gray);
    base_row(app, SIM_PANEL_Y + 132);
    widget_text(app, "Jusqu'où", (float [3]){600, SIM_PANEL_Y + 210, 22},
        &gray);
    scope_row(app, scene, SIM_PANEL_Y + 242);
    part_row(app, scene, SIM_PANEL_Y + 242 + (tour_plan_left(app) ? 256 : 192));
    if (widget_icon_button(app, (float [4]){1040, SIM_PANEL_Y + 524 - low,
            260, 56}, ICON_DICE, "Lancer"))
        start(app);
    focus_end(app);
    if (app->wg->mode == WG_CLICK)
        app->wg->mode = WG_IDLE;
}

/*
** the next phase of the template, when the last one is played; returns
** 1 if one was added
*/
static int next_phase(app_t *app)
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
        format_clear(&fmt);
        free(players);
        tour_show_phase(app, tour->nb_phases - 1);
        return 1;
    }
    if (nb > 0)
        format_clear(&fmt);
    free(players);
    return 0;
}

/*
** the screen only goes to the next match after a single one simulated, or
** to the last phase added; else it stays where it was
*/
void tour_sim_stop(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    scene->sim_running = 0;
    tour_refresh(app);
    scene->sim_after[0] = scene->tour->nb_games;
    scene->sim_after[1] = scene->tour->nb_phases;
    db_save_tournaments(app->lib);
    if (scene->sim_scope != SIM_MATCH
        && scene->tour->nb_phases == scene->sim_before[1])
        return;
    scene->cursor = stage_next(&scene->stage);
    tour_follow(app, 0);
}

/*
** the match to play next, -1 when the simulation is over
*/
static int next_match(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    stage_t const *st = &scene->stage;
    int next = stage_next_part(st, scene->sim_scope == SIM_TOURNEY
        ? PART_ALL : app->sim_keep.part);
    int index = 0;

    if (scene->sim_scope == SIM_MATCH) {
        index = stage_index(st, scene->sim_round, scene->sim_match);
        return index >= 0 && stage_playable(st, index) ? index : -1;
    }
    if (next < 0 && scene->sim_scope == SIM_TOURNEY && next_phase(app))
        next = stage_next(&scene->stage);
    if (next >= 0 && scene->sim_scope == SIM_UPTO
        && scene->stage.m[next].col > app->sim_keep.col)
        return -1;
    return next;
}

/*
** games for SIM_TICK_MS, then the screen is drawn
*/
void tour_sim_update(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    sim_t sim = {scene->tour, app->lib->settings.sim_base, 0, scene->vrs,
        scene->nb_vrs};
    clock_t begin = clock();
    int index = 0;

    if (!scene->sim_running)
        return;
    sim.board = tour_elo_board(app, scene->tour);
    while ((clock() - begin) * 1000 / CLOCKS_PER_SEC < SIM_TICK_MS) {
        index = next_match(app);
        if (index < 0 || tournament_sim_game(app->lib, &sim, &scene->stage,
                index) != 0) {
            tour_sim_stop(app);
            return;
        }
        scene->sim_count++;
    }
}

/*
** right after a simulation, while nothing else changed the tournament
*/
int tour_sim_undoable(tourscene_t const *scene)
{
    return !scene->sim_running && scene->sim_tour == scene->tour->id
        && scene->sim_after[0] > scene->sim_before[0]
        && scene->tour->nb_games == scene->sim_after[0]
        && scene->tour->nb_phases == scene->sim_after[1];
}

void tour_sim_undo(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tournament_t *tour = scene->tour;

    tour->nb_games = scene->sim_before[0];
    while (tour->nb_phases > scene->sim_before[1])
        tournament_phase_drop(tour);
    scene->sim_tour = 0;
    db_save_tournaments(app->lib);
    tour_open(app, tour);
}
