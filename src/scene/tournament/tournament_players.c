/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** creation of a tournament, right column: who may play (the songs or
** artists of the chosen ranking or playlist), all checked at first, in
** the order of the seeds, with their places in the VRS; two clicks on
** seeds swap them
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

static int by_rating(void const *a, void const *b)
{
    double left = ((tour_cand_t const *)a)->rank.rating;
    double right = ((tour_cand_t const *)b)->rank.rating;

    if (left == right)
        return 0;
    return left < right ? 1 : -1;
}

static void shuffle(tour_cand_t *cands, int nb)
{
    tour_cand_t tmp;
    int other = 0;

    for (int i = nb - 1; i > 0; i--) {
        other = rand() % (i + 1);
        tmp = cands[i];
        cands[i] = cands[other];
        cands[other] = tmp;
    }
}

/*
** the place of each one in the VRS of today, whatever they come from
*/
void tour_cands_places(app_t *app, elo_kind_t kind)
{
    tourscene_t *scene = app->tourscene;
    vrs_t *vrs = NULL;
    int nb = vrs_build(app->lib, kind, &vrs);
    vrs_t const *found = NULL;

    for (int i = 0; i < scene->nb_cands; i++) {
        found = nb > 0 ? vrs_find(vrs, nb, rank_id(&scene->cands[i].rank))
            : NULL;
        scene->cands[i].place = found ? found->place : 0;
        if (nb <= 0)
            scene->cands[i].place = -1;
    }
    free(vrs);
}

/*
** made again when the kind or the source changes; seeded by a flaw, the one who has less of it comes first
*/
void tour_candidates(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    arena_t arena = {scene->draft.kind, scene->draft.board, scene->seed_cat};
    pool_t pool = {NULL, 0};
    int flaw = 0;

    free(scene->cands);
    scene->cands = NULL;
    scene->nb_cands = 0;
    scene->swap = -1;
    scene->anchor = -1;
    scene->picked = PICKED_AUTO;
    scene->first_n = 0;
    scroll_jump(&scene->list, 0);
    if (arena.board == BOARD_VRS) {
        tour_vrs_candidates(app);
        tour_cands_places(app, arena.kind);
        return;
    }
    if (!board_by_id(app->lib, arena.board)) {
        arena.board = BOARD_GENERAL;
        scene->draft.board = BOARD_GENERAL;
    }
    flaw = scene->seed_cat != CAT_ALL && scene->seed_cat < app->lib->nb_cats
        && category_flaw(app->lib, arena.board, scene->seed_cat);
    pool_build(app->lib, &arena, &pool);
    scene->cands = calloc(pool.nb + 1, sizeof(tour_cand_t));
    for (int i = 0; scene->cands && i < pool.nb; i++) {
        scene->cands[i].rank = pool.items[i];
        elo_score(app->lib, &arena, &scene->cands[i].rank);
        if (flaw)
            scene->cands[i].rank.rating = 2 * ELO_START
                - scene->cands[i].rank.rating;
        scene->cands[i].checked = 1;
        scene->cands[i].vrs = -1;
    }
    scene->nb_cands = scene->cands ? pool.nb : 0;
    free(pool.items);
    tour_cands_places(app, arena.kind);
    tour_cands_order(scene, scene->draft.seeding);
}

/*
** made again when only the seeding changes: the same players stay checked
*/
void tour_candidates_again(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tour_cand_t *old = scene->cands;
    int nb = scene->nb_cands;
    picked_t picked = scene->picked;
    int first_n = scene->first_n;
    tour_cand_t *cand = NULL;

    scene->cands = NULL;
    tour_candidates(app);
    for (int i = 0; i < scene->nb_cands; i++) {
        cand = &scene->cands[i];
        for (int k = 0; k < nb; k++)
            if (rank_id(&old[k].rank) == rank_id(&cand->rank)) {
                cand->checked = old[k].checked;
                cand->entry = old[k].entry;
                cand->strength = old[k].strength;
                cand->luck = old[k].luck;
                break;
            }
    }
    free(old);
    scene->picked = picked;
    scene->first_n = first_n;
    tour_cands_by_entry(scene);
}

