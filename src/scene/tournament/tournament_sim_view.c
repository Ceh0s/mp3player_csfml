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
** the template of the tournament still has a phase to add
*/
static int plan_left(app_t *app)
{
    tournament_t const *tour = app->tourscene->tour;
    tplan_t const *plan = tournament_plan(app->lib, tour);

    return plan && plan->nb_phases > tour->nb_phases;
}

/*
** the window opens on the last phase, the target column on the one of
** its next match; "Ce match" only stays chosen while the keyboard cursor
** is on a match to play, else it goes to the end of the current column
*/
void tour_sim_open(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int next = 0;

    tour_show_phase(app, scene->tour->nb_phases - 1);
    next = stage_next(&scene->stage);
    scene->sim_col = next >= 0 ? scene->stage.m[next].col : 0;
    scene->sim_part = PART_ALL;
    if (scene->sim_scope == SIM_MATCH && !(scene->navigate
            && stage_playable(&scene->stage, scene->cursor)))
        scene->sim_scope = SIM_UPTO;
    if (scene->sim_scope == SIM_TOURNEY && !plan_left(app))
        scene->sim_scope = SIM_PHASE;
    scene->sim_open = 1;
    scene->remove_ask = 0;
}

/*
** "Ronde 2", "Demi-finales": the name of the column (or of its lower
** bracket, first when the lower one is simulated alone)
*/
static void column_name(stage_t const *st, int col, int part, char *buf)
{
    int lower = st->fmt.type == FMT_DOUBLE && part == PART_LOWER;

    stage_column_name(st, col, lower, buf);
    if (strcmp(buf, " ") == 0)
        stage_column_name(st, col, !lower, buf);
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
        if (parts[i] == scene->sim_part)
            pick.current = i;
    free(parts);
    chosen = widget_pick_list(app, rect, shown, &pick);
    if (chosen >= 0)
        scene->sim_part = part_at(&scene->stage, chosen);
}

/*
** the columns from the first one with a match to play
*/
static void column_pick_name(app_t *app, int index, char *buf)
{
    tourscene_t *scene = app->tourscene;
    int next = stage_next_part(&scene->stage, scene->sim_part);
    int first = next >= 0 ? scene->stage.m[next].col : 0;
    char name[64];

    column_name(&scene->stage, first + index, scene->sim_part, name);
    snprintf(buf, PICK_NAME, "%s", name);
}

