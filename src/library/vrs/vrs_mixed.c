/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** mixed ranking: each player of the VRS gets its rank in percent in the
** VRS (the share of the others below it, ex aequo for half, as the stats
** bars: elo_percent.c) and in the Elo of an arena (among those with a
** battle there; 0 without one), then their mean weighted by the part of
** the VRS chosen (mix_weight)
*/

#include "mp3player.h"

static int by_value(void const *a, void const *b)
{
    double left = *(double const *)a;
    double right = *(double const *)b;

    return (left > right) - (left < right);
}

/*
** number of values of sorted below value (or_same = 1: not above it)
*/
static int count_below(double const *sorted, int nb, double value,
    int or_same)
{
    int low = 0;
    int high = nb;
    int mid = 0;

    while (low < high) {
        mid = (low + high) / 2;
        if (sorted[mid] < value || (or_same && sorted[mid] == value))
            low = mid + 1;
        else
            high = mid;
    }
    return low;
}

/*
** in sorted (nb values, the own one included): the share of the others
** below value, ex aequo for half, 50 if it is alone
*/
static double percent(double const *sorted, int nb, double value)
{
    int below = count_below(sorted, nb, value, 0);
    int same = count_below(sorted, nb, value, 1) - below;

    if (nb <= 1)
        return 50;
    return 100.0 * (below + (same - 1) / 2.0) / (nb - 1);
}

static double elo_of(library_t *lib, arena_t const *arena, int id)
{
    rank_t rank = {0};

    if (arena->kind == KIND_SONG)
        rank.song = song_resolve(lib, song_by_id(lib, id));
    else
        rank.artist = artist_by_id(lib, id);
    if (!rank.song && !rank.artist)
        return -1;
    elo_score(lib, arena, &rank);
    return rank.battles > 0 ? rank.rating : -1;
}

/*
** values[] : the points, then the Elo of those with one (sorted)
*/
void vrs_mix(library_t *lib, arena_t const *arena, int weight, vrs_t *vrs,
    int nb)
{
    double *points = malloc((nb + 1) * sizeof(double));
    double *elos = malloc((nb + 1) * sizeof(double));
    int nb_elo = 0;
    double part = weight / 100.0;

    if (!points || !elos) {
        free(points);
        free(elos);
        return;
    }
    for (int i = 0; i < nb; i++) {
        points[i] = vrs[i].points;
        vrs[i].elo = elo_of(lib, arena, vrs[i].id);
        if (vrs[i].elo >= 0) {
            elos[nb_elo] = vrs[i].elo;
            nb_elo++;
        }
    }
    qsort(points, nb, sizeof(double), &by_value);
    qsort(elos, nb_elo, sizeof(double), &by_value);
    for (int i = 0; i < nb; i++)
        vrs[i].mixed = part * percent(points, nb, vrs[i].points)
            + (1 - part) * (vrs[i].elo >= 0
            ? percent(elos, nb_elo, vrs[i].elo) : 0);
    free(points);
    free(elos);
}

static int by_mixed(void const *a, void const *b)
{
    vrs_t const *left = a;
    vrs_t const *right = b;

    if (left->mixed != right->mixed)
        return left->mixed < right->mixed ? 1 : -1;
    if (left->points != right->points)
        return left->points < right->points ? 1 : -1;
    return (left->id > right->id) - (left->id < right->id);
}

void vrs_sort_mixed(vrs_t *vrs, int nb)
{
    qsort(vrs, nb, sizeof(vrs_t), &by_mixed);
}
