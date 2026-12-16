/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** creation of a tournament, left column: name, prize pool (the default
** one follows the players checked until it is typed), songs or artists, where
** the players come from (a ranking, or the VRS: how many invited, their
** regions checked on the right: tournament_regions.c), seeding, category
** of the games and their pool (checked on the right instead of the
** players); its first phase is then chosen (tournament_phase_new.c)
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

/*
** the creation left before, else the settings of the last tournament,
** else the default ones
*/
void tour_create_start(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tournament_t *draft = &scene->draft;

    memset(draft, 0, sizeof(tournament_t));
    snprintf(draft->name, TOURNEY_NAME, "Tournoi %d",
        app->lib->next_tournament > 0 ? app->lib->next_tournament : 1);
    draft->kind = app->arena.kind;
    draft->board = app->arena.board;
    draft->drawn = 1;
    draft->seeding = 1;
    scene->seed_cat = CAT_ALL;
    scene->pool_open = 0;
    scene->prize_focus = 0;
    scene->prize_typed = 0;
    scene->nb_regions = 0;
    scene->regions_open = 0;
    scene->phases_open = 0;
    tour_draft_plan_set(scene, NULL);
    for (int i = 0; i < MAX_CATEGORIES; i++)
        scene->pool[i] = i != CAT_ALL && i < app->lib->nb_cats
            && category_rated(app->lib, i);
    scene->mode = TOUR_CREATE;
    scene->creating = 1;
    scene->reset_ask = 0;
    if (tour_draft_back(app) || tour_draft_last(app))
        return;
    scene->quick = TIER_QUICK;
    tour_candidates(app);
    if (scene->quick > scene->nb_cands)
        scene->quick = scene->nb_cands;
}

/*
** a button showing its choice as "> name <"
*/
int tour_choice(app_t *app, float const *rect, char const *name, int on)
{
    char label[64];

    snprintf(label, sizeof(label), on ? "> %s <" : "%s", name);
    return widget_button(app, rect, label);
}

static void label(app_t *app, char const *text, float y)
{
    widget_text(app, text, (float [3]){130, y, 24}, &sfWhite);
}

/*
** the phases planned changed: players drawn by the tier are fitted to
** them, those chosen by hand stay, else the first seeds are checked, as
** many as the phases have players
*/
void tour_plan_checks(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tplan_t const *plan = &scene->draft_plan;

    if (plan->nb_phases > 0)
        scene->quick = plan_total(plan);
    if (scene->picked == PICKED_TIER)
        tour_tier_fit(scene);
    if (plan->nb_phases == 0 || scene->picked != PICKED_AUTO)
        return;
    scene->first_n = 1;
    tour_cands_no_entry(scene);
    if (scene->draft.board == BOARD_VRS) {
        tour_vrs_invite(app);
        return;
    }
    for (int i = 0; i < scene->nb_cands; i++)
        scene->cands[i].checked = i < plan_total(plan);
}

/*
** the rankings and playlists, then the VRS (between the last one and
** the first one)
*/
static int next_source(library_t *lib, int id, int step)
{
    board_t *board = board_by_id(lib, id);

    if (id == BOARD_VRS)
        return step > 0 ? lib->boards->id : previous_board(lib, NULL);
    if (step > 0)
        return board && !board->next ? BOARD_VRS : next_board(lib, board);
    return board == lib->boards ? BOARD_VRS : previous_board(lib, board);
}

/*
** from the VRS: how many invited (the same number as over the list),
** the regions shown on the right
*/
static void vrs_row(app_t *app, tourscene_t *scene)
{
    char text[32];

    tour_count_row(app, (float [4]){290, 422, 48, 52});
    if (scene->nb_regions > 0)
        snprintf(text, sizeof(text), "Régions : %d", scene->nb_regions);
    else
        snprintf(text, sizeof(text), "Régions : aucune");
    if (tour_choice(app, (float [4]){478, 422, 340, 52}, text,
            scene->regions_open)) {
        scene->regions_open = !scene->regions_open;
        scene->pool_open = 0;
        scene->phases_open = 0;
        scroll_jump(&scene->list, 0);
    }
}

