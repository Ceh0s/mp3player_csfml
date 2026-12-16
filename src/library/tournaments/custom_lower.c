/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the next round of a lower bracket of a free bracket, already linked
** ("Tour du bas" in its editor): the losers of the first column of the
** bracket over it who go nowhere, against its own winners who go nowhere
** when there are as many of them (crossed as in a double elimination),
** else the winners between them until there are
*/

#include "mp3player.h"

/*
** level : the lower bracket; matches whose loser falls into it (losers) or
** whose winner waits in it (winners), used : 2 * nb_matches + 1 outputs
*/
typedef struct lower_s {
    int *losers;
    int nb_losers;
    int *winners;
    int nb_winners;
    char *used;
    int rounds;
    int level;
} lower_t;

/*
** 1 if the loser of the match i falls into the bracket under its own (not
** a match for the third place, nor one after a lower bracket)
*/
static int falls(format_t const *fmt, int i)
{
    bmatch_t const *m = &fmt->matches[i];
    int from = 0;

    if (m->cond >= 0)
        return 0;
    for (int s = 0; s < 2; s++) {
        if (m->kind[s] != SRC_LOSE && m->kind[s] != SRC_WIN)
            continue;
        from = fmt->matches[m->value[s]].lower;
        if (m->kind[s] == SRC_LOSE ? from != m->lower - 1 : from > m->lower)
            return 0;
    }
    return 1;
}

/*
** the losers of one column only, the first one that has some
*/
static void waiting(format_t const *fmt, lower_t *low)
{
    int col = -1;
    int last = -1;

    for (int i = 0; i < fmt->nb_matches; i++) {
        if (fmt->matches[i].lower == low->level
            && fmt->matches[i].col != last) {
            last = fmt->matches[i].col;
            low->rounds++;
        }
        if (fmt->matches[i].lower == low->level && !low->used[2 * i])
            low->winners[low->nb_winners++] = i;
        if (fmt->matches[i].lower != low->level - 1
            || low->used[2 * i + 1] || !falls(fmt, i)
            || (col >= 0 && fmt->matches[i].col != col))
            continue;
        col = fmt->matches[i].col;
        low->losers[low->nb_losers++] = i;
    }
}

/*
** the column of the round: after those of its winners, not before that
** of its losers
*/
static int round_column(format_t const *fmt, lower_t const *low)
{
    int col = 0;

    for (int k = 0; k < low->nb_winners; k++)
        if (fmt->matches[low->winners[k]].col >= col)
            col = fmt->matches[low->winners[k]].col + 1;
    if (low->nb_losers > 0 && fmt->matches[low->losers[0]].col > col)
        col = fmt->matches[low->losers[0]].col;
    return col;
}

/*
** the loser met by the winner k: as in a double elimination when the
** rounds follow it (first lower bracket), else in the reverse order
*/
static int crossed(lower_t const *low, int k)
{
    int nb = low->nb_losers;
    int j = low->rounds;

    if (low->level == 1 && j % 2 == 1 && j < 24)
        return double_upper_feed(nb << (2 + j / 2), j, k);
    return nb - 1 - k;
}

/*
** the sides of the round in their order, two by match (kinds[i] SRC_NONE
** for a side left empty); returns their number
*/
static int sides_of(lower_t const *low, source_kind_t *kinds, int *values)
{
    int nb = 0;
    int cross = low->nb_winners > 0 && low->nb_winners <= low->nb_losers;

    for (int k = 0; k < low->nb_winners; k++) {
        kinds[nb] = SRC_WIN;
        values[nb++] = low->winners[k];
        if (!cross)
            continue;
        kinds[nb] = SRC_LOSE;
        values[nb++] = low->losers[crossed(low, k) % low->nb_losers];
    }
    if (low->nb_winners > low->nb_losers && nb % 2 == 1
        && low->nb_losers > 0) {
        kinds[nb] = SRC_LOSE;
        values[nb++] = low->losers[0];
    }
    if (low->nb_winners == 0)
        for (int k = 0; k < low->nb_losers; k++) {
            kinds[nb] = SRC_LOSE;
            values[nb++] = low->losers[k];
        }
    return nb;
}

/*
** the matches of the round added at the bottom of its column; their
** sources are all earlier, so they do not move
*/
static int add_round(format_t *fmt, lower_t const *low, source_kind_t *kinds,
    int *values)
{
    int col = round_column(fmt, low);
    int nb = sides_of(low, kinds, values);
    int added = 0;
    int i = 0;

    if (nb < 2)
        return 0;
    for (int k = 0; k < nb; k += 2) {
        i = custom_add(fmt, col, low->level);
        if (i < 0)
            return added;
        custom_link(fmt, i, 0, kinds[k], values[k]);
        if (k + 1 < nb)
            custom_link(fmt, i, 1, kinds[k + 1], values[k + 1]);
        added++;
    }
    return added;
}

/*
** returns the number of matches added, 0 if nobody is left to pair
*/
int custom_lower_round(format_t *fmt, int level)
{
    int size = 2 * fmt->nb_matches + 2;
    lower_t low = {malloc(size * sizeof(int)), 0,
        malloc(size * sizeof(int)), 0, malloc(size), 0, level};
    source_kind_t *kinds = malloc(size * sizeof(source_kind_t));
    int *values = malloc(size * sizeof(int));
    int added = 0;

    if (low.losers && low.winners && low.used && kinds && values) {
        custom_used(fmt, low.used);
        waiting(fmt, &low);
        added = add_round(fmt, &low, kinds, values);
    }
    free(low.losers);
    free(low.winners);
    free(low.used);
    free(kinds);
    free(values);
    return added;
}
