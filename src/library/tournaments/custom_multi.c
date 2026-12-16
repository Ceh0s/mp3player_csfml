/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a free bracket where a player is out after X defeats ("X élimination"):
** the upper and the first lower brackets of a double elimination, then
** each other lower bracket takes the losers of the one over it as they
** come; at the end the winner of the last lower bracket climbs back: a
** final against the winner of each bracket over it, up to the grand final
*/

#include "mp3player.h"

/*
** one who waits: the winner or the loser of a match
*/
typedef struct entrant_s {
    source_kind_t kind;
    int match;
} entrant_t;

/*
** top[k] : winner of the bracket k, wait / next : those who wait in the
** bracket being made, before and after a column (nb_wait / nb_next),
** drops : losers who fall into it in this column
*/
typedef struct multi_s {
    format_t *fmt;
    entrant_t top[LOWER_MAX + 1];
    entrant_t *wait;
    int nb_wait;
    entrant_t *next;
    int nb_next;
    entrant_t *drops;
    int nb_drops;
    int level;
} multi_t;

/*
** the fewest players (a power of 2) so that each lower bracket has a
** match; losses : 0 for a single elimination
*/
int custom_multi_least(int losses)
{
    int size = losses < 2 ? 2 : 4;

    while (size < losses + 1)
        size *= 2;
    return size;
}

/*
** the matches are sorted once they are all made (custom_sort)
*/
static int add(multi_t *mu, int col, entrant_t a, entrant_t b)
{
    format_t *fmt = mu->fmt;
    bmatch_t *m = &fmt->matches[fmt->nb_matches];

    memset(m, 0, sizeof(bmatch_t));
    m->col = col;
    m->bo = fmt->bo;
    m->cond = -1;
    m->lower = mu->level;
    m->kind[0] = a.kind;
    m->value[0] = a.match;
    m->kind[1] = b.kind;
    m->value[1] = b.match;
    if (col + 1 > fmt->nb_cols)
        fmt->nb_cols = col + 1;
    fmt->nb_matches++;
    return fmt->nb_matches - 1;
}

static void play(multi_t *mu, int col, entrant_t a, entrant_t b)
{
    mu->next[mu->nb_next] = (entrant_t){SRC_WIN, add(mu, col, a, b)};
    mu->nb_next++;
}

/*
** those who wait against the losers who fall (in the reverse order), the
** others between them; one left alone plays first in the next column
*/
static void column(multi_t *mu, int col)
{
    int both = mu->nb_wait < mu->nb_drops ? mu->nb_wait : mu->nb_drops;
    entrant_t *left = mu->nb_wait > both ? mu->wait + both : mu->drops;
    int nb = mu->nb_wait + mu->nb_drops - 2 * both;
    entrant_t *swap = mu->wait;

    mu->nb_next = 0;
    if (nb % 2 == 1) {
        mu->next[0] = left[nb - 1];
        mu->nb_next = 1;
    }
    for (int i = 0; i < both; i++)
        play(mu, col, mu->wait[i], mu->drops[mu->nb_drops - 1 - i]);
    for (int i = 0; i + 1 < nb; i += 2)
        play(mu, col, left[i], left[i + 1]);
    mu->wait = mu->next;
    mu->nb_wait = mu->nb_next;
    mu->next = swap;
}

/*
** the bracket mu->level, from the matches of the one over it: from the
** index first to end, by column
*/
static void lower_bracket(multi_t *mu, int first, int end)
{
    bmatch_t const *matches = mu->fmt->matches;

    mu->nb_wait = 0;
    for (int col = 0; first < end || mu->nb_wait > 1; col++) {
        mu->nb_drops = 0;
        for (; first < end && matches[first].col == col; first++)
            if (matches[first].lower == mu->level - 1) {
                mu->drops[mu->nb_drops] = (entrant_t){SRC_LOSE, first};
                mu->nb_drops++;
            }
        column(mu, col);
    }
    mu->top[mu->level] = mu->wait[0];
}

/*
** from the last lower bracket up to the grand final; reset : 1 to play
** each final again when the one from below wins it
*/
static void finals(multi_t *mu, int losses, int reset)
{
    format_t *fmt = mu->fmt;
    entrant_t up = mu->top[losses - 1];
    char name[COLUMN_NAME];
    int col = fmt->nb_cols;
    int i = 0;

    for (int k = losses - 2; k >= 0; k--) {
        mu->level = k;
        snprintf(name, sizeof(name), k > 1 ? "Finale du bas %d" : k == 1
            ? "Finale du bas" : "Grande finale", k);
        custom_name_column(fmt, col, k, name);
        i = add(mu, col, mu->top[k], up);
        col++;
        if (reset) {
            custom_name_column(fmt, col, k, "Reset");
            i = add(mu, col, (entrant_t){SRC_WIN, i}, (entrant_t){SRC_LOSE, i});
            fmt->matches[i].cond = i - 1;
            col++;
        }
        up = (entrant_t){SRC_WIN, i};
    }
}

/*
** the double elimination without its grand final, which gives the winners
** of its two brackets
*/
static void first_brackets(multi_t *mu)
{
    format_t *fmt = mu->fmt;
    bmatch_t const *final = &fmt->matches[fmt->nb_matches - 1];

    for (int s = 0; s < 2; s++)
        mu->top[s] = (entrant_t){final->kind[s], final->value[s]};
    custom_name_column(fmt, final->col, 0, "");
    fmt->nb_cols = final->col;
    fmt->nb_matches--;
}

/*
** size : a power of 2, custom_multi_least at least; returns 84 if it
** cannot be made
*/
int custom_from_multi(format_t *fmt, int size, int losses, int reset)
{
    multi_t mu = {0};
    entrant_t *room = NULL;
    int first = 0;
    int end = 0;

    if (losses == 2)
        return custom_from_double(fmt, size, reset);
    if (losses < 2 || losses > LOWER_MAX + 1
        || size < custom_multi_least(losses))
        return 84;
    room = malloc(3 * (size + 1) * sizeof(entrant_t));
    if (!room || custom_from_double(fmt, size, 0) == 84
        || bracket_resize(fmt, losses * (size + 2)) == 84) {
        free(room);
        return 84;
    }
    mu.fmt = fmt;
    mu.wait = room;
    mu.next = room + size + 1;
    mu.drops = room + 2 * (size + 1);
    first_brackets(&mu);
    for (mu.level = 2; mu.level < losses; mu.level++) {
        end = fmt->nb_matches;
        lower_bracket(&mu, first, end);
        first = end;
    }
    finals(&mu, losses, reset);
    free(room);
    return custom_sort(fmt);
}