/*
** those drawn for a later phase first, the order kept within each phase;
** only the places of the drawn players are used again (they keep their
** places in the list, the others do not move)
*/
void tour_cands_by_entry(tourscene_t *scene)
{
    tour_cand_t *sorted = malloc((scene->nb_cands + 1) * sizeof(tour_cand_t));
    int last = 0;
    int nb = 0;
    int slot = 0;

    if (!sorted)
        return;
    for (int i = 0; i < scene->nb_cands; i++)
        if (scene->cands[i].entry > last)
            last = scene->cands[i].entry;
    for (int entry = last; entry > 0; entry--)
        for (int i = 0; i < scene->nb_cands; i++)
            if (scene->cands[i].entry == entry) {
                sorted[nb] = scene->cands[i];
                nb++;
            }
    for (int i = 0; i < scene->nb_cands && slot < nb; i++)
        if (scene->cands[i].entry > 0) {
            scene->cands[i] = sorted[slot];
            slot++;
        }
    free(sorted);
}

/*
** elo : 1 by their rating (best first: their Elo, or their VRS points),
** 0 at random; those drawn for a later phase stay first
*/
void tour_cands_order(tourscene_t *scene, int elo)
{
    scene->swap = -1;
    if (elo)
        qsort(scene->cands, scene->nb_cands, sizeof(tour_cand_t), &by_rating);
    else
        shuffle(scene->cands, scene->nb_cands);
    tour_cands_by_entry(scene);
}

static int by_standings(void const *a, void const *b)
{
    origin_t const *left = &((tour_cand_t const *)a)->origin;
    origin_t const *right = &((tour_cand_t const *)b)->origin;

    if ((left->from == ORIGIN_ENTRANT) != (right->from == ORIGIN_ENTRANT))
        return left->from == ORIGIN_ENTRANT ? -1 : 1;
    return ((tour_cand_t const *)a)->standing
        - ((tour_cand_t const *)b)->standing;
}

static int by_group(void const *a, void const *b)
{
    origin_t const *left = &((tour_cand_t const *)a)->origin;
    origin_t const *right = &((tour_cand_t const *)b)->origin;

    if ((left->from == ORIGIN_ENTRANT) != (right->from == ORIGIN_ENTRANT))
        return left->from == ORIGIN_ENTRANT ? -1 : 1;
    if (left->pos != right->pos)
        return left->pos - right->pos;
    return left->from - right->from;
}

/*
** a phase being added: by the standings of the phase before, or (group =
** 1) the first of each group, then the second ones...
*/
void tour_cands_results(tourscene_t *scene, int group)
{
    scene->swap = -1;
    qsort(scene->cands, scene->nb_cands, sizeof(tour_cand_t), group
        ? &by_group : &by_standings);
}

/*
** no player drawn for a phase any more
*/
void tour_cands_no_entry(tourscene_t *scene)
{
    for (int i = 0; i < scene->nb_cands; i++)
        scene->cands[i].entry = 0;
}

int tour_checked(tourscene_t const *scene)
{
    int nb = 0;

    for (int i = 0; i < scene->nb_cands; i++)
        nb += scene->cands[i].checked;
    return nb;
}

/*
** players wanted in the tournament being created: those of its phases
** planned, else scene->quick (from the VRS it follows the players checked
** by hand, not when "Aucun" was clicked)
*/
int tour_count(tourscene_t const *scene)
{
    int nb = scene->draft_plan.nb_phases > 0
        ? plan_total(&scene->draft_plan) : scene->quick;

    return nb > scene->nb_cands ? scene->nb_cands : nb;
}

/*
** players chosen by hand: the last seeds are unchecked, or the best ones
** left are checked, until there are as many as wanted
*/
static void hand_fit(tourscene_t *scene)
{
    int more = tour_count(scene) - tour_checked(scene);
    int best = 0;

    for (int i = scene->nb_cands - 1; i >= 0 && more < 0; i--)
        if (scene->cands[i].checked) {
            scene->cands[i].checked = 0;
            scene->cands[i].entry = 0;
            more++;
        }
    for (; more > 0; more--) {
        best = -1;
        for (int i = 0; i < scene->nb_cands; i++)
            if (!scene->cands[i].checked && (best < 0
                || scene->cands[i].rank.rating
                > scene->cands[best].rank.rating))
                best = i;
        if (best < 0)
            return;
        scene->cands[best].checked = 1;
    }
}

