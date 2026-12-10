/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a free bracket made from a built-in format, to be changed afterwards:
** single elimination (match for the third place in option) or double
** elimination of size players (a power of 2, BRACKET_GEN_MAX at most),
** with the same places as the built-in ones; the reset of the grand
** final (in option) is played only if the side 2 of the grand final wins
** it
*/

#include "mp3player.h"

/* names of the last columns of a single elimination, from the end */
static char const *const single_names[4] = {"Finale", "Demi-finales",
    "Quarts de finale", "Huitièmes de finale"};

/*
** the room for the matches is made beforehand (start)
*/
static int add_match(format_t *fmt, int col)
{
    bmatch_t *m = &fmt->matches[fmt->nb_matches];

    memset(m, 0, sizeof(bmatch_t));
    m->col = col;
    m->bo = fmt->bo;
    m->cond = -1;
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

/*
** an empty bracket with room for nb matches and the places of the seeds
** of the first round (to free); NULL if the memory is missing (the
** bracket is not changed then)
*/
static int *start(format_t *fmt, int size, int nb)
{
    int *places = malloc(size * sizeof(int));

    if (!places || bracket_resize(fmt, nb) == 84) {
        free(places);
        return NULL;
    }
    seed_places(size, places);
    fmt->nb_matches = 0;
    fmt->nb_cols = 0;
    free(fmt->names);
    fmt->names = NULL;
    fmt->nb_names = 0;
    return places;
}

/*
** the first round, seeds placed as in the built-in formats (1-8, 4-5...)
*/
static void first_round(format_t *fmt, int size, int *index,
    int const *places)
{
    for (int k = 0; k < size / 2; k++) {
        index[k] = add_match(fmt, 0);
        set_side(fmt, index[k], 0, SRC_SEED, places[2 * k] + 1);
        set_side(fmt, index[k], 1, SRC_SEED, places[2 * k + 1] + 1);
    }
}

/*
** up[r * size + k] : index of the match k of the round r of the upper
** bracket, put in the column col; the rounds after the first one are
** added column by column by the caller
*/
static void upper_round(format_t *fmt, int *up, int const *size_r, int col)
{
    int size = size_r[0];
    int r = size_r[1];
    int *row = up + r * size;
    int const *before = up + (r - 1) * size;

    for (int k = 0; k < size >> (r + 1); k++) {
        row[k] = add_match(fmt, col);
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
    int rounds = rounds_of(size);
    int *up = NULL;
    int *places = NULL;
    int i = 0;

    if (size < 2 || size > BRACKET_GEN_MAX)
        return 84;
    up = malloc(sizeof(int) * size * (rounds + 1));
    places = up ? start(fmt, size, size - 1 + third) : NULL;
    if (!places) {
        free(up);
        return 84;
    }
    first_round(fmt, size, up, places);
    for (int r = 1; r < rounds; r++)
        upper_round(fmt, up, (int [2]){size, r}, r);
    if (third && rounds >= 2) {
        i = add_match(fmt, rounds - 1);
        set_side(fmt, i, 0, SRC_LOSE, up[(rounds - 2) * size]);
        set_side(fmt, i, 1, SRC_LOSE, up[(rounds - 2) * size + 1]);
    }
    for (int r = 0; r < rounds && r < 4; r++)
        custom_name_column(fmt, rounds - 1 - r, 0, single_names[r]);
    free(up);
    free(places);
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
        fmt->matches[i].lower = 1;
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
** grand final; the upper round r stands over the lower round that takes
** its losers (column 2r - 1, as stage_double.c)
*/
static void double_columns(format_t *fmt, int **rows, int size,
    int const *places, int reset)
{
    int rounds = rounds_of(size);
    int lower = 2 * (rounds - 1);
    int last = rounds > lower ? rounds : lower;
    int *up = rows[0];
    int *low = rows[1];
    int i = 0;

    first_round(fmt, size, up, places);
    if (lower > 0)
        lower_round(fmt, up, low, size, 0);
    for (int c = 1; c < last; c++) {
        if (c % 2 == 1 && (c + 1) / 2 < rounds)
            upper_round(fmt, up, (int [2]){size, (c + 1) / 2}, c);
        if (c < lower)
            lower_round(fmt, up, low, size, c);
    }
    i = add_match(fmt, last);
    set_side(fmt, i, 0, SRC_WIN, up[(rounds - 1) * size]);
    set_side(fmt, i, 1, SRC_WIN, low[(lower - 1) * size]);
    custom_name_column(fmt, last, 0, "Grande finale");
    if (!reset)
        return;
    custom_name_column(fmt, last + 1, 0, "Reset");
    reset = add_match(fmt, last + 1);
    set_side(fmt, reset, 0, SRC_WIN, i);
    set_side(fmt, reset, 1, SRC_LOSE, i);
    fmt->matches[reset].cond = i;
}

int custom_from_double(format_t *fmt, int size, int reset)
{
    int rounds = rounds_of(size);
    int *rows[2] = {NULL, NULL};
    int *places = NULL;
    int done = 84;

    if (size < 4 || size > BRACKET_GEN_MAX)
        return 84;
    rows[0] = malloc(sizeof(int) * size * (rounds + 1));
    rows[1] = malloc(sizeof(int) * size * (2 * rounds + 1));
    if (rows[0] && rows[1])
        places = start(fmt, size, 2 * size - 1);
    if (places) {
        double_columns(fmt, rows, size, places, reset);
        done = 0;
    }
    free(rows[0]);
    free(rows[1]);
    free(places);
    return done;
}
