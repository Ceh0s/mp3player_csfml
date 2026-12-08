/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** swiss phase paired by record (fmt.pairing): a record of a round is
** paired as soon as nobody can still come to it, without waiting for the
** whole round before (the 2-1 of round 4 once the 2-0 and the 1-1 of
** round 3 are played); records from the most wins down, the best seed
** against the worst one it never met (a rematch only if there is no
** other way); when they are odd the worst one goes down to the next
** record, or gets a bye in the last one; the matches of a round keep
** their room in the order of the records, so the games saved stay with
** their match whenever a record is paired
*/

#include "mp3player.h"

    #define BILAN_TRIES 100000

/*
** what is known of a seed before the round: its wins and losses after
** its first `round` rounds (the following one not played yet)
*/
typedef struct known_s {
    int wins;
    int losses;
    int round;
} known_t;

/*
** a record being paired: its players (seeds, best first), the rooms of
** the round already used, the player going down to the next record
*/
typedef struct bilan_s {
    stage_t *st;
    phase_t const *ph;
    known_t *known;
    int *list;
    int *taken;
    int *pairs;
    int round;
    int slot;
    int down;
    int tries;
} bilan_t;

static int still_in(stage_t const *st, known_t const *k)
{
    return k->wins < st->fmt.wins && k->losses < st->fmt.losses;
}

/*
** the records of each seed known before the round
*/
static void read_known(stage_t const *st, known_t *known, int round)
{
    tmatch_t const *m = NULL;
    int index = 0;

    for (int s = 0; s < st->nb_players; s++) {
        known[s] = (known_t){0, 0, 0};
        for (int r = 0; r < round && still_in(st, &known[s]); r++) {
            index = st->met[s * st->rounds + r];
            if (index < 0 || st->m[index].winner < 0)
                break;
            m = &st->m[index];
            known[s].wins += m->seeds[m->winner] == s;
            known[s].losses += m->seeds[m->winner] != s;
            known[s].round = r + 1;
        }
    }
}

/*
** 1 when no seed still waiting for a result may come to the record
** (wins, losses) of the round
*/
static int record_ready(stage_t const *st, known_t const *known, int wins,
    int round)
{
    int losses = round - wins;
    known_t const *k = NULL;

    for (int s = 0; s < st->nb_players; s++) {
        k = &known[s];
        if (k->round == round || !still_in(st, k))
            continue;
        if (wins >= k->wins && losses >= k->losses
            && wins - k->wins + losses - k->losses == round - k->round)
            return 0;
    }
    return 1;
}

/*
** each free player from the best meets the worst free one it may meet
** (strict: never met); returns 1 when all are paired
*/
static int pair_from(bilan_t *b, int nb, int strict)
{
    int i = 0;

    while (i < nb && b->taken[i])
        i++;
    if (i == nb)
        return 1;
    if (--b->tries < 0)
        return 0;
    b->taken[i] = 1;
    for (int j = nb - 1; j > i; j--) {
        if (b->taken[j] || (strict && swiss_met_before(b->st, b->list[i],
                b->list[j], b->round)))
            continue;
        b->taken[j] = 1;
        b->pairs[i] = j;
        if (pair_from(b, nb, strict))
            return 1;
        b->taken[j] = 0;
    }
    b->taken[i] = 0;
    return 0;
}

static int had_bye(stage_t const *st, int seed, int round)
{
    int index = 0;

    for (int r = 0; r < round; r++) {
        index = st->met[seed * st->rounds + r];
        if (index >= 0 && st->m[index].ids[1] == TOURNEY_BYE)
            return 1;
    }
    return 0;
}

/*
** the worst one of the list without a bye yet (the worst one if all had
** one), taken out of it
*/
static int take_bye(bilan_t *b, int *nb)
{
    int at = *nb - 1;
    int seed = 0;

    for (int i = *nb - 1; i >= 0; i--)
        if (!had_bye(b->st, b->list[i], b->round)) {
            at = i;
            break;
        }
    seed = b->list[at];
    for (int i = at; i < *nb - 1; i++)
        b->list[i] = b->list[i + 1];
    (*nb)--;
    return seed;
}

