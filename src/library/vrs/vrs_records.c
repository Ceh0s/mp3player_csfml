/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** statistics of the players over every finished tournament ("Stats" of
** "Classement VRS"): prize money, tournaments won, matches, time and
** tournaments spent in the top of the VRS, head to head; the tournaments
** are read once with the VRS after each of them (vrs_hist_t), then the
** filters only go through these lists
*/

#include "mp3player.h"

static int by_int(void const *a, void const *b)
{
    int left = *(int const *)a;
    int right = *(int const *)b;

    return (left > right) - (left < right);
}

static int by_id(void const *a, void const *b)
{
    int left = ((vrs_t const *)a)->id;
    int right = ((vrs_t const *)b)->id;

    return (left > right) - (left < right);
}

void vrs_hist_free(vrs_hist_t *hist)
{
    for (int k = 0; k < hist->nb_days; k++)
        free(hist->days[k].players);
    free(hist->days);
    free(hist->before);
    if (hist->tours)
        vrs_tours_free(hist->tours, hist->nb_tours);
    memset(hist, 0, sizeof(vrs_hist_t));
}

/*
** the VRS after each tournament, oldest first (those ended at the same
** date count together), each sorted by id
*/
static int read_days(vrs_hist_t *hist)
{
    vrs_day_t *day = NULL;
    int first = 0;
    int count = 0;

    for (int k = hist->nb_tours - 1; k >= 0; k = first - 1) {
        first = k;
        while (first > 0 && hist->tours[first - 1].end == hist->tours[k].end)
            first--;
        count = hist->nb_tours - first;
        day = &hist->days[hist->nb_days];
        day->end = hist->tours[k].end;
        day->nb = vrs_from_tours(hist->tours + first, count > VRS_WINDOW
            ? VRS_WINDOW : count, 0, &day->players);
        if (day->nb < 0)
            return 84;
        qsort(day->players, day->nb, sizeof(vrs_t), &by_id);
        hist->nb_days++;
    }
    return 0;
}

/*
** the last VRS known when the tournament started (its first game), -1 if
** there was none
*/
static int day_before(vrs_hist_t const *hist, tournament_t const *tour)
{
    long start = tour->games[0].date;
    int day = -1;

    for (int i = 0; i < tour->nb_games; i++)
        if (tour->games[i].date < start)
            start = tour->games[i].date;
    for (int k = 0; k < hist->nb_days && hist->days[k].end <= start; k++)
        day = k;
    return day;
}

/*
** hist : emptied first, filled with every finished tournament of this
** kind (vrs_hist_free); returns 84 on error
*/
int vrs_hist_read(library_t *lib, elo_kind_t kind, vrs_hist_t *hist)
{
    vrs_span_t all = {0, 1};

    vrs_hist_free(hist);
    hist->nb_tours = vrs_tours_read(lib, kind, &all, &hist->tours);
    if (hist->nb_tours < 0) {
        hist->nb_tours = 0;
        return 84;
    }
    hist->days = calloc(hist->nb_tours + 1, sizeof(vrs_day_t));
    hist->before = malloc((hist->nb_tours + 1) * sizeof(int));
    if (!hist->days || !hist->before || read_days(hist) == 84) {
        vrs_hist_free(hist);
        return 84;
    }
    for (int i = 0; i < hist->nb_tours; i++)
        hist->before[i] = day_before(hist, hist->tours[i].tour);
    return 0;
}

/*
** place of a player in the VRS of a day (-1 : before the first one), 0 if
** it is not in it
*/
int vrs_day_place(vrs_hist_t const *hist, int day, int id)
{
    vrs_t key = {.id = id};
    vrs_t const *found = NULL;

    if (day < 0 || day >= hist->nb_days)
        return 0;
    found = bsearch(&key, hist->days[day].players, hist->days[day].nb,
        sizeof(vrs_t), &by_id);
    return found ? found->place : 0;
}

static int in_list(int const *ids, int nb, int id)
{
    for (int i = 0; i < nb; i++)
        if (ids[i] == id)
            return 1;
    return 0;
}

static int in_period(rec_filter_t const *f, long date)
{
    return (f->from <= 0 || date >= f->from) && (f->to <= 0 || date < f->to);
}

static int tour_counts(rec_filter_t const *f, tournament_t const *tour)
{
    if (f->tier > 0 && tour->tier != f->tier)
        return 0;
    return !f->tours || in_list(f->tours, f->nb_tours, tour->id);
}

/*
** id met in the tournament t is one of the opponents wanted
*/
static int versus(vrs_hist_t const *hist, rec_filter_t const *f, int t,
    int id)
{
    int place = 0;

    if (f->versus && !in_list(f->versus, f->nb_versus, id))
        return 0;
    if (f->versus_top <= 0)
        return 1;
    place = vrs_day_place(hist, hist->before[t], id);
    return place > 0 && place <= f->versus_top;
}

static int rec_by_id(void const *a, void const *b)
{
    return by_int(&((vrs_rec_t const *)a)->id, &((vrs_rec_t const *)b)->id);
}

static vrs_rec_t *find(vrs_rec_t *recs, int nb, int id)
{
    vrs_rec_t key = {.id = id};

    return bsearch(&key, recs, nb, sizeof(vrs_rec_t), &rec_by_id);
}