/*
** the arrows of the column choose "Jusqu'à" too
*/
static void scope_row(app_t *app, tourscene_t *scene, float y)
{
    int next = stage_next_part(&scene->stage, scene->sim_part);
    int first = next >= 0 ? scene->stage.m[next].col : 0;
    char name[64];
    pick_t pick;
    int chosen = 0;

    if (tour_choice(app, (float [4]){600, y, 300, 52}, "Ce match",
            scene->sim_scope == SIM_MATCH))
        scene->sim_scope = SIM_MATCH;
    if (tour_choice(app, (float [4]){600, y + 64, 200, 52}, "Jusqu'à",
            scene->sim_scope == SIM_UPTO))
        scene->sim_scope = SIM_UPTO;
    if (widget_button(app, (float [4]){820, y + 64, 52, 52}, "<")) {
        scene->sim_scope = SIM_UPTO;
        scene->sim_col -= scene->sim_col > first;
    }
    column_name(&scene->stage, scene->sim_col, scene->sim_part, name);
    pick = (pick_t){scene->stage.cols - first, scene->sim_col - first,
        &column_pick_name};
    chosen = widget_pick_list(app, (float [4]){878, y + 64, 344, 52}, name,
        &pick);
    if (chosen >= 0) {
        scene->sim_scope = SIM_UPTO;
        scene->sim_col = first + chosen;
    }
    if (widget_button(app, (float [4]){1230, y + 64, 52, 52}, ">")) {
        scene->sim_scope = SIM_UPTO;
        scene->sim_col += scene->sim_col < scene->stage.cols - 1;
    }
    if (tour_choice(app, (float [4]){600, y + 128, 300, 52},
            "Fin de la phase", scene->sim_scope == SIM_PHASE))
        scene->sim_scope = SIM_PHASE;
    if (plan_left(app) && tour_choice(app, (float [4]){600, y + 192, 300,
            52}, "Fin du tournoi", scene->sim_scope == SIM_TOURNEY))
        scene->sim_scope = SIM_TOURNEY;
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
        scene->sim_part = next_part(&scene->stage, scene->sim_part, -1);
    stage_part_name(&scene->stage, scene->sim_part, name);
    part_pick(app, scene, (float [4]){878, y, 344, 52}, name);
    if (widget_button(app, (float [4]){1230, y, 52, 52}, ">"))
        scene->sim_part = next_part(&scene->stage, scene->sim_part, 1);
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
** the match to simulate alone: the one under the keyboard cursor, else
** the next one
*/
static void start(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    stage_t const *st = &scene->stage;
    int index = stage_next(st);

    if (scene->sim_scope == SIM_TOURNEY)
        scene->sim_part = PART_ALL;
    if (scene->navigate && stage_playable(st, scene->cursor))
        index = scene->cursor;
    if (index < 0)
        return;
    scene->sim_round = st->m[index].round;
    scene->sim_match = st->m[index].match;
    if (app->lib->settings.sim_base != SIM_CATEGORIES)
        tour_vrs_load(app, scene->tour->kind);
    if (app->lib->settings.sim_base == SIM_MIXED)
        tour_vrs_mix(app, tournament_board(scene->tour));
    scene->sim_tour = scene->tour->id;
    scene->sim_before[0] = scene->tour->nb_games;
    scene->sim_before[1] = scene->tour->nb_phases;
    scene->sim_count = 0;
    scene->sim_open = 0;
    scene->navigate = 0;
    scene->sim_running = 1;
}

/*
** the window is shorter without "Fin du tournoi", longer with a part to
** choose
*/
void tour_sim_panel(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    float low = plan_left(app) ? 0 : 64;
    int *parts = malloc((scene->stage.nb + 2) * sizeof(int));

    if (parts && stage_parts(&scene->stage, parts) > 0)
        low -= 64;
    free(parts);
    if (app->wg->mode == WG_DRAW)
        widget_rect(app, (float [4]){SIM_PANEL_X, SIM_PANEL_Y, 760,
            600 - low}, &panel_color);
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
    part_row(app, scene, SIM_PANEL_Y + 242 + (plan_left(app) ? 256 : 192));
    if (widget_icon_button(app, (float [4]){1040, SIM_PANEL_Y + 524 - low,
            260, 56}, ICON_DICE, "Lancer"))
        start(app);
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

void tour_sim_stop(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    scene->sim_running = 0;
    scene->sim_after[0] = scene->tour->nb_games;
    scene->sim_after[1] = scene->tour->nb_phases;
    db_save_tournaments(app->lib);
    tour_refresh(app);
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
    int next = stage_next_part(st, scene->sim_part);
    int index = 0;

    if (scene->sim_scope == SIM_MATCH) {
        index = stage_index(st, scene->sim_round, scene->sim_match);
        return index >= 0 && stage_playable(st, index) ? index : -1;
    }
    if (next < 0 && scene->sim_scope == SIM_TOURNEY && next_phase(app))
        next = stage_next(&scene->stage);
    if (next >= 0 && scene->sim_scope == SIM_UPTO
        && scene->stage.m[next].col > scene->sim_col)
        return -1;
    return next;
}

/*
** games for SIM_TICK_MS, then the screen is drawn
*/
void tour_sim_update(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    sim_t sim = {scene->tour, app->lib->settings.sim_base, scene->vrs,
        scene->nb_vrs};
    clock_t begin = clock();
    int index = 0;

    if (!scene->sim_running)
        return;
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
