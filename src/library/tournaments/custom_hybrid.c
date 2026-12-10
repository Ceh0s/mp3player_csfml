/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a free bracket made as a double elimination where some players start in
** the lower bracket (the last seeds), and that may end with crossed
** semi-finals (the two upper winners against the two lower ones, then a
** final) instead of the grand final; the rounds of the lower bracket
** follow each other, an upper round stands over the one that takes its
** losers
*/

#include "mp3player.h"

/*
** what is being made: upper / low : players who start in each bracket,
** col : column of the next round, up : matches of the last upper round
** (nb_up), wait : those of the lower bracket whose winners wait (nb_wait;
** seeds instead of matches while seeds is 1), met : for each of them the
** upper match its last loser came from, takes : upper rounds taken
*/
typedef struct hybrid_s {
    format_t *fmt;
    int upper;
    int low;
    int col;
    int *up;
    int nb_up;
    int *wait;
    int nb_wait;
    int seeds;
    int *met;
    int takes;
} hybrid_t;

static int add(hybrid_t *h, int lower)
{
    int i = h->fmt->nb_matches;
    bmatch_t *m = &h->fmt->matches[i];

    memset(m, 0, sizeof(bmatch_t));
    m->col = h->col;
    m->bo = h->fmt->bo;
    m->cond = -1;
    m->lower = lower;
    h->fmt->nb_matches++;
    h->fmt->nb_cols = h->col + 1;
    return i;
}

static void side(hybrid_t *h, int i, int s, int const *from)
{
    h->fmt->matches[i].kind[s] = from[0];
    h->fmt->matches[i].value[s] = from[1];
}

/*
** the next upper round, in the current column: the first one from the
** seeds (places : those of its bracket)
*/
static void upper_round(hybrid_t *h, int const *places)
{
    int first = h->nb_up == 0;
    int nb = first ? h->upper / 2 : h->nb_up / 2;
    int i = 0;

    for (int k = 0; k < nb; k++) {
        i = add(h, 0);
        for (int s = 0; s < 2; s++)
            side(h, i, s, (int [2]){first ? SRC_SEED : SRC_WIN, first
                ? places[2 * k + s] + 1 : h->up[2 * k + s]});
        h->up[k] = i;
    }
    h->nb_up = nb;
}

/*
** those who wait in the lower bracket between them
*/
static void own_round(hybrid_t *h)
{
    int i = 0;

    for (int k = 0; k < h->nb_wait / 2; k++) {
        i = add(h, 1);
        for (int s = 0; s < 2; s++)
            side(h, i, s, (int [2]){h->seeds ? SRC_SEED : SRC_WIN,
                h->wait[2 * k + s]});
        h->wait[k] = i;
    }
    h->nb_wait /= 2;
    h->seeds = 0;
    h->col++;
}

/*
** they meet the losers of the upper round of this column, as many as
** them: reversed, then its halves swapped, one round out of two; with
** nobody waiting (no player starts there), these losers between them
*/
static void take_round(hybrid_t *h)
{
    int nb = h->nb_up;
    int from = 0;
    int i = 0;

    for (int k = 0; k < (h->nb_wait > 0 ? nb : nb / 2); k++) {
        i = add(h, 1);
        from = h->takes % 2 == 0 ? nb - 1 - k : (k + nb / 2) % nb;
        if (h->nb_wait > 0) {
            side(h, i, 0, (int [2]){h->seeds ? SRC_SEED : SRC_WIN,
                h->wait[k]});
            side(h, i, 1, (int [2]){SRC_LOSE, h->up[from]});
        } else {
            side(h, i, 0, (int [2]){SRC_LOSE, h->up[2 * k]});
            side(h, i, 1, (int [2]){SRC_LOSE, h->up[2 * k + 1]});
        }
        h->wait[k] = i;
        h->met[k] = from;
    }
    h->nb_wait = h->nb_wait > 0 ? nb : nb / 2;
    h->seeds = 0;
    h->takes++;
    h->col++;
}

