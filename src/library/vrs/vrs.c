/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** VRS (Valve Regional Standings, adapted to the tournaments of the app),
** one by kind, never saved: built again from the finished tournaments
** (vrs_tours.c), the most recent first; the VRS_FULL last ones count in
** full, the next ones less and less until the VRS_WINDOW-th. Their prizes
** and matches give the factors (vrs_factors.c), then the matches are
** replayed (vrs_h2h.c); a span may stop it at a date (the VRS of that
** day) or count every tournament in full (the historical ranking)
*/

#include "mp3player.h"

static int by_id(void const *a, void const *b)
{
    int left = ((vrs_t const *)a)->id;
    int right = ((vrs_t const *)b)->id;

    return (left > right) - (left < right);
}

/*
** weight of the tournament at the place age (0 = the most recent); all
** in full for the historical ranking
*/
static double age_weight(int age, int whole)
{
    if (whole || age < VRS_FULL)
        return 1.0;
    if (age >= VRS_WINDOW)
        return 0.0;
    return (double)(VRS_WINDOW - age) / (VRS_WINDOW - VRS_FULL + 1);
}

/*
** the prizes and the matches of the tournaments, weighted by their age
*/
static int gather(vrs_work_t *work, vrs_tour_t const *tours, int nb,
    int whole)
{
    int prizes = 0;
    int matches = 0;

    for (int i = 0; i < nb; i++) {
        prizes += tours[i].nb_prizes;
        matches += tours[i].nb_matches;
    }
    work->prizes = malloc((prizes + 1) * sizeof(vrs_entry_t));
    work->matches = malloc((matches + 1) * sizeof(vrs_entry_t));
    if (!work->prizes || !work->matches)
        return 84;
    for (int i = 0; i < nb; i++) {
        for (int k = 0; k < tours[i].nb_prizes; k++) {
            work->prizes[work->nb_prizes] = tours[i].prizes[k];
            work->prizes[work->nb_prizes].value *= age_weight(i, whole);
            work->nb_prizes++;
        }
        for (int k = 0; k < tours[i].nb_matches; k++) {
            work->matches[work->nb_matches] = tours[i].matches[k];
            work->matches[work->nb_matches].value = age_weight(i, whole);
            work->matches[work->nb_matches].order = work->nb_matches;
            work->nb_matches++;
        }
    }
    return 0;
}

/*
** index of a player in the VRS being built, -1 : none
*/
static int player_index(vrs_work_t const *work, int id)
{
    vrs_t key = {0};
    vrs_t const *found = NULL;

    key.id = id;
    found = bsearch(&key, work->players, work->nb, sizeof(vrs_t), &by_id);
    return found ? found - work->players : -1;
}

/*
** the players are those with a prize, sorted by id (each once: a merged
** song counts as the one it was merged into); the entries then give their
** index in players (-1 : none)
*/
static int players(vrs_work_t *work)
{
    vrs_entry_t *e = NULL;
    int nb = 0;

    work->players = calloc(work->nb_prizes + 1, sizeof(vrs_t));
    if (!work->players)
        return 84;
    for (int i = 0; i < work->nb_prizes; i++)
        if (work->prizes[i].a > 0) {
            work->players[nb].id = work->prizes[i].a;
            nb++;
        }
    qsort(work->players, nb, sizeof(vrs_t), &by_id);
    for (int i = 0; i < nb; i++)
        if (work->nb == 0 || work->players[work->nb - 1].id
            != work->players[i].id) {
            work->players[work->nb] = work->players[i];
            work->nb++;
        }
    for (int i = 0; i < work->nb_prizes; i++)
        work->prizes[i].a = player_index(work, work->prizes[i].a);
    for (int i = 0; i < work->nb_matches; i++) {
        e = &work->matches[i];
        e->a = player_index(work, e->a);
        e->b = player_index(work, e->b);
    }
    return 0;
}

/*
** out : the players by their points, the best first (to free), from nb
** tournaments already read, the most recent first; returns their number,
** -1 on error
*/
int vrs_from_tours(vrs_tour_t const *tours, int nb, int whole, vrs_t **out)
{
    vrs_work_t work = {0};
    int status = gather(&work, tours, nb, whole);

    *out = NULL;
    if (status == 0)
        status = players(&work);
    if (status == 0) {
        vrs_factors(&work);
        vrs_head_to_head(&work);
    }
    free(work.prizes);
    free(work.matches);
    if (status != 0)
        return -1;
    *out = work.players;
    return work.nb;
}

/*
** the same, in the span given
*/
int vrs_build_span(library_t *lib, elo_kind_t kind, vrs_span_t const *span,
    vrs_t **out)
{
    vrs_tour_t *tours = NULL;
    int nb_tours = vrs_tours_read(lib, kind, span, &tours);
    int nb = 0;

    *out = NULL;
    if (nb_tours < 0)
        return -1;
    nb = vrs_from_tours(tours, nb_tours, span->whole, out);
    vrs_tours_free(tours, nb_tours);
    return nb;
}

/*
** the VRS of today (the last VRS_WINDOW tournaments), with the members of
** the reserve playlist absent from it (vrs_reserve.c)
*/
int vrs_build(library_t *lib, elo_kind_t kind, vrs_t **out)
{
    vrs_span_t now = {0, 0};
    int nb = vrs_build_span(lib, kind, &now, out);

    if (nb < 0)
        return nb;
    return vrs_reserve(lib, kind, out, nb);
}

/*
** the player of this resolved id in a VRS (sorted by points), NULL if it
** is not in it
*/
vrs_t const *vrs_find(vrs_t const *vrs, int nb, int id)
{
    for (int i = 0; i < nb; i++)
        if (vrs[i].id == id)
            return &vrs[i];
    return NULL;
}