/*
** every player of every tournament once, sorted by id; returns their
** number, -1 on error
*/
static int all_players(vrs_hist_t const *hist, vrs_rec_t **out)
{
    int most = 0;
    int nb = 0;
    int *ids = NULL;

    for (int t = 0; t < hist->nb_tours; t++)
        most += hist->tours[t].nb_prizes;
    ids = malloc((most + 1) * sizeof(int));
    *out = calloc(most + 1, sizeof(vrs_rec_t));
    if (!ids || !*out) {
        free(ids);
        return -1;
    }
    most = 0;
    for (int t = 0; t < hist->nb_tours; t++)
        for (int i = 0; i < hist->tours[t].nb_prizes; i++)
            if (hist->tours[t].prizes[i].a > 0)
                ids[most++] = hist->tours[t].prizes[i].a;
    qsort(ids, most, sizeof(int), &by_int);
    for (int i = 0; i < most; i++)
        if (i == 0 || ids[i] != ids[i - 1])
            (*out)[nb++].id = ids[i];
    free(ids);
    return nb;
}

/*
** the prizes of a tournament ended in the period, then its matches played
** in it
*/
static void add_tour(vrs_hist_t const *hist, rec_filter_t const *f, int t,
    vrs_rec_t *recs, int nb)
{
    vrs_tour_t const *read = &hist->tours[t];
    vrs_entry_t const *e = NULL;
    vrs_rec_t *rec = NULL;

    for (int i = 0; i < read->nb_prizes && in_period(f, read->end); i++) {
        e = &read->prizes[i];
        rec = find(recs, nb, e->a);
        if (!rec)
            continue;
        rec->prize += e->value;
        rec->played++;
        rec->won += e->b == 1 && e->order == 1;
    }
    for (int i = 0; i < read->nb_matches; i++) {
        e = &read->matches[i];
        if (e->a == e->b || !in_period(f, e->date))
            continue;
        rec = find(recs, nb, e->a);
        if (rec)
            rec->wins += versus(hist, f, t, e->b);
        rec = find(recs, nb, e->b);
        if (rec)
            rec->losses += versus(hist, f, t, e->a);
    }
}

/*
** the VRS of the day k is the one of the moment until the next one (until
** now for the last one): the time of the period spent in it, and the
** tournaments counted after which it was made
*/
static void add_day(vrs_hist_t const *hist, rec_filter_t const *f, int k,
    vrs_rec_t *recs, int nb)
{
    vrs_day_t const *day = &hist->days[k];
    long from = day->end > f->from ? day->end : f->from;
    long to = k + 1 < hist->nb_days ? hist->days[k + 1].end : time(NULL);
    int tours = 0;
    vrs_rec_t *rec = NULL;

    if (f->to > 0 && to > f->to)
        to = f->to;
    for (int t = 0; t < hist->nb_tours; t++)
        tours += hist->tours[t].end == day->end && in_period(f, day->end)
            && tour_counts(f, hist->tours[t].tour);
    for (int i = 0; i < day->nb; i++) {
        if (day->players[i].place > f->top)
            continue;
        rec = find(recs, nb, day->players[i].id);
        if (!rec)
            continue;
        rec->top_time += to > from ? to - from : 0;
        rec->top_tours += tours;
    }
}

/*
** out : the statistics of every player (to free), sorted by id; the time
** in the top only follows the period; returns their number, -1 on error
*/
int vrs_records(vrs_hist_t const *hist, rec_filter_t const *f,
    vrs_rec_t **out)
{
    int nb = all_players(hist, out);

    if (nb < 0) {
        free(*out);
        *out = NULL;
        return -1;
    }
    for (int t = 0; t < hist->nb_tours; t++)
        if (tour_counts(f, hist->tours[t].tour))
            add_tour(hist, f, t, *out, nb);
    for (int k = 0; k < hist->nb_days; k++)
        add_day(hist, f, k, *out, nb);
    return nb;
}

static int by_matches(void const *a, void const *b)
{
    vrs_rec_t const *left = a;
    vrs_rec_t const *right = b;
    int diff = right->wins + right->losses - left->wins - left->losses;

    if (diff != 0)
        return diff;
    if (left->wins != right->wins)
        return right->wins - left->wins;
    return rec_by_id(a, b);
}

/*
** out : the opponents of the player id met under this filter (wins /
** losses : those of id against each one, last : date of their last
** match), the most met first (to free); returns their number, -1 on error
*/
int vrs_duels(vrs_hist_t const *hist, rec_filter_t const *f, int id,
    vrs_rec_t **out)
{
    int nb = all_players(hist, out);
    int kept = 0;
    vrs_entry_t const *e = NULL;
    vrs_rec_t *rec = NULL;

    for (int t = 0; nb > 0 && t < hist->nb_tours; t++)
        for (int i = 0; tour_counts(f, hist->tours[t].tour)
            && i < hist->tours[t].nb_matches; i++) {
            e = &hist->tours[t].matches[i];
            if (e->a == e->b || (e->a != id && e->b != id)
                || !in_period(f, e->date))
                continue;
            rec = find(*out, nb, e->a == id ? e->b : e->a);
            if (!rec || !versus(hist, f, t, rec->id))
                continue;
            rec->wins += e->a == id;
            rec->losses += e->b == id;
            rec->last = e->date > rec->last ? e->date : rec->last;
        }
    for (int i = 0; i < nb; i++)
        if ((*out)[i].wins + (*out)[i].losses > 0)
            (*out)[kept++] = (*out)[i];
    if (nb < 0) {
        free(*out);
        *out = NULL;
        return -1;
    }
    qsort(*out, kept, sizeof(vrs_rec_t), &by_matches);
    return kept;
}
