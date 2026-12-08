/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** pairs of a round of a swiss phase: the players still in, by wins, then
** Buchholz, then seed; a bye for the last one who never had one when
** they are odd; then each free player meets the worst of its record that
** it never met (the one left over goes down to the next record), with a
** search going back when it is stuck; rematches only if there is no
** other way
*/

#include "mp3player.h"

    #define PAIR_TRIES 100000

/*
** order : seeds in their order, wins : wins of each one (records)
** taken : 1 once paired, pairs[i] : place paired with the place i
** strict : no rematch, tries : left before giving up
*/
typedef struct pairing_s {
    stage_t const *st;
    int round;
    int *order;
    int *wins;
    int *taken;
    int *pairs;
    int nb;
    int strict;
    int tries;
} pairing_t;

typedef struct pair_key_s {
    int wins;
    int buchholz;
    int seed;
} pair_key_t;

static int by_record(void const *a, void const *b)
{
    pair_key_t const *left = a;
    pair_key_t const *right = b;

    if (left->wins != right->wins)
        return right->wins - left->wins;
    if (left->buchholz != right->buchholz)
        return right->buchholz - left->buchholz;
    return left->seed - right->seed;
}

/*
** 1 if the seeds a and b met before the round (b = -1: if a had a bye)
*/
int swiss_met_before(stage_t const *st, int a, int b, int round)
{
    tmatch_t const *m = NULL;

    for (int r = 0; r < round; r++) {
        if (st->met[a * st->rounds + r] < 0)
            continue;
        m = &st->m[st->met[a * st->rounds + r]];
        if (m->seeds[0] == b || m->seeds[1] == b)
            return 1;
    }
    return 0;
}

/*
** the players still in, in their order; returns their number
*/
static int still_in(stage_t const *st, int *order, int *wins)
{
    pair_key_t *keys = malloc((st->nb_players + 1) * sizeof(pair_key_t));
    tplace_t const *p = NULL;
    int nb = 0;

    if (!keys)
        return 0;
    for (int i = 0; i < st->nb_players; i++) {
        p = &st->rank[i];
        if (p->wins >= st->fmt.wins || p->losses >= st->fmt.losses)
            continue;
        keys[nb] = (pair_key_t){p->wins, p->buchholz, i};
        nb++;
    }
    qsort(keys, nb, sizeof(pair_key_t), &by_record);
    for (int i = 0; i < nb; i++) {
        order[i] = keys[i].seed;
        wins[i] = keys[i].wins;
    }
    free(keys);
    return nb;
}

/*
** the last one in the order who never had a bye (the last one if all
** had one) goes out of it, to the end
*/
static void pick_bye(pairing_t *pr, int *order, int nb)
{
    int bye = nb - 1;
    int seed = 0;
    int wins = 0;

    for (int i = nb - 1; i >= 0; i--)
        if (!swiss_met_before(pr->st, order[i], -1, pr->round)) {
            bye = i;
            break;
        }
    seed = order[bye];
    wins = pr->wins[bye];
    for (int i = bye; i < nb - 1; i++) {
        order[i] = order[i + 1];
        pr->wins[i] = pr->wins[i + 1];
    }
    order[nb - 1] = seed;
    pr->wins[nb - 1] = wins;
}

static int group_end(pairing_t const *pr, int start)
{
    int end = start;

    while (end < pr->nb && pr->wins[end] == pr->wins[start])
        end++;
    return end;
}

/*
** pairs every free place from i on; returns 1 if it worked
*/
static int pair_from(pairing_t *pr, int i)
{
    int end = 0;

    while (i < pr->nb && pr->taken[i])
        i++;
    if (i >= pr->nb)
        return 1;
    pr->taken[i] = 1;
    for (int start = i + 1; start < pr->nb && pr->tries > 0; start = end) {
        end = group_end(pr, start);
        for (int j = end - 1; j >= start && pr->tries > 0; j--) {
            if (pr->taken[j] || (pr->strict && swiss_met_before(pr->st,
                pr->order[i], pr->order[j], pr->round)))
                continue;
            pr->tries--;
            pr->taken[j] = 1;
            pr->pairs[i] = j;
            if (pair_from(pr, i + 1))
                return 1;
            pr->taken[j] = 0;
        }
    }
    pr->taken[i] = 0;
    return 0;
}

/*
** out : seeds two by two, the first one the best placed, then the bye
** alone at the end; returns the number of seeds in out (0 = nobody is
** left, the phase is over)
*/
static int write_pairs(pairing_t *pr, int *out)
{
    int nb = 0;

    for (int i = 0; i < pr->nb; i++)
        pr->taken[i] = 0;
    for (int i = 0; i < pr->nb; i++) {
        if (pr->taken[i])
            continue;
        pr->taken[i] = 1;
        pr->taken[pr->pairs[i]] = 1;
        out[nb] = pr->order[i];
        out[nb + 1] = pr->order[pr->pairs[i]];
        nb += 2;
    }
    return nb;
}

static int run(pairing_t *pr, int *out)
{
    for (pr->strict = 1; pr->strict >= 0; pr->strict--) {
        pr->tries = PAIR_TRIES;
        memset(pr->taken, 0, pr->nb * sizeof(int));
        if (pair_from(pr, 0))
            return write_pairs(pr, out);
    }
    return 0;
}

int swiss_pairs(stage_t const *st, int round, int *out)
{
    int nb = st->nb_players + 1;
    int *room = malloc(4 * nb * sizeof(int));
    pairing_t pr = {st, round, room, room + nb, room + 2 * nb, room + 3 * nb,
        0, 1, 0};
    int count = 0;

    if (!room)
        return 0;
    pr.nb = still_in(st, pr.order, pr.wins);
    count = pr.nb;
    if (pr.nb % 2 == 1) {
        pick_bye(&pr, pr.order, pr.nb);
        pr.nb--;
        out[pr.nb] = pr.order[pr.nb];
    }
    if (pr.nb > 0 && run(&pr, out) != pr.nb)
        count = 0;
    free(room);
    return count;
}