/*
** the only way to change it: the first phase planned takes the
** difference, the players follow as they were chosen (from a ranking
** without phases planned, only a draw follows)
*/
static void count_set(app_t *app, int nb)
{
    tourscene_t *scene = app->tourscene;
    tplan_t *plan = &scene->draft_plan;

    scene->quick = nb;
    if (plan->nb_phases > 0)
        plan->phases[0].entrants += nb - plan_total(plan);
    if (scene->picked == PICKED_HAND) {
        if (plan->nb_phases > 0 || scene->draft.board == BOARD_VRS)
            hand_fit(scene);
    } else if (plan->nb_phases > 0 || scene->picked == PICKED_TIER) {
        tour_plan_checks(app);
    } else if (scene->draft.board == BOARD_VRS) {
        tour_cands_no_entry(scene);
        tour_vrs_invite(app);
    }
}

/*
** "- N +" from rect (the place of "-"), next to the VRS and over the list
*/
void tour_count_row(app_t *app, float const *rect)
{
    tourscene_t *scene = app->tourscene;
    tplan_t const *plan = &scene->draft_plan;
    int least = plan->nb_phases > 0 ? plan_total(plan)
        - plan->phases[0].entrants + 2 : 2;
    int nb = tour_count(scene);
    int typed = 0;

    if (widget_button(app, rect, "-") && nb > least)
        count_set(app, nb - 1);
    typed = widget_pick_number(app, (float [4]){rect[0] + 50, rect[1], 66,
        rect[3]}, nb, least, scene->nb_cands);
    if (typed >= least)
        count_set(app, typed);
    if (widget_button(app, (float [4]){rect[0] + 120, rect[1], rect[2],
            rect[3]}, "+") && nb < scene->nb_cands)
        count_set(app, nb + 1);
}

static int shown(app_t *app, rank_t const *rank)
{
    if (rank->song)
        return search_song(app, rank->song);
    return search_text(app, rank_name(rank));
}

/*
** the first click on a seed keeps it (framed), the second swaps them
*/
static void seed_click(tourscene_t *scene, int i)
{
    tour_cand_t tmp;

    if (scene->swap < 0 || scene->swap >= scene->nb_cands) {
        scene->swap = i;
        return;
    }
    tmp = scene->cands[i];
    scene->cands[i] = scene->cands[scene->swap];
    scene->cands[scene->swap] = tmp;
    scene->swap = -1;
}

/*
** Shift + click on a box gives the rows from the last one clicked to it
** the same state
*/
static void check_click(tourscene_t *scene, int i)
{
    int on = !scene->cands[i].checked;
    int from = scene->anchor < i ? scene->anchor : i;
    int to = scene->anchor < i ? i : scene->anchor;

    if (!(sfKeyboard_isKeyPressed(sfKeyLShift)
            || sfKeyboard_isKeyPressed(sfKeyRShift))
        || scene->anchor < 0 || scene->anchor >= scene->nb_cands) {
        from = i;
        to = i;
    }
    for (int k = from; k <= to; k++)
        scene->cands[k].checked = on;
    scene->anchor = i;
    scene->swap = -1;
    scene->picked = PICKED_HAND;
    if (scene->mode == TOUR_CREATE && scene->draft.board == BOARD_VRS
        && tour_checked(scene) >= 2)
        scene->quick = tour_checked(scene);
}

/*
** "VRS 12" after the seed; returns the width it takes (0 without a VRS)
*/
static float place_draw(app_t *app, tour_cand_t const *cand, float y)
{
    char text[16] = "VRS -";

    if (cand->place < 0)
        return 0;
    if (cand->place > 0)
        snprintf(text, sizeof(text), "VRS %d", cand->place);
    widget_text(app, text, (float [3]){1100, y + 12, 20}, &gray);
    return 100;
}

