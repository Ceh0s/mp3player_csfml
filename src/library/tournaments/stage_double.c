/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** double elimination phase, played again from its seeds and its games:
** the upper bracket as a single elimination (rounds 0 to R - 1), its
** losers drop into the lower bracket (rounds R to 3R - 3: an even round
** takes the losers of the upper one, an odd round its own winners), a
** second loss puts out; the grand final (round 3R - 2) is played again
** (reset, round 3R - 1) if the player from the lower bracket wins it;
** with fmt.qualify, the upper bracket stops when half of them are left
** (round u), the lower one at the round that takes its last losers
** (2u - 1, the same column), no final: their winners are qualified;
** with 3, 6, 12... of them, the losers of the last upper round are
** qualified too, so the lower one stops a round before (2u - 2)
*/

#include "mp3player.h"

/*
** matches of the round j of the lower bracket
*/
static int lower_count(stage_t const *st, int j)
{
    return st->size >> (2 + j / 2);
}

static int lower_rounds(stage_t const *st)
{
    return st->rounds > 1 ? 2 * (st->rounds - 1) : 0;
}

static tmatch_t *lower_match(stage_t *st, int j, int k)
{
    return &st->m[st->base[st->rounds + j] + k];
}

static tmatch_t *upper_match(stage_t *st, int r, int k)
{
    return &st->m[st->base[r] + k];
}

/*
** the match k of the round j of the lower bracket gets the loser of
** this match of the upper one: reversed, then its two halves swapped,
** one round out of two, so that two players meet again as late as
** possible (also for a free bracket made from it: custom_from.c)
*/
int double_upper_feed(int size, int j, int k)
{
    int nb = size >> (2 + j / 2);

    if ((j - 1) / 2 % 2 == 0)
        return nb - 1 - k;
    return (k + nb / 2) % nb;
}

static int upper_feed(stage_t const *st, int j, int k)
{
    return double_upper_feed(st->size, j, k);
}

static void place_match(stage_t *st, tmatch_t *m, int index)
{
    m->round = index;
    m->need = st->fmt.bo / 2 + 1;
}

/*
** the column of the upper round r: over the lower round that takes its
** losers (r = 0 : the first one, else 2r - 1)
*/
static int upper_col(int r)
{
    return r == 0 ? 0 : 2 * r - 1;
}

static void layout_upper(stage_t *st)
{
    tmatch_t *m = NULL;

    for (int r = 0; r < st->rounds; r++) {
        st->base[r] = st->size - (st->size >> r);
        for (int k = 0; k < st->size >> (r + 1); k++) {
            m = upper_match(st, r, k);
            place_match(st, m, r);
            m->match = k;
            m->col = upper_col(r);
            m->y = single_center(st->rounds, r, k);
            m->from[0] = r > 0 ? st->base[r - 1] + 2 * k : -1;
            m->from[1] = r > 0 ? st->base[r - 1] + 2 * k + 1 : -1;
        }
    }
    st->base[st->rounds] = st->size - 1;
    st->height = TOUR_UNIT * st->size / 2 + 8;
    st->lower_y[1] = st->rounds > 1 ? st->height + 70 : 0;
}

static void layout_lower(stage_t *st)
{
    tmatch_t *m = NULL;
    int first = 0;
    int level = 0;

    for (int j = 0; j < lower_rounds(st); j++) {
        first = st->base[st->rounds + j];
        st->base[st->rounds + j + 1] = first + lower_count(st, j);
        level = 1 << (j / 2);
        for (int k = 0; k < lower_count(st, j); k++) {
            m = lower_match(st, j, k);
            place_match(st, m, st->rounds + j);
            m->match = k;
            m->col = j;
            m->y = st->lower_y[1] + TOUR_UNIT * (k * level + (level - 1) / 2.0)
                + TOUR_UNIT / 2;
            m->from[0] = j % 2 == 1 ? first - lower_count(st, j) + k : -1;
            if (j > 0 && j % 2 == 0) {
                m->from[0] = first - 2 * lower_count(st, j) + 2 * k;
                m->from[1] = m->from[0] + 1;
            }
        }
    }
    if (st->lower_y[1] > 0)
        st->height = st->lower_y[1] + TOUR_UNIT * st->size / 4 + 8;
}

/*
** the grand final after the two finals (the upper one is over the lower
** one), its reset next to it
*/
static void layout_finals(stage_t *st, int reset)
{
    int round = st->rounds + lower_rounds(st);
    int col = lower_rounds(st) > 0 ? lower_rounds(st) : st->rounds;
    tmatch_t *m = NULL;

    for (int i = 0; i < 1 + reset; i++) {
        st->base[round + i] = st->base[round] + i;
        m = &st->m[st->base[round] + i];
        m->round = round + i;
        m->need = st->fmt.bo_final / 2 + 1;
        m->col = col + i;
        m->y = upper_match(st, st->rounds - 1, 0)->y;
        m->from[0] = i == 0 ? st->base[st->rounds - 1] : st->base[round];
        m->from[1] = i == 0 && round > st->rounds ? st->base[round] - 1 : -1;
    }
    st->base[round + 1 + reset] = st->base[round] + 1 + reset;
    st->cols = col + 1 + reset;
}