static void add_match(bilan_t *b, int const *seeds, int wins)
{
    tmatch_t *m = &b->st->m[b->st->base[b->round] + b->slot];

    swiss_set_match(b->st, b->ph, (int [2]){b->round, b->slot}, seeds);
    m->record[0] = wins;
    m->record[1] = b->round - wins;
    b->slot++;
}

/*
** the players of the record (and the one coming down), best seed first;
** returns their number
*/
static int members(bilan_t *b, int wins)
{
    int nb = 0;
    known_t const *k = NULL;

    for (int s = 0; s < b->st->nb_players; s++) {
        k = &b->known[s];
        if ((k->round == b->round && still_in(b->st, k) && k->wins == wins
                && k->losses == b->round - wins) || s == b->down) {
            b->list[nb] = s;
            nb++;
        }
    }
    b->down = -1;
    return nb;
}

/*
** last : 1 if no record is under this one in the round
*/
static void pair_record(bilan_t *b, int wins, int last)
{
    int nb = members(b, wins);
    int bye = -1;

    if (nb % 2 == 1 && !last) {
        nb--;
        b->down = b->list[nb];
    } else if (nb % 2 == 1)
        bye = take_bye(b, &nb);
    for (int strict = 1; strict >= 0; strict--) {
        for (int i = 0; i < nb; i++) {
            b->taken[i] = 0;
            b->pairs[i] = -1;
        }
        b->tries = BILAN_TRIES;
        if (pair_from(b, nb, strict))
            break;
    }
    for (int i = 0; i < nb; i++)
        if (b->pairs[i] > i)
            add_match(b, (int [2]){b->list[i], b->list[b->pairs[i]]}, wins);
    if (bye >= 0)
        add_match(b, (int [2]){bye, -1}, wins);
}

/*
** the records of the round from the most wins down, until one is not
** ready; returns the matches paired
*/
static int pair_round(bilan_t *b, tournament_t const *tour)
{
    stage_t *st = b->st;
    int most = b->round < st->fmt.wins - 1 ? b->round : st->fmt.wins - 1;
    int least = b->round - (st->fmt.losses - 1);

    least = least > 0 ? least : 0;
    read_known(st, b->known, b->round);
    for (int s = 0; s < st->nb_players; s++) {
        st->rank[s].wins = b->known[s].wins;
        st->rank[s].losses = b->known[s].losses;
    }
    b->slot = 0;
    b->down = -1;
    for (int wins = most; wins >= least; wins--) {
        if (!record_ready(st, b->known, wins, b->round))
            break;
        pair_record(b, wins, wins == least);
    }
    for (int i = st->base[b->round]; i < st->base[b->round] + b->slot; i++)
        stage_settle(tour, st, i);
    return b->slot;
}

static int all_out(stage_t const *st, known_t *known)
{
    read_known(st, known, st->rounds);
    for (int s = 0; s < st->nb_players; s++)
        if (still_in(st, &known[s]))
            return 0;
    return 1;
}

void swiss_bilan_play(tournament_t const *tour, phase_t const *ph,
    stage_t *st)
{
    int nb = st->nb_players + 1;
    bilan_t b = {st, ph, malloc(nb * sizeof(known_t)), malloc(nb
        * sizeof(int)), malloc(nb * sizeof(int)), malloc(nb * sizeof(int)),
        0, 0, -1, 0};
    float bottom = 0;

    if (b.known && b.list && b.taken && b.pairs) {
        for (b.round = 0; b.round < st->rounds; b.round++) {
            if (pair_round(&b, tour) == 0)
                break;
            st->cols = 3 + b.round;
            bottom = swiss_place_round(st, b.round);
            st->height = bottom > st->height ? bottom : st->height;
        }
        st->done = all_out(st, b.known);
    }
    free(b.known);
    free(b.list);
    free(b.taken);
    free(b.pairs);
}
