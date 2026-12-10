/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a phase added to a tournament: its format chosen in the list (built-in
** ones then those of the author: tournament_format_save.c), its settings for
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

static void cand_add(app_t *app, origin_t const *origin, char const *note,
    int checked)
{
    int id = origin->id;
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
    cand->origin = *origin;
    cand->line = scene->nb_cands;
    cand->standing = scene->nb_cands;
    scene->nb_cands++;
}

/*
** those of the phase before in its standings, with their result ("A2")
** or their place when it has no groups nor parts
*/
static void cands_before(app_t *app, int last)
{
    tourscene_t *scene = app->tourscene;
    stage_t *st = &scene->stage;
    origin_t *all = NULL;
    char note[64];
    char text[32];

    if (stage_build(scene->tour, last, st) == 84)
        return;
    all = malloc((st->nb_players + 1) * sizeof(origin_t));
    scene->cand_blocks = st->nb_groups > 0 ? st->nb_groups : st->nb_parts;
    if (all && stage_origins(st, all) == 0)
        for (int i = 0; i < st->nb_players && scene->nb_cands
            < scene->tour->nb_players; i++) {
            if (scene->cand_blocks > 1)
                origin_text(&all[i], scene->cand_blocks, text);
            else
                place_text(&st->rank[i], text);
            snprintf(note, sizeof(note), "Phase %d : %s", last + 1, text);
            cand_add(app, &all[i], note, st->rank[i].out == 2);
        }
    free(all);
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

    free(scene->cands);
    scene->nb_cands = 0;
    scene->cand_blocks = 0;
    scene->cands = calloc(tour->nb_players + 1, sizeof(tour_cand_t));
    if (!scene->cands)
        return;
    for (int i = 0; i < tour->nb_players; i++)
        if (tournament_waiting(tour, tour->players[i]))
            cand_add(app, &(origin_t){ORIGIN_ENTRANT, scene->nb_cands + 1,
                tour->players[i]}, last >= 0 ? "Qualifié d'office" : "", 1);
    if (last >= 0)
        cands_before(app, last);
    tour_cands_places(app, tour->kind);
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

static int by_line(void const *a, void const *b)
{
    return ((tour_cand_t const *)a)->line - ((tour_cand_t const *)b)->line;
}

/*
** the format and the players planned by the template, if any: only they
** are checked, first, in the order of its placement
*/
static void planned(app_t *app, tourscene_t *scene)
{
    int *players = malloc((scene->tour->nb_players + 1) * sizeof(int));
    format_t fmt;
    tour_cand_t *cand = NULL;
    int nb = 0;

    if (players)
        nb = tournament_plan_next(app->lib, scene->tour, &fmt, players);
    if (nb > 0) {
        format_clear(&scene->fmt);
        scene->fmt = fmt;
        for (int i = 0; i < scene->nb_cands; i++) {
            cand = &scene->cands[i];
            cand->checked = 0;
            cand->line += nb;
            for (int k = 0; k < nb && !cand->checked; k++)
                if (players[k] == cand->origin.id) {
                    cand->checked = 1;
                    cand->line = k;
                }
        }
        qsort(scene->cands, scene->nb_cands, sizeof(tour_cand_t), &by_line);
    }
    free(players);
}

void tour_phase_start(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tournament_t const *tour = scene->tour;
    format_t const *from = NULL;

    preview_stop(app);
    scene->mode = TOUR_PHASE;
    format_set(&scene->fmt, format_builtin(0));
    if (tour->nb_phases > 0)
        format_set(&scene->fmt, &tour->phases[tour->nb_phases - 1].fmt);
    scene->fmt_ask = 0;
    scene->swap = -1;
    scene->anchor = -1;
    scene->navigate = 0;
    tour_phase_candidates(app);
    planned(app, scene);
    from = format_origin(app->lib, &scene->fmt);
    scene->fmt_pick = from ? from->id : INT_MAX;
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
** the last phase is played and another one is planned: "Continuer"
*/
int tour_can_follow(app_t *app)
{
    tourscene_t const *scene = app->tourscene;

    return scene->last_done && !scene->sim_running && tour_plan_left(app);
}

/*
** "Continuer": the next phase planned is launched and shown (in the
** keyboard mode if the last match was chosen with it), or its screen
** opens when it cannot be (it says why)
*/
void tour_phase_follow(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int navigate = scene->keep_navigate;

    if (!tour_can_follow(app))
        return;
    if (!tour_plan_launch(app))
        tour_phase_start(app);
    else if (navigate && stage_next(&scene->stage) >= 0)
        scene->navigate = 1;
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
** not shown as chosen once the type of the phase was changed; returns 1
** if the list changed
*/
static int format_row(app_t *app, format_t const *fmt, int nb)
{
    tourscene_t *scene = app->tourscene;
    float y = scroll_y(&scene->flist, nb * LIST_ROW);

    if (!scroll_seen(&scene->flist, y, 52))
        return 0;
    if (tour_choice(app, (float [4]){130, y, 610, 52}, fmt->name,
            scene->fmt_pick == fmt->id && scene->fmt.type == fmt->type)) {
        format_set(&scene->fmt, fmt);
        scene->fmt_pick = fmt->id;
        scene->fmt_ask = 0;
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
** for the players checked, right of "Sauvegarder le format": the parts the
** phase is cut into, when a swiss starts to qualify and to put out
*/
static void format_lines(app_t *app, tourscene_t const *scene, float y)
{
    format_t fmt = scene->fmt;
    int nb = tour_checked(scene);
    char line[192];
    char info[128];

    if (nb < 2)
        return;
    split_text(&fmt, nb, line);
    split_resolve(&fmt, nb);
    if (fmt.type == FMT_SWISS) {
        swiss_info(&fmt, 0, info);
        strcat(line, line[0] != '\0' ? "   -   " : "");
        strcat(line, info);
        swiss_info(&fmt, 1, info);
        widget_fit(app, info, (float [4]){680, y + 28, 20, 730}, &gray);
    }
    widget_fit(app, line, (float [4]){680, y, 20, 730}, &gray);
}

/*
** the editor of the free bracket was just opened: it writes where the
** players checked come from
*/
static void bracket_origins(app_t *app, tourscene_t *scene)
{
    origins_t origins = {malloc((scene->nb_cands + 1) * sizeof(origin_t)), 0,
        scene->cand_blocks};

    for (int i = 0; origins.list && i < scene->nb_cands; i++)
        if (scene->cands[i].checked)
            origins.list[origins.nb++] = scene->cands[i].origin;
    if (scene->tour->nb_phases > 0)
        tour_bedit_origins(app, &origins);
    free(origins.list);
}

static void bottom(app_t *app, tourscene_t *scene)
{
    float y = 840 + app->extra_h;
    float go[4] = {1430, y, 350, 56};
    char why[96];
    int ok = format_playable(&scene->fmt, tour_checked(scene), why);

    tour_format_save(app, &scene->fmt, (float [4]){130, y, 520, 56});
    if (app->wg->mode == WG_DRAW)
        format_lines(app, scene, y);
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
    if (scene->mode == TOUR_BEDIT) {
        bracket_origins(app, scene);
        return;
    }
    tour_players_view(app);
    bottom(app, scene);
    if (scene->mode == TOUR_PHASE && widget_back(app))
        tour_phase_leave(app);
}
