/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** settings of a tournament being created: left without launching it, they
** are kept with its players until the app closes (app->tour_draft); else a
** new one takes those of the last tournament created (its players are
** chosen again, it has its own name)
*/

#include "mp3player.h"

void tour_draft_drop(app_t *app)
{
    tour_draft_t *kept = &app->tour_draft;

    plan_phases_free(&kept->plan);
    free(kept->cands);
    free(kept->ids);
    memset(kept, 0, sizeof(tour_draft_t));
}

/*
** the categories are kept by name: their indices move when one is removed
*/
static void keep_pool(app_t *app, tourscene_t const *scene,
    tournament_t *draft)
{
    draft->nb_pool = 0;
    for (int i = 0; i < app->lib->nb_cats; i++)
        if (scene->pool[i]) {
            snprintf(draft->pool[draft->nb_pool], CAT_NAME_LEN, "%s",
                category_name(app->lib, i));
            draft->nb_pool++;
        }
    snprintf(draft->seed_cat, CAT_NAME_LEN, "%s",
        category_name(app->lib, scene->seed_cat));
}

/*
** the creation is left: its phases planned and its players go to the app
** (the ids apart: a song may be gone when it is shown again)
*/
void tour_draft_keep(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tour_draft_t *kept = &app->tour_draft;

    if (!scene->creating)
        return;
    scene->creating = 0;
    tour_draft_drop(app);
    kept->ids = malloc((scene->nb_cands + 1) * sizeof(int));
    if (!kept->ids)
        return;
    for (int i = 0; i < scene->nb_cands; i++)
        kept->ids[i] = rank_id(&scene->cands[i].rank);
    kept->set = 1;
    kept->draft = scene->draft;
    keep_pool(app, scene, &kept->draft);
    kept->cands = scene->cands;
    kept->nb = scene->nb_cands;
    scene->cands = NULL;
    scene->nb_cands = 0;
    kept->plan = scene->draft_plan;
    memset(&scene->draft_plan, 0, sizeof(tplan_t));
    memcpy(kept->prize, scene->prize, sizeof(kept->prize));
    kept->prize_typed = scene->prize_typed;
    memcpy(kept->regions, scene->regions, sizeof(kept->regions));
    kept->nb_regions = scene->nb_regions;
    kept->quick = scene->quick;
    kept->picked = scene->picked;
    kept->first_n = scene->first_n;
    kept->drawn_tier = scene->drawn_tier;
}

/*
** its categories and its seeding; nothing changes for the names gone
*/
static void read_categories(app_t *app, tournament_t const *from)
{
    tourscene_t *scene = app->tourscene;
    int found[MAX_CATEGORIES] = {0};
    int nb = 0;
    int cat = 0;

    for (int i = 0; i < from->nb_pool; i++) {
        cat = category_find(app->lib, from->pool[i]);
        if (cat >= 0 && cat < app->lib->nb_cats && cat != CAT_ALL) {
            found[cat] = 1;
            nb++;
        }
    }
    if (nb > 0)
        memcpy(scene->pool, found, sizeof(found));
    for (int i = 0; i < app->lib->nb_cats; i++)
        if (strcmp(category_name(app->lib, i), from->seed_cat) == 0)
            scene->seed_cat = i;
    if (strcmp(category_name(app->lib, CAT_TOTAL), from->seed_cat) == 0)
        scene->seed_cat = CAT_TOTAL;
}

/*
** the rankings whose quotas its players came in by
*/
static void read_regions(app_t *app, tournament_t const *from)
{
    tourscene_t *scene = app->tourscene;
    int known = 0;

    for (int i = 0; i < from->nb_players; i++) {
        known = from->region[i] == REGION_NONE
            || !board_by_id(app->lib, from->region[i]);
        for (int k = 0; k < scene->nb_regions && !known; k++)
            known = scene->regions[k] == from->region[i];
        if (!known && scene->nb_regions < MAX_REGIONS) {
            scene->regions[scene->nb_regions] = from->region[i];
            scene->nb_regions++;
        }
    }
}

