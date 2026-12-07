/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the three factors of the VRS, each from 0 to 1: bounty offered (the
** VRS_TOP best prizes of a player), bounty collected (the VRS_TOP best
** bounties offered by the players it beat), opponent network (the
** players it beat, each once); every result is weighted by the age of
** its tournament, and a factor is divided by the one of the VRS_NORM-th
** player (1 at most); the seed is their mean, from VRS_LOW to VRS_LOW +
** VRS_SPAN
*/

#include "mp3player.h"

/*
** by player, then the best value first
*/
static int by_player(void const *a, void const *b)
{
    vrs_entry_t const *left = a;
    vrs_entry_t const *right = b;

    if (left->a != right->a)
        return (left->a > right->a) - (left->a < right->a);
    return (left->value < right->value) - (left->value > right->value);
}

/*
** by winner, then loser, then the heaviest first
*/
static int by_pair(void const *a, void const *b)
{
    vrs_entry_t const *left = a;
    vrs_entry_t const *right = b;

    if (left->a != right->a)
        return (left->a > right->a) - (left->a < right->a);
    if (left->b != right->b)
        return (left->b > right->b) - (left->b < right->b);
    return (left->value < right->value) - (left->value > right->value);
}

static int by_value(void const *a, void const *b)
{
    double left = *(double const *)a;
    double right = *(double const *)b;

    return (left < right) - (left > right);
}

/*
** sums[player] = sum of its VRS_TOP best values (list sorted by_player)
*/
static void top_sums(vrs_entry_t const *list, int nb, double *sums)
{
    int count = 0;

    for (int i = 0; i < nb; i++) {
        if (list[i].a < 0)
            continue;
        count = i > 0 && list[i - 1].a == list[i].a ? count + 1 : 0;
        if (count < VRS_TOP)
            sums[list[i].a] += list[i].value;
    }
}

/*
** values divided by the VRS_NORM-th best one (or the last one), at most 1
*/
static void normalize(double *values, int nb)
{
    double *sorted = malloc((nb + 1) * sizeof(double));
    double ref = 0;

    if (!sorted || nb == 0) {
        free(sorted);
        return;
    }
    memcpy(sorted, values, nb * sizeof(double));
    qsort(sorted, nb, sizeof(double), &by_value);
    ref = sorted[nb < VRS_NORM ? nb - 1 : VRS_NORM - 1];
    free(sorted);
    for (int i = 0; i < nb; i++) {
        values[i] = ref > 0 ? values[i] / ref : 0;
        values[i] = values[i] > 1 ? 1 : values[i];
    }
}

/*
** a list of nb_matches values: each win gives the offered bounty of the
** loser, weighted by its tournament
*/
static void collected(vrs_work_t *work, double const *offered, double *out)
{
    vrs_entry_t *wins = malloc((work->nb_matches + 1) * sizeof(vrs_entry_t));
    int nb = 0;

    if (!wins)
        return;
    for (int i = 0; i < work->nb_matches; i++) {
        if (work->matches[i].a < 0 || work->matches[i].b < 0)
            continue;
        wins[nb] = work->matches[i];
        wins[nb].value *= offered[work->matches[i].b];
        nb++;
    }
    qsort(wins, nb, sizeof(vrs_entry_t), &by_player);
    top_sums(wins, nb, out);
    free(wins);
}

/*
** each player beaten counts once, with the weight of the most recent
** win against it
*/
static void network(vrs_work_t *work, double *out)
{
    vrs_entry_t *wins = malloc((work->nb_matches + 1) * sizeof(vrs_entry_t));
    vrs_entry_t const *e = NULL;
    int nb = 0;

    if (!wins)
        return;
    for (int i = 0; i < work->nb_matches; i++)
        if (work->matches[i].a >= 0 && work->matches[i].b >= 0) {
            wins[nb] = work->matches[i];
            nb++;
        }
    qsort(wins, nb, sizeof(vrs_entry_t), &by_pair);
    for (int i = 0; i < nb; i++) {
        e = &wins[i];
        if (i == 0 || e->a != wins[i - 1].a || e->b != wins[i - 1].b)
            out[e->a] += e->value;
    }
    free(wins);
}

void vrs_factors(vrs_work_t *work)
{
    double *values = calloc(3 * (work->nb + 1), sizeof(double));
    double *offered = values;
    double *won = values + work->nb + 1;
    double *beaten = values + 2 * (work->nb + 1);
    vrs_t *p = NULL;

    if (!values)
        return;
    qsort(work->prizes, work->nb_prizes, sizeof(vrs_entry_t), &by_player);
    top_sums(work->prizes, work->nb_prizes, offered);
    normalize(offered, work->nb);
    collected(work, offered, won);
    normalize(won, work->nb);
    network(work, beaten);
    normalize(beaten, work->nb);
    for (int i = 0; i < work->nb; i++) {
        p = &work->players[i];
        p->offered = offered[i];
        p->collected = won[i];
        p->network = beaten[i];
        p->seed = VRS_LOW + VRS_SPAN * (offered[i] + won[i] + beaten[i]) / 3;
    }
    free(values);
}