static void row(app_t *app, int i, int seed, float y)
{
    tourscene_t *scene = app->tourscene;
    tour_cand_t *cand = &scene->cands[i];
    float number[4] = {1010, y, 76, 48};
    float line[4] = {1100, y, cand->note[0] ? 450 : 670, 48};
    float left = place_draw(app, cand, y);
    char text[16];

    line[0] += left;
    line[2] -= left;
    if (widget_icon(app, (float [4]){960, y + 4, 40, 40}, ICON_CHECK,
            cand->checked ? ICON_FILLED : ICON_DIM))
        check_click(scene, i);
    if (cand->note[0])
        widget_fit(app, cand->note, (float [4]){1565, y + 12, 20, 205},
            &gray);
    snprintf(text, sizeof(text), "%d", seed);
    if (cand->checked && widget_button(app, number, text))
        seed_click(scene, i);
    if (cand->checked && scene->swap == i && app->wg->mode == WG_DRAW) {
        widget_box(app, number, 1);
        widget_text(app, text, (float [3]){number[0] + 12, y + 10, 24},
            &sfWhite);
    }
    widget_rank(app, &cand->rank, line, cand->checked ? &sfWhite : &gray);
    if (app->wg->mode == WG_DRAW && mouse_in_rect(app, line))
        scene->hover = cand->rank;
}

static void rows(app_t *app, tourscene_t *scene, float top)
{
    float area[4] = {950, top, 840, CONTENT_BOTTOM + app->extra_h - top};
    int seed = 0;
    int nb = 0;
    float y = 0;

    for (int i = 0; i < scene->nb_cands; i++)
        nb += shown(app, &scene->cands[i].rank);
    scroll_frame(&scene->list, area, nb * 56);
    scroll_bar_draw(app, &scene->list);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    nb = 0;
    for (int i = 0; i < scene->nb_cands; i++) {
        seed += scene->cands[i].checked;
        if (!shown(app, &scene->cands[i].rank))
            continue;
        y = scroll_y(&scene->list, nb * 56);
        nb++;
        if (scroll_seen(&scene->list, y, 48))
            row(app, i, seed, y);
    }
    scroll_rows_end(app);
}

static void check_all(tourscene_t *scene, int on)
{
    scene->picked = PICKED_HAND;
    tour_cands_no_entry(scene);
    for (int i = 0; i < scene->nb_cands; i++)
        scene->cands[i].checked = on;
    if (on && scene->mode == TOUR_CREATE && scene->draft.board == BOARD_VRS)
        scene->quick = scene->nb_cands;
}

/*
** first : 1 for the N first rows, 0 for the N last ones (the others
** are not checked)
*/
static void check_part(tourscene_t *scene, int first)
{
    tour_cands_no_entry(scene);
    for (int i = 0; i < scene->nb_cands; i++)
        scene->cands[i].checked = first ? i < scene->quick
            : i >= scene->nb_cands - scene->quick;
    scene->swap = -1;
}

/*
** N of a phase being added
*/
static void quick_count(app_t *app, tourscene_t *scene, float y)
{
    int typed = 0;

    if (scene->quick > scene->nb_cands)
        scene->quick = scene->nb_cands;
    if (widget_button(app, (float [4]){960, y, 48, 48}, "-")
        && scene->quick > 2)
        scene->quick--;
    typed = widget_pick_number(app, (float [4]){1010, y, 66, 48},
        scene->quick, 2, scene->nb_cands);
    if (typed >= 0)
        scene->quick = typed;
    if (widget_button(app, (float [4]){1080, y, 48, 48}, "+")
        && scene->quick < scene->nb_cands)
        scene->quick++;
}

/*
** a tournament being created: N players by its tier
*/
static void tier_rows(app_t *app, tourscene_t *scene)
{
    float rect[4] = {1145, 236, 300, 48};

    tour_count_row(app, (float [4]){960, 236, 48, 48});
    if (!tour_has_tier(scene)) {
        if (app->wg->mode == WG_DRAW)
            widget_box(app, rect, 0);
        widget_text(app, "Selon le tier", (float [3]){rect[0] + 70,
            rect[1] + 10, 24}, &gray);
        return;
    }
    if (widget_button(app, rect, "Selon le tier"))
        tour_check_tier(app, scene);
}

/*
** a phase being added: N first or last rows, order by Elo, at
** random or by the results of the phase before
*/
static void quick_rows(app_t *app, tourscene_t *scene)
{
    quick_count(app, scene, 244);
    if (widget_button(app, (float [4]){1145, 244, 300, 48}, "Les N premiers"))
        check_part(scene, 1);
    if (widget_button(app, (float [4]){1460, 244, 300, 48}, "Les N derniers"))
        check_part(scene, 0);
    widget_text(app, "Ordre :", (float [3]){960, 316, 22}, &gray);
    if (widget_button(app, (float [4]){1050, 306, 80, 44}, "Elo"))
        tour_cands_order(scene, 1);
    if (widget_button(app, (float [4]){1140, 306, 150, 44}, "Au hasard"))
        tour_cands_order(scene, 0);
    if (scene->tour->nb_phases > 0 && widget_button(app, (float [4]){1300,
            306, 165, 44}, "Classement"))
        tour_cands_results(scene, 0);
    if (scene->cand_blocks > 1 && widget_button(app, (float [4]){1475, 306,
            165, 44}, "Par groupe"))
        tour_cands_results(scene, 1);
}

