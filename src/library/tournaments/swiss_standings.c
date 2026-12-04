/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** standings of a swiss phase: by wins - losses, then wins (3-0, 3-1,
** 3-2, 2-3...), the players of the same record by the tie-breakers of
** the format; each final record shares a range of places (3-0: 1-2,
** 3-1: 3-5...), given once nobody still in can end with it
*/

#include "mp3player.h"

typedef struct table_key_s {
    int diff;
    int wins;
    int seed;
} table_key_t;

static int by_record(void const *a, void const *b)
{
    table_key_t const *left = a;
    table_key_t const *right = b;

    if (left->diff != right->diff)
        return right->diff - left->diff;
    if (left->wins != right->wins)
        return right->wins - left->wins;
    return left->seed - right->seed;
}

/*
** places[0 .. nb_players) = the seeds in the order of the table
*/
static int table_order(stage_t *st)
{
    int nb = st->nb_players;
    table_key_t *keys = malloc((nb + 1) * sizeof(table_key_t));
    tplace_t const *p = NULL;
    int start = 0;

    if (!keys)
        return 84;
    for (int i = 0; i < nb; i++) {
        p = &st->rank[i];
        keys[i] = (table_key_t){p->wins - p->losses, p->wins, i};
    }
    qsort(keys, nb, sizeof(table_key_t), &by_record);
    for (int i = 0; i < nb; i++)
        st->places[i] = keys[i].seed;
    for (int i = 1; i <= nb; i++)
        if (i == nb || keys[i].diff != keys[start].diff
            || keys[i].wins != keys[start].wins) {
            stage_rank_block(st, st->places + start, i - start,
                (int [2]){0, st->nb});
            start = i;
        }
    free(keys);
    return 0;
}

/*
** count[l] : qualified with l losses, count[W + w] : out with w wins;
** first[0] / [1] : fewest losses / wins of those still in
*/
static void count_records(stage_t const *st, int *count, int *first)
{
    tplace_t const *p = NULL;

    first[0] = st->fmt.losses;
    first[1] = st->fmt.wins;
    for (int i = 0; i < st->nb_players; i++) {
        p = &st->rank[i];
        if (p->wins >= st->fmt.wins)
            count[p->losses]++;
        else if (p->losses >= st->fmt.losses)
            count[st->fmt.losses + p->wins]++;
        if (p->wins >= st->fmt.wins || p->losses >= st->fmt.losses)
            continue;
        first[0] = p->losses < first[0] ? p->losses : first[0];
        first[1] = p->wins < first[1] ? p->wins : first[1];
    }
}

static void place_of(stage_t const *st, tplace_t *p, int const *count,
    int const *first)
{
    int before = 0;
    int out = st->fmt.losses;

    if (p->wins >= st->fmt.wins) {
        p->out = 2;
        for (int l = 0; l < p->losses; l++)
            before += count[l];
        if (p->losses < first[0]) {
            p->place = before + 1;
            p->last = before + count[p->losses];
        }
        return;
    }
    if (p->losses < st->fmt.losses)
        return;
    p->out = 1;
    for (int w = 0; w < p->wins; w++)
        before += count[out + w];
    if (p->wins < first[1]) {
        p->last = st->nb_players - before;
        p->place = p->last - count[out + p->wins] + 1;
    }
}

/*
** rank put in the order of the table, places[nb_players + seed] = its
** line
*/
static int reorder(stage_t *st)
{
    int nb = st->nb_players;
    tplace_t *copy = malloc((nb + 1) * sizeof(tplace_t));

    if (!copy)
        return 84;
    for (int i = 0; i < nb; i++)
        copy[i] = st->rank[st->places[i]];
    memcpy(st->rank, copy, nb * sizeof(tplace_t));
    for (int i = 0; i < nb; i++)
        st->places[nb + st->rank[i].seed] = i;
    free(copy);
    return 0;
}

int swiss_standings(stage_t *st)
{
    int *count = calloc(st->fmt.wins + st->fmt.losses + 1, sizeof(int));
    int first[2] = {0, 0};

    if (!count || table_order(st) == 84) {
        free(count);
        return 84;
    }
    count_records(st, count, first);
    for (int i = 0; i < st->nb_players; i++)
        place_of(st, &st->rank[i], count, first);
    free(count);
    return reorder(st);
}
