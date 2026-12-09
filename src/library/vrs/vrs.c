/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** VRS (Valve Regional Standings, adapted to the tournaments of the app),
** one by kind, never saved: built again from the finished tournaments,
** the most recent first; the VRS_FULL last ones count in full, the next
** ones less and less until the VRS_WINDOW-th. Their prizes and matches
** give the factors (vrs_factors.c), then the matches are replayed
** (vrs_h2h.c); a span may stop it at a date (the VRS of that day) or
** count every tournament in full (the historical ranking)
*/

#include "mp3player.h"

static int by_end(void const *a, void const *b)
{
    long left = ((vrs_tour_t const *)a)->end;
    long right = ((vrs_tour_t const *)b)->end;

    return (left < right) - (left > right);
}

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
** the list grows twice as big when it is full
*/
int vrs_entry_add(vrs_entry_t **list, int *nb, int *cap,
    vrs_entry_t const *entry)
{
    vrs_entry_t *bigger = NULL;

    if (*nb >= *cap) {
        bigger = realloc(*list, (*cap * 2 + 64) * sizeof(vrs_entry_t));
        if (!bigger)
            return 84;
        *list = bigger;
        *cap = *cap * 2 + 64;
    }
    (*list)[*nb] = *entry;
    (*nb)++;
    return 0;
}

/*
** the matches of a phase with a winner between two real players; date :
** the one of their last game
*/
static int phase_matches(vrs_work_t *work, tournament_t const *tour,
    stage_t const *st, double weight)
{
    tmatch_t const *m = NULL;
    vrs_entry_t entry = {0};

    for (int i = 0; i < st->nb; i++) {
        m = &st->m[i];
        if (m->winner < 0 || m->ids[0] < 0 || m->ids[1] < 0 || m->skip)
            continue;
        entry = (vrs_entry_t){m->ids[m->winner], m->ids[1 - m->winner],
            weight, 0, work->nb_matches};
        for (int j = st->first[i]; j < st->first[i + 1]; j++)
            if (tour->games[st->order[j]].date > entry.date)
                entry.date = tour->games[st->order[j]].date;
        if (vrs_entry_add(&work->matches, &work->nb_matches,
                &work->cap_matches, &entry) == 84)
            return 84;
    }
    return 0;
}

/*
** the prizes of the players (raw ids) and the matches of all the phases
** of one tournament
*/
static int read_tour(vrs_work_t *work, tournament_t const *tour,
    tfinal_t *final, double weight)
{
    stage_t st = {0};
    vrs_entry_t entry = {0};
    int status = 0;

    tournament_final(tour, final);
    for (int i = 0; i < tour->nb_players && status == 0; i++) {
        entry = (vrs_entry_t){final[i].id, 0, weight * tournament_prize(tour,
            final[i].place, final[i].last), 0, 0};
        status = vrs_entry_add(&work->prizes, &work->nb_prizes,
            &work->cap_prizes, &entry);
    }
    for (int k = 0; k < tour->nb_phases && status == 0; k++)
        if (stage_build(tour, k, &st) == 0)
            status = phase_matches(work, tour, &st, weight);
    stage_free(&st);
    return status;
}

/*
** the finished tournaments of this kind (ended by span->until if it is
** not 0), the most recent first; returns their number (at most
** VRS_WINDOW unless span->whole), -1 on error
*/
int vrs_window(library_t *lib, elo_kind_t kind, vrs_span_t const *span,
    vrs_tour_t **out)
{
    int nb = 0;
    tfinal_t *final = NULL;

    for (tournament_t const *tour = lib->tournaments; tour; tour = tour->next)
        nb++;
    *out = calloc(nb + 1, sizeof(vrs_tour_t));
    if (!*out)
        return -1;
    nb = 0;
    for (tournament_t const *tour = lib->tournaments; tour; tour = tour->next) {
        final = calloc(tour->nb_players + 1, sizeof(tfinal_t));
        if (final && tour->kind == kind && tour->nb_games > 0
            && tournament_final(tour, final)) {
            (*out)[nb] = (vrs_tour_t){tour, 0};
            for (int i = 0; i < tour->nb_games; i++)
                if (tour->games[i].date > (*out)[nb].end)
                    (*out)[nb].end = tour->games[i].date;
            nb += span->until == 0 || (*out)[nb].end <= span->until;
        }
        free(final);
    }
    qsort(*out, nb, sizeof(vrs_tour_t), &by_end);
    return nb > VRS_WINDOW && !span->whole ? VRS_WINDOW : nb;
}

