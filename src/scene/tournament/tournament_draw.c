/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** creation of a tournament: the players who come by its tier. "Selon le
** tier" draws the luck of each one, kept afterwards: when the number of
** players or the phases planned change, the same draw is fitted to them
** (the same settings always give the same players)
*/

#include "mp3player.h"

/*
** at : index in scene->cands, entry : phase drawn for (1 = the first, or
** the tournament without phases planned), 0 if it does not come
*/
typedef struct draw_s {
    double strength;
    double luck;
    int id;
    int at;
    int entry;
} draw_t;

/*
** "Selon le tier": the tier of the tournament, or that of a phase
** planned
*/
int tour_has_tier(tourscene_t const *scene)
{
    if (scene->draft.tier > 0)
        return 1;
    for (int k = 0; k < scene->draft_plan.nb_phases; k++)
        if (scene->draft_plan.phases[k].tier > 0)
            return 1;
    return 0;
}

/*
** the best first; by id when equal, so that the order is always the same
*/
static int by_strength(void const *a, void const *b)
{
    draw_t const *left = a;
    draw_t const *right = b;

    if (left->strength != right->strength)
        return left->strength < right->strength ? 1 : -1;
    return left->id - right->id;
}

/*
** the players sorted as a ranking for the tiers (to free)
*/
static draw_t *sorted(tourscene_t const *scene)
{
    draw_t *all = malloc((scene->nb_cands + 1) * sizeof(draw_t));

    if (!all)
        return NULL;
    for (int i = 0; i < scene->nb_cands; i++)
        all[i] = (draw_t){scene->cands[i].strength, scene->cands[i].luck,
            rank_id(&scene->cands[i].rank), i, 0};
    qsort(all, scene->nb_cands, sizeof(draw_t), &by_strength);
    return all;
}

/*
** the entrants of the phase k planned, by its tier (else that of the
** tournament), among the players not drawn yet; without phases planned,
** all the players (k = 0)
*/
static void draw_phase(tourscene_t const *scene, draw_t *all, int k)
{
    plan_phase_t const *ph = scene->draft_plan.nb_phases > 0
        ? &scene->draft_plan.phases[k] : NULL;
    char *come = malloc(scene->nb_cands + 1);
    int *left = malloc((scene->nb_cands + 1) * sizeof(int));
    double *luck = malloc((scene->nb_cands + 1) * sizeof(double));
    int nb = 0;

    for (int i = 0; come && left && luck && i < scene->nb_cands; i++)
        if (all[i].entry == 0) {
            left[nb] = i;
            luck[nb] = all[i].luck;
            nb++;
        }
    if (nb > 0)
        tier_pick(ph && ph->tier > 0 ? ph->tier : scene->drawn_tier,
            (int [2]){nb, ph ? ph->entrants : tour_count(scene)}, luck, come);
    for (int i = 0; i < nb; i++)
        if (come[i])
            all[left[i]].entry = k + 1;
    free(come);
    free(left);
    free(luck);
}

/*
** the last draw fitted to the players wanted: with phases planned, the
** entrants of each one from the last (the invited ones of the main event)
** to the first (a qualifier), those of a later phase seeded before; the
** order of the list only changes with the players
*/
void tour_tier_fit(tourscene_t *scene)
{
    draw_t *all = sorted(scene);
    int nb = scene->draft_plan.nb_phases;
    tour_cand_t *cand = NULL;
    int changed = 0;

    if (!all)
        return;
    if (scene->draft.tier > 0)
        scene->drawn_tier = scene->draft.tier;
    for (int k = nb > 0 ? nb - 1 : 0; k >= 0; k--)
        draw_phase(scene, all, k);
    for (int i = 0; i < scene->nb_cands; i++) {
        cand = &scene->cands[all[i].at];
        changed += cand->checked != (all[i].entry > 0);
        cand->checked = all[i].entry > 0;
        cand->entry = nb > 0 ? all[i].entry : 0;
    }
    free(all);
    scene->swap = -1;
    scene->anchor = -1;
    if (changed && scene->draft.seeding)
        tour_cands_order(scene, 1);
    else
        tour_cands_by_entry(scene);
}

/*
** a new draw; the strength of a player: those in the VRS of the kind by
** their points first, then the others by their rating
*/
void tour_check_tier(app_t *app, tourscene_t *scene)
{
    vrs_t *vrs = NULL;
    int nb = vrs_build(app->lib, scene->draft.kind, &vrs);
    vrs_t const *found = NULL;

    for (int i = 0; i < scene->nb_cands; i++) {
        found = nb > 0 ? vrs_find(vrs, nb, rank_id(&scene->cands[i].rank))
            : NULL;
        scene->cands[i].strength = found ? TIER_VRS_FIRST + found->points
            : scene->cands[i].rank.rating;
        scene->cands[i].luck = tier_luck();
    }
    free(vrs);
    scene->picked = PICKED_TIER;
    scene->first_n = 0;
    scene->drawn_tier = scene->draft.tier;
    tour_tier_fit(scene);
    tour_cands_order(scene, scene->draft.seeding);
}