/*
** the seeding by the VRS (or the mixed ranking, when "Classement VRS"
** shows it) goes with it, the Elo with a ranking
*/
void tour_source_seeding(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int vrs = scene->draft.board == BOARD_VRS;

    if (vrs && scene->draft.seeding != 0)
        scene->draft.seeding = app->lib->settings.vrs_mixed ? SEED_MIXED : 2;
    if (!vrs && scene->draft.seeding >= 2)
        scene->draft.seeding = 1;
    if (!vrs)
        scene->regions_open = 0;
}

/*
** the rankings and playlists, then the VRS
*/
static void source_name(app_t *app, int index, char *buf)
{
    board_t const *board = board_at(app->lib, index);

    snprintf(buf, PICK_NAME, "%s", board ? board->name : "VRS");
}

static void source_pick(app_t *app, tournament_t *draft, float const *rect)
{
    int nb = board_count(app->lib);
    int at = draft->board == BOARD_VRS ? nb
        : board_index(app->lib, draft->board);
    board_t const *board = board_at(app->lib, at);
    pick_t pick = {nb + 1, at, &source_name};

    at = widget_pick_list(app, rect, board ? board->name : "VRS", &pick);
    if (at >= 0)
        draft->board = at < nb ? board_at(app->lib, at)->id : BOARD_VRS;
}

/*
** kind and source change the players: the list is made again
*/
static void players(app_t *app, tournament_t *draft)
{
    int old[2] = {draft->kind, draft->board};

    label(app, "Participants", 280);
    if (tour_choice(app, (float [4]){130, 312, 240, 52}, "Musiques",
            draft->kind == KIND_SONG))
        draft->kind = KIND_SONG;
    if (tour_choice(app, (float [4]){390, 312, 240, 52}, "Artistes",
            draft->kind == KIND_ARTIST))
        draft->kind = KIND_ARTIST;
    label(app, "Tirés de", 390);
    if (widget_button(app, (float [4]){130, 422, 52, 52}, "<"))
        draft->board = next_source(app->lib, draft->board, -1);
    if (old[1] == BOARD_VRS) {
        source_pick(app, draft, (float [4]){190, 422, 94, 52});
        vrs_row(app, app->tourscene);
    } else
        source_pick(app, draft, (float [4]){190, 422, 640, 52});
    if (widget_button(app, (float [4]){838, 422, 52, 52}, ">"))
        draft->board = next_source(app->lib, draft->board, 1);
    if (old[0] != (int)draft->kind || old[1] != draft->board) {
        tour_source_seeding(app);
        tour_candidates(app);
        tour_plan_checks(app);
    }
}

static int pool_count(tourscene_t const *scene)
{
    int nb = 0;

    for (int i = 0; i < MAX_CATEGORIES; i++)
        nb += scene->pool[i];
    return nb;
}

/*
** drawn in the pool (its categories checked on the right) or always
** "Tout confondu"
*/
static void games(app_t *app, tourscene_t *scene)
{
    tournament_t *draft = &scene->draft;
    char line[64];

    label(app, "Catégorie des manches", 610);
    if (tour_choice(app, (float [4]){130, 642, 340, 52}, "Tirée au hasard",
            draft->drawn))
        draft->drawn = 1;
    if (tour_choice(app, (float [4]){490, 642, 340, 52}, "Tout confondu",
            !draft->drawn)) {
        draft->drawn = 0;
        scene->pool_open = 0;
    }
    if (!draft->drawn)
        return;
    snprintf(line, sizeof(line), "Pool : %d catégorie%s", pool_count(scene),
        pool_count(scene) > 1 ? "s" : "");
    if (tour_choice(app, (float [4]){130, 714, 400, 52}, line,
            scene->pool_open)) {
        scene->pool_open = !scene->pool_open;
        scene->regions_open = 0;
        scene->phases_open = 0;
        scroll_jump(&scene->list, 0);
    }
}