/*
** the raw ids become resolved ones (a merged song counts as the one it
** was merged into), the players are those with a prize, sorted by id
** (each once); the entries then give their index in players (-1 : none)
*/
static int players(library_t *lib, elo_kind_t kind, vrs_work_t *work)
{
    vrs_entry_t *e = NULL;
    int nb = 0;

    work->players = calloc(work->nb_prizes + 1, sizeof(vrs_t));
    if (!work->players)
        return 84;
    for (int i = 0; i < work->nb_prizes; i++) {
        work->prizes[i].a = subject_resolve(lib, kind, work->prizes[i].a);
        if (work->prizes[i].a > 0) {
            work->players[nb].id = work->prizes[i].a;
            nb++;
        }
    }
    qsort(work->players, nb, sizeof(vrs_t), &by_id);
    for (int i = 0; i < nb; i++)
        if (work->nb == 0 || work->players[work->nb - 1].id
            != work->players[i].id) {
            work->players[work->nb] = work->players[i];
            work->nb++;
        }
    for (int i = 0; i < work->nb_prizes; i++)
        work->prizes[i].a = vrs_index(work, work->prizes[i].a);
    for (int i = 0; i < work->nb_matches; i++) {
        e = &work->matches[i];
        e->a = vrs_index(work, subject_resolve(lib, kind, e->a));
        e->b = vrs_index(work, subject_resolve(lib, kind, e->b));
    }
    return 0;
}

int vrs_index(vrs_work_t const *work, int id)
{
    vrs_t key = {0};
    vrs_t const *found = NULL;

    key.id = id;
    found = bsearch(&key, work->players, work->nb, sizeof(vrs_t), &by_id);
    return found ? found - work->players : -1;
}

static int read_window(vrs_work_t *work, vrs_tour_t const *tours, int nb,
    int whole)
{
    tfinal_t *final = NULL;
    int status = 0;

    for (int i = 0; i < nb && status == 0; i++) {
        final = calloc(tours[i].tour->nb_players + 1, sizeof(tfinal_t));
        status = final ? read_tour(work, tours[i].tour, final,
            age_weight(i, whole)) : 84;
        free(final);
    }
    return status;
}

/*
** out : the players by their points, the best first (to free), in the
** span given; returns their number, -1 on error
*/
int vrs_build_span(library_t *lib, elo_kind_t kind, vrs_span_t const *span,
    vrs_t **out)
{
    vrs_work_t work = {0};
    vrs_tour_t *tours = NULL;
    int nb = vrs_window(lib, kind, span, &tours);
    int status = nb < 0 ? 84 : 0;

    *out = NULL;
    if (status == 0)
        status = read_window(&work, tours, nb, span->whole);
    if (status == 0)
        status = players(lib, kind, &work);
    if (status == 0) {
        vrs_factors(&work);
        vrs_head_to_head(&work);
    }
    free(tours);
    free(work.prizes);
    free(work.matches);
    if (status != 0) {
        free(work.players);
        return -1;
    }
    *out = work.players;
    return work.nb;
}

/*
** the VRS of today (the last VRS_WINDOW tournaments)
*/
int vrs_build(library_t *lib, elo_kind_t kind, vrs_t **out)
{
    vrs_span_t now = {0, 0};

    return vrs_build_span(lib, kind, &now, out);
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