static void read_settings(app_t *app, tournament_t const *from)
{
    tourscene_t *scene = app->tourscene;
    tournament_t *draft = &scene->draft;

    draft->kind = from->kind;
    draft->board = from->board;
    draft->drawn = from->drawn;
    draft->seeding = from->seeding;
    draft->tier = from->tier;
    draft->plan = plan_by_id(app->lib, from->plan) ? from->plan : 0;
    read_categories(app, from);
}

/*
** as many players as it had, chosen again: by the phases planned, the VRS
** or the tier, else the first seeds
*/
static void choose_again(app_t *app, int nb)
{
    tourscene_t *scene = app->tourscene;

    scene->quick = nb;
    tour_source_seeding(app);
    tour_candidates(app);
    if (scene->draft_plan.nb_phases > 0) {
        tour_plan_checks(app);
        return;
    }
    if (scene->draft.board == BOARD_VRS)
        return;
    if (scene->draft.tier > 0 && nb < scene->nb_cands) {
        tour_check_tier(app, scene);
        return;
    }
    for (int i = 0; i < scene->nb_cands; i++)
        scene->cands[i].checked = i < nb;
}

/*
** the settings of the last tournament created; returns 0 if there is none
*/
int tour_draft_last(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tournament_t const *last = app->lib->tournaments;

    if (!last)
        return 0;
    read_settings(app, last);
    read_regions(app, last);
    tour_draft_plan_set(scene, tournament_plan(app->lib, last));
    if (last->prize >= 0
        && last->prize != (long)VRS_PRIZE_PER_PLAYER * last->nb_players) {
        snprintf(scene->prize, sizeof(scene->prize), "%ld", last->prize);
        scene->prize_typed = 1;
    }
    choose_again(app, last->nb_players);
    return 1;
}

/*
** place of an id in the list kept, after all of them if it is new
*/
static int kept_at(tour_draft_t const *kept, int id)
{
    int at = 0;

    while (at < kept->nb && kept->ids[at] != id)
        at++;
    return at;
}

static int by_line(void const *a, void const *b)
{
    return ((tour_cand_t const *)a)->line - ((tour_cand_t const *)b)->line;
}

/*
** the players as they were left: checked or not, in their order (those
** who were not there yet last, unchecked)
*/
static void players_back(tourscene_t *scene, tour_draft_t const *kept)
{
    tour_cand_t *cand = NULL;
    tour_cand_t const *old = NULL;

    for (int i = 0; i < scene->nb_cands; i++) {
        cand = &scene->cands[i];
        cand->line = kept_at(kept, rank_id(&cand->rank));
        old = cand->line < kept->nb ? &kept->cands[cand->line] : NULL;
        cand->checked = old ? old->checked : 0;
        cand->entry = old ? old->entry : 0;
        cand->strength = old ? old->strength : 0;
        cand->luck = old ? old->luck : 0;
        if (!old)
            cand->line += i;
    }
    qsort(scene->cands, scene->nb_cands, sizeof(tour_cand_t), &by_line);
}

/*
** the creation left before; returns 0 if there is none
*/
int tour_draft_back(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tour_draft_t *kept = &app->tour_draft;

    if (!kept->set)
        return 0;
    read_settings(app, &kept->draft);
    memcpy(scene->draft.name, kept->draft.name, TOURNEY_NAME);
    memcpy(scene->prize, kept->prize, sizeof(scene->prize));
    scene->prize_typed = kept->prize_typed;
    memcpy(scene->regions, kept->regions, sizeof(scene->regions));
    scene->nb_regions = kept->nb_regions;
    scene->quick = kept->quick;
    tour_draft_plan_set(scene, &kept->plan);
    tour_source_seeding(app);
    tour_candidates(app);
    players_back(scene, kept);
    scene->picked = kept->picked;
    scene->first_n = kept->first_n;
    scene->drawn_tier = kept->drawn_tier;
    tour_draft_drop(app);
    return 1;
}