/*
** the categories in their order, then TOTAL
*/
int tour_next_category(library_t const *lib, int category, int step)
{
    int nb = lib->nb_cats + 1;
    int pos = lib->nb_cats;

    for (int i = 0; i < lib->nb_cats; i++)
        if (stat_at(lib, i) == category)
            pos = i;
    pos = (pos + step + nb) % nb;
    return pos == lib->nb_cats ? CAT_TOTAL : stat_at(lib, pos);
}

/*
** the categories in the order of tour_next_category, TOTAL first
*/
static int category_of(library_t const *lib, int index)
{
    int cat = CAT_TOTAL;

    for (int i = 0; i < index; i++)
        cat = tour_next_category(lib, cat, 1);
    return cat;
}

static void category_pick_name(app_t *app, int index, char *buf)
{
    snprintf(buf, PICK_NAME, "%s", category_name(app->lib,
        category_of(app->lib, index)));
}

/*
** the category cat shown in rect, a click lists them; returns the one
** chosen (cat if none)
*/
int tour_category_pick(app_t *app, float const *rect, int cat)
{
    pick_t pick = {app->lib->nb_cats + 1, 0, &category_pick_name};
    int chosen = 0;

    while (pick.current < pick.nb
        && category_of(app->lib, pick.current) != cat)
        pick.current++;
    chosen = widget_pick_list(app, rect, category_name(app->lib, cat), &pick);
    return chosen >= 0 ? category_of(app->lib, chosen) : cat;
}

/*
** by the Elo of a category (players from a ranking) or the points (from
** the VRS, or the mixed scores), or at random
*/
static void seeding(app_t *app, tourscene_t *scene)
{
    int old[2] = {scene->draft.seeding, scene->seed_cat};
    int vrs = scene->draft.board == BOARD_VRS;
    int mixed = vrs && app->lib->settings.vrs_mixed;

    label(app, "Têtes de série", 500);
    if (tour_choice(app, (float [4]){130, 532, 140, 52}, mixed ? "Mixte"
            : vrs ? "VRS" : "Elo", scene->draft.seeding))
        scene->draft.seeding = mixed ? SEED_MIXED : vrs ? 2 : 1;
    if (tour_choice(app, (float [4]){290, 532, 200, 52}, "Au hasard",
            !scene->draft.seeding))
        scene->draft.seeding = 0;
    if (scene->draft.seeding == 1) {
        if (widget_button(app, (float [4]){520, 532, 52, 52}, "<"))
            scene->seed_cat = tour_next_category(app->lib,
                scene->seed_cat, -1);
        scene->seed_cat = tour_category_pick(app, (float [4]){576, 532, 256,
            52}, scene->seed_cat);
        if (widget_button(app, (float [4]){838, 532, 52, 52}, ">"))
            scene->seed_cat = tour_next_category(app->lib,
                scene->seed_cat, 1);
    }
    if (old[0] != scene->draft.seeding || old[1] != scene->seed_cat)
        tour_candidates_again(app);
}

/*
** the template after (1) or before (-1) the one chosen, "Aucun" (0)
** between the last one and the first one
*/
static int next_plan(library_t const *lib, int id, int step)
{
    int ids[1024];
    int nb = 1;
    int at = 0;

    ids[0] = 0;
    for (tplan_t const *plan = lib->plans; plan && nb < 1024;
        plan = plan->next) {
        at = plan->id == id ? nb : at;
        ids[nb] = plan->id;
        nb++;
    }
    return ids[(at + step + nb) % nb];
}

static void plan_name(app_t *app, int index, char *buf)
{
    tplan_t const *plan = app->lib->plans;

    for (int i = 1; plan && i < index; i++)
        plan = plan->next;
    snprintf(buf, PICK_NAME, "%s", index == 0 || !plan ? "aucun"
        : plan->name);
}

static int plan_pick(app_t *app, int id, char const *shown)
{
    pick_t pick = {1, 0, &plan_name};
    int chosen = 0;

    for (tplan_t const *plan = app->lib->plans; plan; plan = plan->next) {
        if (plan->id == id)
            pick.current = pick.nb;
        pick.nb++;
    }
    chosen = widget_pick_list(app, (float [4]){190, 786, 330, 52}, shown,
        &pick);
    if (chosen <= 0)
        return chosen == 0 ? 0 : id;
    return next_plan(app->lib, 0, chosen);
}

