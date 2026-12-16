/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the finished tournaments read for the VRS: each one is replayed only
** once, its prizes and its matches are kept, then one VRS (vrs.c) or
** many of them (vrs_peak.c: one by day) are built from these lists
*/

#include "mp3player.h"

static int by_end(void const *a, void const *b)
{
    long left = ((vrs_tour_t const *)a)->end;
    long right = ((vrs_tour_t const *)b)->end;

    return (left < right) - (left > right);
}

/*
** the list of matches grows twice as big when it is full
*/
static int add_match(vrs_tour_t *read, vrs_entry_t const *entry)
{
    vrs_entry_t *bigger = NULL;

    if (read->nb_matches >= read->cap_matches) {
        bigger = realloc(read->matches, (read->cap_matches * 2 + 64)
            * sizeof(vrs_entry_t));
        if (!bigger)
            return 84;
        read->matches = bigger;
        read->cap_matches = read->cap_matches * 2 + 64;
    }
    read->matches[read->nb_matches] = *entry;
    read->nb_matches++;
    return 0;
}

/*
** the matches of a phase with a winner between two real players; date :
** the one of their last game
*/
static int phase_matches(library_t *lib, vrs_tour_t *read, stage_t const *st)
{
    tournament_t const *tour = read->tour;
    tmatch_t const *m = NULL;
    vrs_entry_t entry = {0};

    for (int i = 0; i < st->nb; i++) {
        m = &st->m[i];
        if (m->winner < 0 || m->ids[0] < 0 || m->ids[1] < 0 || m->skip)
            continue;
        entry = (vrs_entry_t){subject_resolve(lib, tour->kind,
            m->ids[m->winner]), subject_resolve(lib, tour->kind,
            m->ids[1 - m->winner]), 1, 0, 0};
        for (int j = st->first[i]; j < st->first[i + 1]; j++)
            if (tour->games[st->order[j]].date > entry.date)
                entry.date = tour->games[st->order[j]].date;
        if (add_match(read, &entry) == 84)
            return 84;
    }
    return 0;
}

static int read_matches(library_t *lib, vrs_tour_t *read)
{
    stage_t st = {0};
    int status = 0;

    for (int k = 0; k < read->tour->nb_phases && status == 0; k++)
        if (stage_build(read->tour, k, &st) == 0)
            status = phase_matches(lib, read, &st);
    stage_free(&st);
    return status;
}

/*
** the prize and the places of each player, from the final standings
*/
static int read_prizes(library_t *lib, vrs_tour_t *read,
    tfinal_t const *final)
{
    tournament_t const *tour = read->tour;

    read->prizes = calloc(tour->nb_players + 1, sizeof(vrs_entry_t));
    if (!read->prizes)
        return 84;
    for (int i = 0; i < tour->nb_players; i++) {
        read->prizes[i].a = subject_resolve(lib, tour->kind, final[i].id);
        read->prizes[i].b = final[i].place;
        read->prizes[i].order = final[i].last;
        read->prizes[i].value = tournament_prize(tour, final[i].place,
            final[i].last);
    }
    read->nb_prizes = tour->nb_players;
    return 0;
}

/*
** read : filled with the end and the prizes of the tournament; returns 1
** if it is finished and ended by until (0 = no limit), 0 if it does not
** count, -1 on error
*/
static int read_finished(library_t *lib, tournament_t const *tour,
    long until, vrs_tour_t *read)
{
    tfinal_t *final = NULL;
    int kept = 0;

    *read = (vrs_tour_t){.tour = tour};
    for (int i = 0; i < tour->nb_games; i++)
        if (tour->games[i].date > read->end)
            read->end = tour->games[i].date;
    if (tour->nb_games == 0 || (until != 0 && read->end > until))
        return 0;
    final = calloc(tour->nb_players + 1, sizeof(tfinal_t));
    if (!final)
        return -1;
    kept = tournament_final(tour, final);
    if (kept && read_prizes(lib, read, final) == 84)
        kept = -1;
    free(final);
    return kept;
}

void vrs_tours_free(vrs_tour_t *tours, int nb)
{
    for (int i = 0; i < nb; i++) {
        free(tours[i].prizes);
        free(tours[i].matches);
    }
    free(tours);
}

/*
** the nb tournaments sorted, the most recent first, only those of the
** window kept (all of them if whole), then their matches; returns their
** number, -1 on error
*/
static int keep_window(library_t *lib, vrs_tour_t *tours, int nb, int whole)
{
    int kept = nb > VRS_WINDOW && !whole ? VRS_WINDOW : nb;

    qsort(tours, nb, sizeof(vrs_tour_t), &by_end);
    for (int i = kept; i < nb; i++) {
        free(tours[i].prizes);
        tours[i].prizes = NULL;
    }
    for (int i = 0; i < kept; i++)
        if (read_matches(lib, &tours[i]) == 84) {
            vrs_tours_free(tours, kept);
            return -1;
        }
    return kept;
}

/*
** out : the finished tournaments of this kind (ended by span->until if
** it is not 0), the most recent first, at most VRS_WINDOW unless
** span->whole (vrs_tours_free); returns their number, -1 on error
*/
int vrs_tours_read(library_t *lib, elo_kind_t kind, vrs_span_t const *span,
    vrs_tour_t **out)
{
    vrs_tour_t *tours = NULL;
    int nb = 0;
    int kept = 0;

    *out = NULL;
    for (tournament_t const *tour = lib->tournaments; tour; tour = tour->next)
        nb++;
    tours = calloc(nb + 1, sizeof(vrs_tour_t));
    if (!tours)
        return -1;
    nb = 0;
    for (tournament_t const *tour = lib->tournaments; tour; tour = tour->next) {
        if (tour->kind != kind)
            continue;
        kept = read_finished(lib, tour, span->until, &tours[nb]);
        if (kept < 0) {
            vrs_tours_free(tours, nb);
            return -1;
        }
        nb += kept;
    }
    nb = keep_window(lib, tours, nb, span->whole);
    if (nb >= 0)
        *out = tours;
    return nb;
}