/*
** side of the match m from the winner (win = 1) or the loser of src;
** still to be decided while src has no winner
*/
static void take(tmatch_t *m, int side, tmatch_t const *src, int win)
{
    int from = win ? src->winner : 1 - src->winner;

    if (src->winner < 0)
        return;
    m->ids[side] = src->ids[from];
    m->seeds[side] = src->seeds[from];
}

/*
** players that may really come to a match (0, 1 or 2): a bye never
** loses a game, so the loser of a match with less than two is a bye
*/
static int real_win(tmatch_t const *m)
{
    return m->real > 0;
}

static int real_lose(tmatch_t const *m)
{
    return m->real == 2;
}

static void fill_lower(stage_t *st, int j, int k)
{
    tmatch_t *m = lower_match(st, j, k);
    tmatch_t *a = NULL;
    tmatch_t *b = NULL;

    if (j == 0) {
        a = upper_match(st, 0, 2 * k);
        b = upper_match(st, 0, 2 * k + 1);
        take(m, 0, a, 0);
        take(m, 1, b, 0);
        m->real = real_lose(a) + real_lose(b);
        return;
    }
    a = lower_match(st, j - 1, j % 2 == 1 ? k : 2 * k);
    if (j % 2 == 1) {
        b = upper_match(st, (j + 1) / 2, upper_feed(st, j, k));
        take(m, 0, a, 1);
        take(m, 1, b, 0);
        m->real = real_win(a) + real_lose(b);
        return;
    }
    b = lower_match(st, j - 1, 2 * k + 1);
    take(m, 0, a, 1);
    take(m, 1, b, 1);
    m->real = real_win(a) + real_win(b);
}

static void play_upper(tournament_t const *tour, stage_t *st)
{
    tmatch_t *m = NULL;

    for (int r = 0; r < st->rounds; r++)
        for (int k = 0; k < st->size >> (r + 1); k++) {
            m = upper_match(st, r, k);
            if (r == 0)
                m->real = (m->ids[0] != TOURNEY_BYE) + (m->ids[1] != TOURNEY_BYE);
            if (r > 0) {
                take(m, 0, upper_match(st, r - 1, 2 * k), 1);
                take(m, 1, upper_match(st, r - 1, 2 * k + 1), 1);
                m->real = real_win(upper_match(st, r - 1, 2 * k))
                    + real_win(upper_match(st, r - 1, 2 * k + 1));
            }
            stage_settle(tour, st, st->base[r] + k);
        }
}

/*
** the grand final, then its reset only if the lower player won it
*/
static void play_finals(tournament_t const *tour, stage_t *st, int reset)
{
    int round = st->rounds + lower_rounds(st);
    tmatch_t *final = &st->m[st->base[round]];
    tmatch_t *again = final + 1;

    take(final, 0, upper_match(st, st->rounds - 1, 0), 1);
    if (round > st->rounds)
        take(final, 1, lower_match(st, round - st->rounds - 1, 0), 1);
    else
        take(final, 1, upper_match(st, st->rounds - 1, 0), 0);
    final->real = 2;
    stage_settle(tour, st, st->base[round]);
    if (!reset)
        return;
    again->real = 2;
    if (final->winner != 1) {
        again->skip = 1;
        return;
    }
    again->ids[0] = final->ids[0];
    again->ids[1] = final->ids[1];
    again->seeds[0] = final->seeds[0];
    again->seeds[1] = final->seeds[1];
    stage_settle(tour, st, st->base[round] + 1);
}

static void set_place(tplace_t *p, int place, int last, int out)
{
    p->place = place;
    p->last = last;
    p->out = out;
}

/*
** 1 if both players of the last upper matches are qualified (3, 6, 12...)
*/
int double_both(stage_t const *st)
{
    return st->fmt.type == FMT_DOUBLE && st->fmt.qualify > 2
        && st->fmt.qualify % 3 == 0;
}

/*
** with fmt.qualify: the last lower round played
*/
static int lower_last(stage_t const *st)
{
    if (st->fmt.qualify < 2)
        return lower_rounds(st) - 1;
    if (double_both(st))
        return 2 * elim_last_round(st) - 2;
    return 2 * elim_last_round(st) - 1;
}

/*
** with fmt.qualify: the rounds after the last ones and the finals are
** hidden; their matches decide in bo_final
*/
static void qualify_cut(stage_t *st)
{
    int up = elim_last_round(st);
    int low = st->rounds + lower_last(st);

    for (int i = 0; i < st->nb; i++) {
        if (st->m[i].round == up || st->m[i].round == low)
            st->m[i].need = st->fmt.bo_final / 2 + 1;
        if ((st->m[i].round > up && st->m[i].round < st->rounds)
            || st->m[i].round > low)
            st->m[i].skip = 1;
    }
    st->cols = upper_col(up) + 1;
}