void tour_players_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int phase = scene->mode == TOUR_PHASE;
    float y = phase ? 370 : 250;
    char line[64];

    search_field(app, (float [4]){960, 180, 420, 52});
    if (widget_button(app, (float [4]){1400, 180, 190, 52}, "Tout cocher"))
        check_all(scene, 1);
    if (widget_button(app, (float [4]){1610, 180, 170, 52}, "Aucun"))
        check_all(scene, 0);
    if (phase)
        quick_rows(app, scene);
    else
        tier_rows(app, scene);
    snprintf(line, sizeof(line), "%d / %d", tour_checked(scene),
        scene->nb_cands);
    widget_text(app, line, (float [3]){phase ? 1660 : 1470, phase ? 316
        : y, 22}, &gray);
    widget_text(app, "Deux numéros : échange   Maj + clic : plusieurs",
        (float [3]){960, phase ? y : 286, 20}, &gray);
    rows(app, scene, phase ? y + 40 : 320);
}

/*
** the first players checked by the phases planned, never drawn since:
** drawn by the tier now (not with regions, whose quotas come from the
** VRS); returns 0 if the phases no longer have their players
*/
static int tier_redraw(app_t *app, tourscene_t *scene)
{
    if (!scene->first_n || scene->picked != PICKED_AUTO
        || !tour_has_tier(scene) || scene->nb_regions > 0)
        return 1;
    tour_check_tier(app, scene);
    return tour_checked(scene) == plan_total(&scene->draft_plan);
}

/*
** the checked ones become the players, in the order of the seeds; its
** first phase is chosen next (launched at once with phases planned)
*/
void tour_create_done(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    library_t *lib = app->lib;
    tournament_t *tour = NULL;
    tour_cand_t const *cand = NULL;
    int by_vrs = 0;

    if (!tier_redraw(app, scene))
        return;
    tour = tournament_add(lib, lib->next_tournament > 0
        ? lib->next_tournament : 1, 1);
    if (!tour)
        return;
    memcpy(tour->name, scene->draft.name, TOURNEY_NAME);
    if (tour->name[0] == '\0')
        snprintf(tour->name, TOURNEY_NAME, "Tournoi %d", tour->id);
    tour->kind = scene->draft.kind;
    tour->board = scene->draft.board;
    tour->drawn = scene->draft.drawn;
    for (int i = 0; tour->drawn && i < MAX_CATEGORIES; i++)
        if (scene->pool[i] && i < lib->nb_cats) {
            snprintf(tour->pool[tour->nb_pool], CAT_NAME_LEN, "%s",
                category_name(lib, i));
            tour->nb_pool++;
        }
    tour->seeding = scene->draft.seeding;
    snprintf(tour->seed_cat, CAT_NAME_LEN, "%s",
        category_name(lib, scene->seed_cat));
    tour->created = time(NULL);
    tour->plan = plan_by_id(lib, scene->draft.plan) ? scene->draft.plan : 0;
    if (plan_copy(&tour->planned, &scene->draft_plan) == 84)
        plan_phases_free(&tour->planned);
    tour_draft_plan_set(scene, NULL);
    scene->creating = 0;
    tour->prize = atol(scene->prize);
    tour->tier = scene->draft.tier;
    for (int i = 0; i < scene->nb_cands; i++) {
        cand = &scene->cands[i];
        by_vrs = cand->vrs >= 0 && scene->invited
            && scene->invited[cand->vrs];
        if (cand->checked)
            tournament_player_add(tour, rank_id(&cand->rank), by_vrs
                ? ENTRY_VRS : ENTRY_INVITED, by_vrs
                ? scene->region_of[cand->vrs] : REGION_NONE);
    }
    db_save_tournaments(lib);
    if (tour_open(app, tour) == 0 && !tour_plan_launch(app))
        tour_phase_start(app);
}