/*
** "Phases : N" opens them on the right
*/
static void phases_button(app_t *app, tourscene_t *scene)
{
    char line[32];

    snprintf(line, sizeof(line), "Phases : %d", scene->draft_plan.nb_phases);
    if (tour_choice(app, (float [4]){600, 786, 290, 52}, line,
            scene->phases_open)) {
        scene->phases_open = !scene->phases_open;
        scene->pool_open = 0;
        scene->regions_open = 0;
        scene->draft_phase = -1;
    }
}

/*
** a template chosen gives its phases (a copy, changed freely)
*/
static void plan_row(app_t *app, tourscene_t *scene)
{
    tplan_t const *plan = plan_by_id(app->lib, scene->draft.plan);
    int old = scene->draft.plan;
    char line[TOURNEY_NAME + 16];

    phases_button(app, scene);
    if (!app->lib->plans)
        return;
    snprintf(line, sizeof(line), "Modèle : %s", plan ? plan->name : "aucun");
    if (widget_button(app, (float [4]){130, 786, 52, 52}, "<"))
        scene->draft.plan = next_plan(app->lib, scene->draft.plan, -1);
    scene->draft.plan = plan_pick(app, scene->draft.plan, line);
    if (widget_button(app, (float [4]){526, 786, 52, 52}, ">"))
        scene->draft.plan = next_plan(app->lib, scene->draft.plan, 1);
    if (old == scene->draft.plan)
        return;
    tour_draft_plan_set(scene, plan_by_id(app->lib, scene->draft.plan));
    tour_plan_checks(app);
}

/*
** each phase planned has 2 players at least (the editor says which one)
*/
static int sizes_ok(tplan_t const *plan)
{
    int *players = malloc((2 * plan->nb_phases + 1) * sizeof(int));
    int ok = players && plan_sizes(plan, players, players
        + plan->nb_phases) < 0;

    free(players);
    return ok;
}

/*
** with phases planned, as many players checked as they have
*/
static int count_ok(app_t *app, tourscene_t *scene, int nb, float y)
{
    tplan_t const *plan = &scene->draft_plan;
    char line[48];

    if (plan->nb_phases > 0 && !sizes_ok(plan))
        return 0;
    if (plan->nb_phases == 0 || plan_total(plan) == nb)
        return 1;
    snprintf(line, sizeof(line), "%d / %d joueurs", nb, plan_total(plan));
    widget_text(app, line, (float [3]){1430, y - 34, 20}, &gray);
    return 0;
}

static void bottom(app_t *app, tourscene_t *scene)
{
    float y = 840 + app->extra_h;
    float create[4] = {1430, y, 350, 56};
    int nb = tour_checked(scene);

    if (!count_ok(app, scene, nb, y) || nb < 2) {
        if (app->wg->mode == WG_DRAW)
            widget_icon(app, (float [4]){create[0] + 8, y + 4, 48, 48},
                ICON_CHECK, ICON_DIM);
        widget_text(app, "Créer le tournoi", (float [3]){create[0] + 70,
            y + 14, 24}, &gray);
        return;
    }
    if (widget_icon_button(app, create, ICON_CHECK, "Créer le tournoi"))
        tour_create_done(app);
}

static void tier_pick_name(app_t *app, int index, char *buf)
{
    (void)app;
    snprintf(buf, PICK_NAME, "%s", index > 0 ? tier_name(index) : "aucun");
}

