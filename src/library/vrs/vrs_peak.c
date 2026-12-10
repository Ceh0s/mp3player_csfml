/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** peak ranking: the VRS built again after each finished tournament, from
** the first one to the last one (each is read only once); each player keeps the day its points,
** its lead or their sum was the highest, the best place it reached, and
** the tournaments after which it did. The lead is counted over the mean
** of the best others: after the first tournament many players were close
** to the most points, so the points alone do not tell who was far ahead
*/

#include "mp3player.h"

static int by_id(void const *a, void const *b)
{
    int left = ((vrs_t const *)a)->id;
    int right = ((vrs_t const *)b)->id;

    return (left > right) - (left < right);
}

static int by_peak(void const *a, void const *b)
{
    double left = ((vrs_t const *)a)->peak;
    double right = ((vrs_t const *)b)->peak;

    if (left != right)
        return left < right ? 1 : -1;
    return by_id(a, b);
}

/*
** lead and peak of each player of a VRS (sorted by points); the lead is
** negative for those behind, 0 for a player alone
*/
static void measure(vrs_t *now, int nb, peak_by_t by)
{
    int rivals = nb - 1 < VRS_RIVALS ? nb - 1 : VRS_RIVALS;
    double sum = 0;

    for (int i = 0; i < nb; i++) {
        sum = 0;
        for (int k = 0; k < rivals; k++)
            sum += now[k < i ? k : k + 1].points;
        now[i].lead = rivals > 0 ? now[i].points - sum / rivals : 0;
        now[i].peak = now[i].points + now[i].lead;
        if (by == PEAK_POINTS)
            now[i].peak = now[i].points;
        if (by == PEAK_LEAD)
            now[i].peak = now[i].lead;
    }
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
        if (best->peak_tour == 0 || now[i].peak > best->peak) {
            best->peak = now[i].peak;
            best->points = now[i].points;
            best->lead = now[i].lead;
            best->peak_tour = tour;
        }
        if (best->place_tour == 0 || now[i].place < best->place) {
            best->place = now[i].place;
            best->place_tour = tour;
        }
    }
}

/*
** the VRS of the day each tournament ended, oldest first (tours : all of
** them, the most recent first; those ended at the same date count
** together); returns 84 on error
*/
static int replay(vrs_tour_t const *tours, int nb_tours, peak_by_t by,
    vrs_t *peaks, int nb)
{
    vrs_t *now = NULL;
    int nb_now = 0;
    int first = 0;
    int count = 0;

    for (int k = nb_tours - 1; k >= 0; k--) {
        first = k;
        while (first > 0 && tours[first - 1].end == tours[k].end)
            first--;
        count = nb_tours - first;
        nb_now = vrs_from_tours(tours + first, count > VRS_WINDOW
            ? VRS_WINDOW : count, 0, &now);
        if (nb_now < 0)
            return 84;
        measure(now, nb_now, by);
        keep_best(peaks, nb, now, nb_now, tours[k].tour->id);
        free(now);
    }
    return 0;
}

/*
** out : every player who played a finished tournament, by the highest
** value it reached (by : of what; place : its best place, shared by the
** same rounded points); returns their number, -1 on error
*/
int vrs_peak(library_t *lib, elo_kind_t kind, peak_by_t by, vrs_t **out)
{
    vrs_span_t all = {0, 1};
    vrs_tour_t *tours = NULL;
    int nb_tours = vrs_tours_read(lib, kind, &all, &tours);
    int nb = 0;

    *out = NULL;
    if (nb_tours < 0)
        return -1;
    nb = vrs_from_tours(tours, nb_tours, 1, out);
    if (nb >= 0) {
        qsort(*out, nb, sizeof(vrs_t), &by_id);
        if (replay(tours, nb_tours, by, *out, nb) == 84) {
            free(*out);
            *out = NULL;
            nb = -1;
        }
    }
    vrs_tours_free(tours, nb_tours);
    if (nb > 0)
        qsort(*out, nb, sizeof(vrs_t), &by_peak);
    return nb;
}
