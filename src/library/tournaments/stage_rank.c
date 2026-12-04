/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** standings of the phases where everybody plays several matches (groups,
** swiss): the record of each player, then its order by the tie-breakers
** of the format, one after the other (head to head counts only the
** matches between the players still level), the seed at last
*/

#include "mp3player.h"

/*
** wins, losses and games of the matches m[from .. to) for each player
** (st->rank by seed; a bye won counts as a win), then the Buchholz: the
** wins of its opponents
*/
void stage_tally(stage_t *st, int from, int to)
{
    tmatch_t const *m = NULL;
    tplace_t *p = NULL;

    for (int i = from; i < to; i++) {
        m = &st->m[i];
        for (int s = 0; s < 2; s++) {
            if (m->seeds[s] < 0)
                continue;
            p = &st->rank[m->seeds[s]];
            p->games += m->wins[s] - m->wins[1 - s];
            p->wins += m->winner == s;
            p->losses += m->winner == 1 - s;
        }
    }
    for (int i = from; i < to; i++) {
        m = &st->m[i];
        if (m->winner < 0 || m->seeds[0] < 0 || m->seeds[1] < 0)
            continue;
        st->rank[m->seeds[0]].buchholz += st->rank[m->seeds[1]].wins;
        st->rank[m->seeds[1]].buchholz += st->rank[m->seeds[0]].wins;
    }
}

/*
** a win of the match m between two players of the block (slot : place
** in the block of each seed, -1 out of it)
*/
static void count_win(tmatch_t const *m, int const *slot, int *keys)
{
    if (m->winner < 0 || m->seeds[0] < 0 || m->seeds[1] < 0)
        return;
    if (slot[m->seeds[0]] >= 0 && slot[m->seeds[1]] >= 0)
        keys[slot[m->seeds[m->winner]]]++;
}

/*
** keys[i] = wins of seeds[i] in the matches against the players of the
** block only: the matches of each one in swiss (met, each match seen from
** its winner), else all of them
*/
static void head_to_head(stage_t const *st, int const *seeds, int nb,
    int const *range, int *keys)
{
    int *slot = malloc((st->nb_players + 1) * sizeof(int));
    int match = 0;

    for (int i = 0; i < nb; i++)
        keys[i] = 0;
    if (!slot)
        return;
    for (int i = 0; i < st->nb_players; i++)
        slot[i] = -1;
    for (int i = 0; i < nb; i++)
        slot[seeds[i]] = i;
    for (int i = 0; i < nb && st->fmt.type == FMT_SWISS; i++)
        for (int r = 0; r < st->rounds; r++) {
            match = st->met[seeds[i] * st->rounds + r];
            if (match >= 0 && st->m[match].winner >= 0
                && st->m[match].seeds[st->m[match].winner] == seeds[i])
                count_win(&st->m[match], slot, keys);
        }
    for (int i = range[0]; i < range[1] && st->fmt.type != FMT_SWISS; i++)
        count_win(&st->m[i], slot, keys);
    free(slot);
}

static int key_of(stage_t const *st, int const *seeds, int const *range,
    int i)
{
    tplace_t const *p = &st->rank[seeds[i]];

    switch (st->fmt.ties[range[2]]) {
    case TIE_WINS:
        return p->wins;
    case TIE_BUCHHOLZ:
        return p->buchholz;
    case TIE_GAMES:
        return p->games;
    case TIE_SEED:
        return -seeds[i];
    default:
        return 0;
    }
}

/*
** by key, the best first, the best seed first when level (insertion
** sort: the blocks are small)
*/
static void sort_keys(int *seeds, int *keys, int nb)
{
    int seed = 0;
    int key = 0;
    int k = 0;

    for (int i = 1; i < nb; i++) {
        seed = seeds[i];
        key = keys[i];
        k = i - 1;
        while (k >= 0 && (keys[k] < key || (keys[k] == key
            && seeds[k] > seed))) {
            seeds[k + 1] = seeds[k];
            keys[k + 1] = keys[k];
            k--;
        }
        seeds[k + 1] = seed;
        keys[k + 1] = key;
    }
}

/*
** range : first and end of the matches to read, then the tie-breaker
** used (its level)
*/
static void rank_level(stage_t *st, int *seeds, int nb, int const *range)
{
    int *keys = NULL;
    int next[3] = {range[0], range[1], range[2] + 1};
    int start = 0;

    if (nb < 2 || range[2] >= FORMAT_TIES)
        return;
    keys = malloc(nb * sizeof(int));
    if (!keys)
        return;
    if (st->fmt.ties[range[2]] == TIE_H2H)
        head_to_head(st, seeds, nb, range, keys);
    else
        for (int i = 0; i < nb; i++)
            keys[i] = key_of(st, seeds, range, i);
    sort_keys(seeds, keys, nb);
    for (int i = 1; i <= nb; i++)
        if (i == nb || keys[i] != keys[start]) {
            rank_level(st, seeds + start, i - start, next);
            start = i;
        }
    free(keys);
}

/*
** seeds : the players to order (indices of seeds), first by their seed;
** range : the matches where they played
*/
void stage_rank_block(stage_t *st, int *seeds, int nb, int const *range)
{
    int level[3] = {range[0], range[1], 0};
    int *keys = malloc((nb + 1) * sizeof(int));

    if (!keys)
        return;
    for (int i = 0; i < nb; i++)
        keys[i] = -seeds[i];
    sort_keys(seeds, keys, nb);
    free(keys);
    rank_level(st, seeds, nb, level);
}