/*
** "< S >", "aucun" between D and S; players already drawn follow it
*/
static void tier_row(app_t *app, tournament_t *draft)
{
    int old = draft->tier;
    char const *name = draft->tier > 0 ? tier_name(draft->tier) : "aucun";
    pick_t pick = {NB_TOUR_TIERS + 1, draft->tier, &tier_pick_name};
    int chosen = 0;

    widget_text(app, "Tier", (float [3]){690, 280, 24}, &sfWhite);
    if (widget_button(app, (float [4]){690, 312, 52, 52}, "<"))
        draft->tier = (draft->tier + NB_TOUR_TIERS) % (NB_TOUR_TIERS + 1);
    chosen = widget_pick_list(app, (float [4]){746, 312, 88, 52}, name,
        &pick);
    if (chosen >= 0)
        draft->tier = chosen;
    if (widget_button(app, (float [4]){838, 312, 52, 52}, ">"))
        draft->tier = (draft->tier + 1) % (NB_TOUR_TIERS + 1);
    if (old != draft->tier && app->tourscene->picked == PICKED_TIER)
        tour_tier_fit(app->tourscene);
}

/*
** name and prize pool: a click gives the keys to one of them
*/
static void fields(app_t *app, tourscene_t *scene)
{
    int free_keys = !app->search.focus && !scene->fmt_saving;

    if (!scene->prize_typed)
        snprintf(scene->prize, sizeof(scene->prize), "%ld",
            (long)VRS_PRIZE_PER_PLAYER * tour_checked(scene));
    label(app, "Nom", 180);
    if (widget_field(app, (float [4]){130, 212, 540, 52}, scene->draft.name,
            free_keys && !scene->prize_focus))
        scene->prize_focus = 0;
    widget_text(app, "Dotation ($)", (float [3]){690, 180, 24}, &sfWhite);
    if (widget_field(app, (float [4]){690, 212, 200, 52}, scene->prize,
            free_keys && scene->prize_focus))
        scene->prize_focus = 1;
}

/*
** the prize pool only takes digits (and the keys under 32: backspace,
** Ctrl + A / C / X / V)
*/
void tour_create_text(app_t *app, sfUint32 code)
{
    tourscene_t *scene = app->tourscene;

    if (!scene->prize_focus) {
        text_input_n(app, scene->draft.name, TOURNEY_NAME, code);
        return;
    }
    if (code >= 32 && (code < '0' || code > '9'))
        return;
    text_input_n(app, scene->prize, sizeof(scene->prize), code);
    scene->prize_typed = 1;
}

/*
** Escape or the arrow: the settings of a phase, the column open on the
** right, then the list of the tournaments
*/
void tour_create_back(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    if (scene->phases_open && scene->draft_phase >= 0 && scene->place_open) {
        scene->place_open = 0;
        return;
    }
    if (scene->phases_open && scene->draft_phase >= 0) {
        scene->draft_phase = -1;
        return;
    }
    if (!scene->phases_open && !scene->regions_open && !scene->pool_open) {
        tour_back_to_list(app);
        return;
    }
    scene->phases_open = 0;
    scene->regions_open = 0;
    scene->pool_open = 0;
    scroll_jump(&scene->list, 0);
}

/*
** the settings of the last tournament again, asked twice
*/
static void reset_button(app_t *app, tourscene_t *scene)
{
    if (!scene->reset_ask) {
        scene->reset_ask = widget_icon_tip(app, (float [4]){440, 112, 48,
            48}, ICON_UNDO, "Réinitialiser");
        return;
    }
    if (!widget_button(app, (float [4]){440, 112, 300, 52},
            "Tout réinitialiser")) {
        if (app->wg->mode == WG_CLICK)
            scene->reset_ask = 0;
        return;
    }
    scene->creating = 0;
    tour_create_start(app);
    app->wg->mode = WG_IDLE;
}

void tour_create_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    widget_text(app, "Nouveau tournoi", (float [3]){130, 115, 40},
        &sfWhite);
    reset_button(app, scene);
    fields(app, scene);
    players(app, &scene->draft);
    tier_row(app, &scene->draft);
    seeding(app, scene);
    games(app, scene);
    plan_row(app, scene);
    if (scene->phases_open)
        tour_create_phases_view(app);
    else if (scene->regions_open)
        tour_regions_view(app);
    else if (scene->pool_open)
        tour_pool_view(app);
    else
        tour_players_view(app);
    bottom(app, scene);
    if (app->tourscene->mode == TOUR_CREATE && widget_back(app))
        tour_create_back(app);
}