/*
** with fmt.qualify: the winners of the last upper round share the first
** half of the places, those of the last lower round the second half (a
** player who lost once comes after, the seeds of the next phase follow);
** thirds when the losers of the last upper round are qualified too: they
** have the second one
*/
static void qualified(stage_t *st)
{
    int up = elim_last_round(st);
    int low = lower_last(st);
    int both = double_both(st);
    int share = st->fmt.qualify / (both ? 3 : 2);
    tmatch_t *m = NULL;
    int from = 0;

    st->done = 1;
    for (int i = 0; i < st->nb; i++) {
        m = &st->m[i];
        if (m->round != up && m->round != st->rounds + low)
            continue;
        if (m->winner < 0) {
            st->done = 0;
            continue;
        }
        from = m->round == up ? 0 : (1 + both) * share;
        if (m->seeds[m->winner] >= 0)
            set_place(&st->rank[m->seeds[m->winner]], from + 1, from + share,
                2);
        if (both && m->round == up && m->seeds[1 - m->winner] >= 0)
            set_place(&st->rank[m->seeds[1 - m->winner]], share + 1,
                2 * share, 2);
    }
}

/*
** the losers of a round of the lower bracket share the places after the
** players still in once it is played (3, 4, 5-6, 7-8, 9-12...; after
** the qualified ones with fmt.qualify)
*/
static void standings(stage_t *st, int reset)
{
    int alive = st->fmt.qualify > 1 ? st->fmt.qualify : 2;
    int out = 0;
    tmatch_t *m = NULL;
    tmatch_t *last = &st->m[st->base[st->rounds + lower_rounds(st)]];

    for (int j = lower_last(st); j >= 0; j--) {
        out = 0;
        for (int k = 0; k < lower_count(st, j); k++)
            out += real_lose(lower_match(st, j, k));
        for (int k = 0; k < lower_count(st, j); k++) {
            m = lower_match(st, j, k);
            if (m->winner >= 0 && m->seeds[1 - m->winner] >= 0)
                set_place(&st->rank[m->seeds[1 - m->winner]], alive + 1,
                    alive + out, 1);
        }
        alive += out;
    }
    if (st->fmt.qualify > 1) {
        qualified(st);
        return;
    }
    if (reset && !last[1].skip)
        last++;
    if (last->winner < 0 || last->seeds[0] < 0 || last->seeds[1] < 0)
        return;
    set_place(&st->rank[last->seeds[last->winner]], 1, 1, 2);
    set_place(&st->rank[last->seeds[1 - last->winner]], 2, 2, 1);
    st->done = 1;
}

int double_build(tournament_t const *tour, phase_t const *ph, stage_t *st)
{
    int reset = st->fmt.reset != 0 && st->fmt.qualify < 2;

    st->size = 2;
    st->rounds = 1;
    while (st->size < ph->nb_players) {
        st->size *= 2;
        st->rounds++;
    }
    if (stage_room(st, 2 * st->size - 2 + reset, 3 * st->rounds - 1 + reset)
        == 84)
        return 84;
    layout_upper(st);
    layout_lower(st);
    layout_finals(st, reset);
    if (st->fmt.qualify > 1)
        qualify_cut(st);
    seed_places(st->size, st->places);
    for (int slot = 0; slot < st->size; slot++) {
        st->m[slot / 2].ids[slot % 2] = st->places[slot] < ph->nb_players
            ? ph->players[st->places[slot]] : TOURNEY_BYE;
        st->m[slot / 2].seeds[slot % 2] = st->places[slot] < ph->nb_players
            ? st->places[slot] : -1;
    }
    stage_sort_games(tour, st);
    play_upper(tour, st);
    for (int j = 0; j < lower_rounds(st); j++)
        for (int k = 0; k < lower_count(st, j); k++) {
            fill_lower(st, j, k);
            stage_settle(tour, st, st->base[st->rounds + j] + k);
        }
    if (st->fmt.qualify < 2)
        play_finals(tour, st, reset);
    stage_players(st, ph);
    standings(st, reset);
    stage_sort_rank(st);
    return 0;
}

void double_round_name(stage_t const *st, int round, char *buf)
{
    int lower = round - st->rounds;
    char const *names[2] = {"Finale", "Demi-finales"};

    if (round < st->rounds && st->rounds - 1 - round < 2)
        snprintf(buf, 64, "Haut : %s", names[st->rounds - 1 - round]);
    else if (round < st->rounds)
        snprintf(buf, 64, "Haut : Tour %d", round + 1);
    else if (lower < lower_rounds(st) && lower == lower_rounds(st) - 1)
        snprintf(buf, 64, "Bas : Finale");
    else if (lower < lower_rounds(st))
        snprintf(buf, 64, "Bas : Tour %d", lower + 1);
    else if (lower == lower_rounds(st))
        snprintf(buf, 64, "Grande finale");
    else
        snprintf(buf, 64, "Reset");
}
