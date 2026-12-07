/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a free bracket made from a built-in format, to be changed afterwards:
** single elimination (match for the third place in option) or double
** elimination of size players (a power of 2), with the same places as
** the built-in ones; the grand final is never played again (a match
** played only on a result cannot be written in a free bracket)
*/

#include "mp3player.h"

static int add_match(format_t *fmt, int col)
{
    bmatch_t *m = &fmt->matches[fmt->nb_matches];

    memset(m, 0, sizeof(bmatch_t));
    m->col = col;
    m->bo = fmt->bo;
    if (col + 1 > fmt->nb_cols)
        fmt->nb_cols = col + 1;
    fmt->nb_matches++;
    return fmt->nb_matches - 1;
}

static void set_side(format_t *fmt, int i, int side, int kind, int value)
{
    fmt->matches[i].kind[side] = kind;
    fmt->matches[i].value[side] = value;
}

static void clear(format_t *fmt)
{
    fmt->nb_matches = 0;
    fmt->nb_cols = 0;
}

/*
** the first round, seeds placed as in the built-in formats (1-8, 4-5...)
*/
static void first_round(format_t *fmt, int size, int *index)
{
    int places[2 * BRACKET_MAX];

    seed_places(size, places);
    for (int k = 0; k < size / 2; k++) {
        index[k] = add_match(fmt, 0);
        set_side(fmt, index[k], 0, SRC_SEED, places[2 * k] + 1);
        set_side(fmt, index[k], 1, SRC_SEED, places[2 * k + 1] + 1);
    }
}

/*
** up[r * size + k] : index of the match k of the round r of the upper
** bracket; the rounds after the first one are added column by column by
** the caller
*/
static void upper_round(format_t *fmt, int *up, int size, int r)
{
    int *row = up + r * size;
    int const *before = up + (r - 1) * size;

    for (int k = 0; k < size >> (r + 1); k++) {
        row[k] = add_match(fmt, r);
        set_side(fmt, row[k], 0, SRC_WIN, before[2 * k]);
        set_side(fmt, row[k], 1, SRC_WIN, before[2 * k + 1]);
    }
}

static int rounds_of(int size)
{
    int rounds = 0;

    while ((1 << rounds) < size)
        rounds++;
    return rounds;
}

int custom_from_single(format_t *fmt, int size, int third)
{
    int *up = malloc(sizeof(int) * size * (rounds_of(size) + 1));
    int rounds = rounds_of(size);
    int i = 0;

    if (!up || size < 2 || size - 1 + third > BRACKET_MAX) {
        free(up);
        return 84;
    }
    clear(fmt);
    first_round(fmt, size, up);
    for (int r = 1; r < rounds; r++)
        upper_round(fmt, up, size, r);
    if (third && rounds >= 2) {
        i = add_match(fmt, rounds - 1);
        set_side(fmt, i, 0, SRC_LOSE, up[(rounds - 2) * size]);
        set_side(fmt, i, 1, SRC_LOSE, up[(rounds - 2) * size + 1]);
    }
    free(up);
    return 0;
}

/*
** the round j of the lower bracket (matches size >> (2 + j / 2)): the
** losers of the first upper round, then one round out of two the
** losers of an upper round against its own winners
*/
static void lower_round(format_t *fmt, int const *up, int *low, int size,
    int j)
{
    int nb = size >> (2 + j / 2);
    int *row = low + j * size;
    int const *before = low + (j - 1) * size;
    int i = 0;

    for (int k = 0; k < nb; k++) {
        i = add_match(fmt, j);
        row[k] = i;
        if (j == 0) {
            set_side(fmt, i, 0, SRC_LOSE, up[2 * k]);
            set_side(fmt, i, 1, SRC_LOSE, up[2 * k + 1]);
        } else if (j % 2 == 1) {
            set_side(fmt, i, 0, SRC_WIN, before[k]);
            set_side(fmt, i, 1, SRC_LOSE, up[(j + 1) / 2 * size
                + double_upper_feed(size, j, k)]);
        } else {
            set_side(fmt, i, 0, SRC_WIN, before[2 * k]);
            set_side(fmt, i, 1, SRC_WIN, before[2 * k + 1]);
        }
    }
}

/*
** column by column: the upper round then the lower round of the column
** (an upper loser comes before the lower match that takes it), then the
** grand final
*/
static void double_columns(format_t *fmt, int *up, int *low, int size)
{
    int rounds = rounds_of(size);
    int lower = 2 * (rounds - 1);
    int last = rounds > lower ? rounds : lower;
    int i = 0;

    first_round(fmt, size, up);
    if (lower > 0)
        lower_round(fmt, up, low, size, 0);
    for (int c = 1; c < last; c++) {
        if (c < rounds)
            upper_round(fmt, up, size, c);
        if (c < lower)
            lower_round(fmt, up, low, size, c);
    }
    i = add_match(fmt, last);
    set_side(fmt, i, 0, SRC_WIN, up[(rounds - 1) * size]);
    set_side(fmt, i, 1, SRC_WIN, low[(lower - 1) * size]);
}

int custom_from_double(format_t *fmt, int size)
{
    int rounds = rounds_of(size);
    int *up = malloc(sizeof(int) * size * (rounds + 1));
    int *low = malloc(sizeof(int) * size * (2 * rounds + 1));

    if (!up || !low || size < 4 || 2 * size - 1 > BRACKET_MAX) {
        free(up);
        free(low);
        return 84;
    }
    clear(fmt);
    double_columns(fmt, up, low, size);
    free(up);
    free(low);
    return 0;
}
