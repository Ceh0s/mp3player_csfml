/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** head to head of the VRS: from its seed, each player gains or loses
** points at each match of the window, replayed in the order of their
** dates (Elo, K = VRS_K weighted by the age of the tournament); then
** the players are sorted by their points, a place shared by the same
** rounded points
*/

#include <math.h>
#include "mp3player.h"

static int by_date(void const *a, void const *b)
{
    vrs_entry_t const *left = a;
    vrs_entry_t const *right = b;

    if (left->date != right->date)
        return (left->date > right->date) - (left->date < right->date);
    return (left->order > right->order) - (left->order < right->order);
}

static int by_points(void const *a, void const *b)
{
    double left = ((vrs_t const *)a)->points;
    double right = ((vrs_t const *)b)->points;

    if (left != right)
        return left < right ? 1 : -1;
    return (((vrs_t const *)a)->id > ((vrs_t const *)b)->id)
        - (((vrs_t const *)a)->id < ((vrs_t const *)b)->id);
}

static void replay(vrs_work_t *work)
{
    vrs_entry_t const *e = NULL;
    double *win = NULL;
    double *lose = NULL;
    double expected = 0;

    qsort(work->matches, work->nb_matches, sizeof(vrs_entry_t), &by_date);
    for (int i = 0; i < work->nb_matches; i++) {
        e = &work->matches[i];
        if (e->a < 0 || e->b < 0 || e->a == e->b)
            continue;
        win = &work->players[e->a].points;
        lose = &work->players[e->b].points;
        expected = 1.0 / (1.0 + pow(10.0, (*lose - *win) / 400.0));
        *win += VRS_K * e->value * (1.0 - expected);
        *lose -= VRS_K * e->value * (1.0 - expected);
    }
}

/*
** the players sorted by their points, a place shared by the same rounded
** points
*/
void vrs_sort_places(vrs_t *players, int nb)
{
    qsort(players, nb, sizeof(vrs_t), &by_points);
    for (int i = 0; i < nb; i++)
        players[i].place = i > 0 && lround(players[i].points)
            == lround(players[i - 1].points) ? players[i - 1].place : i + 1;
}

void vrs_head_to_head(vrs_work_t *work)
{
    vrs_t *p = work->players;

    for (int i = 0; i < work->nb; i++)
        p[i].points = p[i].seed;
    replay(work);
    vrs_sort_places(p, work->nb);
}