/*
** the semi-finals: each upper winner against the lower one who did not
** come from its last match, then the final
*/
static void crossed_end(hybrid_t *h)
{
    int semi[2] = {0, 0};
    int i = 0;

    custom_name_column(h->fmt, h->col, 0, "Demi-finales");
    for (int k = 0; k < 2; k++) {
        semi[k] = add(h, 0);
        side(h, semi[k], 0, (int [2]){SRC_WIN, h->up[k]});
        side(h, semi[k], 1, (int [2]){SRC_WIN, h->wait[h->met[0] == k]});
    }
    h->col++;
    custom_name_column(h->fmt, h->col, 0, "Finale");
    i = add(h, 0);
    side(h, i, 0, (int [2]){SRC_WIN, semi[0]});
    side(h, i, 1, (int [2]){SRC_WIN, semi[1]});
}

static void grand_final(hybrid_t *h, int reset)
{
    int final = add(h, 0);
    int again = 0;

    side(h, final, 0, (int [2]){SRC_WIN, h->up[0]});
    side(h, final, 1, (int [2]){SRC_WIN, h->wait[0]});
    custom_name_column(h->fmt, h->col, 0, "Grande finale");
    if (!reset)
        return;
    h->col++;
    again = add(h, 0);
    side(h, again, 0, (int [2]){SRC_WIN, final});
    side(h, again, 1, (int [2]){SRC_LOSE, final});
    h->fmt->matches[again].cond = final;
    custom_name_column(h->fmt, h->col, 0, "Reset");
}

/*
** the lower bracket is reduced to the losers of the first upper round,
** then each upper round gives it its losers; the last upper round has one
** match, or two before crossed semi-finals
*/
static void build(hybrid_t *h, int const *places, int cross)
{
    while (h->nb_wait > h->upper / 2)
        own_round(h);
    upper_round(h, places);
    take_round(h);
    while (h->nb_up > 1 + (cross != 0)) {
        if (h->nb_wait > h->nb_up / 2)
            own_round(h);
        upper_round(h, places);
        take_round(h);
    }
}

/*
** low is 0 or upper / 2 times a power of 2
*/
int custom_hybrid_ok(int upper, int low, int cross)
{
    int part = upper / 2;

    if (upper < 4 || (upper & (upper - 1)) != 0 || low < 0
        || upper + low > BRACKET_GEN_MAX || (cross && low == 0 && upper < 8))
        return 0;
    while (part < low)
        part *= 2;
    return low == 0 || part == low;
}

/*
** upper and low : players who start in each bracket; end[0] : 1 for
** crossed semi-finals, end[1] : 1 for the reset of the grand final;
** returns 84 if it cannot be made (the bracket is not changed)
*/
int custom_from_hybrid(format_t *fmt, int upper, int low, int const *end)
{
    int most = upper + low;
    hybrid_t h = {fmt, upper, low, 0, NULL, 0, NULL, low, low > 0, NULL, 0};
    int *room = NULL;

    if (!custom_hybrid_ok(upper, low, end[0]))
        return 84;
    room = calloc(5 * most, sizeof(int));
    if (!room || bracket_resize(fmt, 2 * most) == 84) {
        free(room);
        return 84;
    }
    h.up = room;
    h.wait = room + most;
    h.met = room + 2 * most;
    seed_places(upper, room + 3 * most);
    if (low > 0)
        seed_places(low, h.wait);
    for (int i = 0; i < low; i++)
        h.wait[i] += upper + 1;
    fmt->nb_matches = 0;
    free(fmt->names);
    fmt->names = NULL;
    fmt->nb_names = 0;
    build(&h, room + 3 * most, end[0]);
    if (end[0])
        crossed_end(&h);
    else
        grand_final(&h, end[1]);
    free(room);
    return 0;
}
