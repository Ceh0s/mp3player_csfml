/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** peak ranking: the VRS built again after each finished tournament, from
** the first one to the last one; each player keeps the most points and
** the best place it reached, and the tournaments after which it did
*/

#include "mp3player.h"

static int by_id(void const *a, void const *b)
{
    int left = ((vrs_t const *)a)->id;
    int right = ((vrs_t const *)b)->id;

    return (left > right) - (left < right);
}

static int by_points(void const *a, void const *b)
{
    double left = ((vrs_t const *)a)->points;
    double right = ((vrs_t const *)b)->points;

    if (left != right)
        return left < right ? 1 : -1;
    return by_id(a, b);
}

/*
** the best of each player of the VRS after the tournament tour, kept in
** peaks (sorted by id: every player of every tournament is there)
*/
static void keep_best(vrs_t *peaks, int nb, vrs_t const *now, int nb_now,
    int tour)
{
    vrs_t *best = NULL;

    for (int i = 0; i < nb_now; i++) {
        best = bsearch(&now[i], peaks, nb, sizeof(vrs_t), &by_id);
        if (!best)
            continue;
        if (best->peak_tour == 0 || now[i].points > best->points) {
            best->points = now[i].points;
            best->peak_tour = tour;
        }
        if (best->place_tour == 0 || now[i].place < best->place) {
            best->place = now[i].place;
            best->place_tour = tour;
        }
    }
}

/*
** the VRS of the day each tournament ended, oldest first; returns 84 on
** error
*/
static int replay(library_t *lib, elo_kind_t kind, vrs_t *peaks, int nb)
{
    vrs_span_t all = {0, 1};
    vrs_span_t span = {0, 0};
    vrs_tour_t *tours = NULL;
    vrs_t *now = NULL;
    int nb_tours = vrs_window(lib, kind, &all, &tours);
    int nb_now = 0;

    if (nb_tours < 0)
        return 84;
    for (int k = nb_tours - 1; k >= 0; k--) {
        span.until = tours[k].end;
        nb_now = vrs_build_span(lib, kind, &span, &now);
        if (nb_now < 0)
            break;
        keep_best(peaks, nb, now, nb_now, tours[k].tour->id);
        free(now);
    }
    free(tours);
    return nb_now < 0 ? 84 : 0;
}

/*
** out : every player who played a finished tournament, by the most
** points it reached (place : its best place, shared by the same
** rounded points); returns their number, -1 on error
*/
int vrs_peak(library_t *lib, elo_kind_t kind, vrs_t **out)
{
    vrs_span_t all = {0, 1};
    int nb = vrs_build_span(lib, kind, &all, out);

    if (nb < 0)
        return -1;
    qsort(*out, nb, sizeof(vrs_t), &by_id);
    for (int i = 0; i < nb; i++) {
        (*out)[i].peak_tour = 0;
        (*out)[i].place_tour = 0;
    }
    if (replay(lib, kind, *out, nb) == 84) {
        free(*out);
        *out = NULL;
        return -1;
    }
    qsort(*out, nb, sizeof(vrs_t), &by_points);
    return nb;
}
