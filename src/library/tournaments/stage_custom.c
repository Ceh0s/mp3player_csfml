/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** free bracket phase (drawn by the author, format_t.matches), played
** again from its seeds and its games: each side takes its seed (a bye
** past the players of the phase) or the winner / loser of an earlier
** match; a winner or loser who goes nowhere after its match gets its
** place (given by hand, else the automatic one); the drawing follows the
** columns, a match at the height of the matches whose winners it takes
*/

#include "mp3player.h"

#include <math.h>

/*
** used[2 * i + out] = 1 if the winner (out 0) or the loser (out 1) of
** the match i goes to another match
*/
static void outputs_used(format_t const *fmt, char *used)
{
    bmatch_t const *m = NULL;

    memset(used, 0, 2 * fmt->nb_matches + 1);
    for (int i = 0; i < fmt->nb_matches; i++) {
        m = &fmt->matches[i];
        for (int s = 0; s < 2; s++)
            if ((m->kind[s] == SRC_WIN || m->kind[s] == SRC_LOSE)
                && m->value[s] >= 0 && m->value[s] < fmt->nb_matches)
                used[2 * m->value[s] + (m->kind[s] == SRC_LOSE)] = 1;
    }
}

/*
** in a column: the winner then the loser of a match whose winner goes
** nowhere each get the next place (final 1, 2, match for the third place
** 3, 4); then the losers put out by the other matches share the next ones
*/
static int column_places(format_t const *fmt, char const *used, int col,
    int *place, int next)
{
    int out = 0;

    for (int i = 0; i < fmt->nb_matches; i++) {
        if (fmt->matches[i].col != col || used[2 * i])
            continue;
        place[2 * i] = next++;
        if (!used[2 * i + 1])
            place[2 * i + 1] = next++;
    }
    for (int i = 0; i < fmt->nb_matches; i++)
        if (fmt->matches[i].col == col && used[2 * i]
            && !used[2 * i + 1]) {
            place[2 * i + 1] = next;
            out++;
        }
    return next + out;
}

/*
** place[2 * i + out] (room for 2 * nb_matches + 1) : place of the winner
** (out 0) or the loser (out 1) of the match i if it goes nowhere after
** it, else 0; the same place for several of them = places shared;
** returns 84 if the memory is missing
*/
int custom_places(format_t const *fmt, int *place)
{
    char *used = malloc(2 * fmt->nb_matches + 1);
    int next = 1;
    int manual = 0;

    memset(place, 0, (2 * fmt->nb_matches + 1) * sizeof(int));
    if (!used)
        return 84;
    outputs_used(fmt, used);
    for (int col = fmt->nb_cols - 1; col >= 0; col--)
        next = column_places(fmt, used, col, place, next);
    for (int i = 0; i < 2 * fmt->nb_matches; i++) {
        manual = fmt->matches[i / 2].place[i % 2];
        if (place[i] > 0 && manual > 0)
            place[i] = manual;
    }
    free(used);
    return 0;
}

/*
** custom_places in an array of its own (to free), NULL if the memory is
** missing
*/
int *custom_places_new(format_t const *fmt)
{
    int *place = malloc((2 * fmt->nb_matches + 1) * sizeof(int));

    if (place && custom_places(fmt, place) == 84) {
        free(place);
        return NULL;
    }
    return place;
}

/*
** the number of places of the bracket: its highest seed
*/
int custom_seeds(format_t const *fmt)
{
    int most = 0;
    bmatch_t const *m = NULL;

    for (int i = 0; i < fmt->nb_matches; i++) {
        m = &fmt->matches[i];
        for (int s = 0; s < 2; s++)
            if (m->kind[s] == SRC_SEED && m->value[s] > most)
                most = m->value[s];
    }
    return most;
}

/*
** height of m[i]: the one placed by hand, else the mean of the matches
** whose winners it takes, never over the match above it in its column
** (with room over it for its condition, if any)
*/
static float match_y(stage_t const *st, int i)
{
    tmatch_t const *m = &st->m[i];
    int first = i == 0 || st->m[i - 1].col != m->col;
    float lowest = first ? TOUR_UNIT / 2 : st->m[i - 1].y + TOUR_UNIT;
    float sum = 0;
    int nb = 0;

    if (st->fmt.matches[i].y > 0)
        return st->fmt.matches[i].y;
    if (st->fmt.matches[i].cond >= 0)
        lowest += CUSTOM_COND_H;
    for (int s = 0; s < 2; s++)
        if (m->from[s] >= 0) {
            sum += st->m[m->from[s]].y;
            nb++;
        }
    if (nb > 0 && sum / nb > lowest)
        return sum / nb;
    return lowest;
}

/*
** 1 if the line from the match src at the height y goes through the box
** of a match of a column between src and the column col
*/
static int crosses(stage_t const *st, int src, int col, float y)
{
    int from = st->base[st->m[src].col + 1];

    for (int j = from; j < st->base[col]; j++)
        if (fabsf(st->m[j].y - y) < TOUR_BOX_H / 2 + 2)
            return 1;
    return 0;
}

/*
** low and high ends of the vertical of the line to the side k of m
*/
static void span(stage_t const *st, tmatch_t const *m, int k, float *ends)
{
    float from = st->m[m->from[k]].y;
    float to = LINK_ENTRY(m->y, k);

    ends[0] = from < to ? from : to;
    ends[1] = from < to ? to : from;
}

/*
** the lane of the line to the side k of m[i]: the nearest one not taken
** by a line of an earlier match of its column (a few before it) whose
** vertical meets it
*/
static int lane(stage_t const *st, int i, int k)
{
    int taken[LINK_LANES] = {0};
    int first = i - LINK_LOOK;
    float mine[2];
    float other[2];

    span(st, &st->m[i], k, mine);
    if (first < st->base[st->m[i].col])
        first = st->base[st->m[i].col];
    for (int j = first; j <= i; j++)
        for (int s = 0; s < 2 && (j < i || s < k); s++) {
            if (st->m[j].from[s] < 0)
                continue;
            span(st, &st->m[j], s, other);
            if (other[0] <= mine[1] + 4 && mine[0] <= other[1] + 4)
                taken[st->m[j].lane[s]] = 1;
        }
    for (int l = 0; l < LINK_LANES; l++)
        if (!taken[l])
            return l;
    return LINK_LANES - 1;
}

static void lines(stage_t *st, int i)
{
    tmatch_t *m = &st->m[i];

    for (int k = 0; k < 2; k++) {
        if (m->from[k] < 0)
            continue;
        m->lane[k] = lane(st, i, k);
        m->crowded[k] = crosses(st, m->from[k], m->col,
            st->m[m->from[k]].y);
    }
}

/*
** rounds = columns, places of the matches on the screen, lines from the
** matches of a column before whose winners they take (their lanes); the
** matches are already empty (stage_room)
*/
void custom_layout(stage_t *st)
{
    format_t const *fmt = &st->fmt;
    bmatch_t const *b = NULL;
    tmatch_t *m = NULL;

    st->height = 0;
    for (int c = 0, i = 0; c <= fmt->nb_cols; c++) {
        while (i < fmt->nb_matches && fmt->matches[i].col < c)
            i++;
        st->base[c] = i;
    }
    for (int i = 0; i < fmt->nb_matches; i++) {
        b = &fmt->matches[i];
        m = &st->m[i];
        m->round = b->col;
        m->match = i - st->base[b->col];
        m->col = b->col;
        m->need = b->bo / 2 + 1;
        for (int s = 0; s < 2; s++)
            m->from[s] = b->kind[s] == SRC_WIN && b->value[s] >= 0
                && b->value[s] < i && fmt->matches[b->value[s]].col < b->col
                ? b->value[s] : -1;
        m->y = match_y(st, i);
        lines(st, i);
        if (m->y + TOUR_UNIT / 2 + 8 > st->height)
            st->height = m->y + TOUR_UNIT / 2 + 8;
    }
    st->cols = fmt->nb_cols > 0 ? fmt->nb_cols : 1;
}

/*
** a side from its seed, or from the match it comes from once played
*/
static void fill_side(stage_t *st, phase_t const *ph, int i, int s)
{
    bmatch_t const *b = &st->fmt.matches[i];
    tmatch_t *m = &st->m[i];
    tmatch_t const *src = NULL;
    int from = 0;

    if (b->kind[s] == SRC_SEED) {
        m->ids[s] = b->value[s] <= ph->nb_players
            ? ph->players[b->value[s] - 1] : TOURNEY_BYE;
        m->seeds[s] = b->value[s] <= ph->nb_players ? b->value[s] - 1 : -1;
        return;
    }
    if (b->kind[s] == SRC_NONE || b->value[s] < 0 || b->value[s] >= i) {
        m->ids[s] = TOURNEY_BYE;
        return;
    }
    src = &st->m[b->value[s]];
    if (src->winner < 0)
        return;
    from = b->kind[s] == SRC_WIN ? src->winner : 1 - src->winner;
    m->ids[s] = src->ids[from];
    m->seeds[s] = src->seeds[from];
}

/*
** a player going nowhere after its match gets its place, shared with
** the others at the same one; a winner going nowhere is qualified (for
** the next phase) if its place is among the first ones, as many as
** there are such winners (a final: only the first; four brackets whose
** winners are 1-4: the four of them)
*/
static int standings(stage_t *st)
{
    int top = 2 * st->nb + 1;
    int *place = custom_places_new(&st->fmt);
    int *count = calloc(top + 1, sizeof(int));
    tmatch_t const *m = NULL;
    tplace_t *p = NULL;
    int seed = 0;
    int winners = 0;

    if (!place || !count) {
        free(place);
        free(count);
        return 84;
    }
    for (int i = 0; i < 2 * st->nb; i++) {
        if (place[i] > 0 && place[i] <= top)
            count[place[i]]++;
        winners += i % 2 == 0 && place[i] > 0;
    }
    st->done = 1;
    for (int i = 0; i < 2 * st->nb; i++) {
        m = &st->m[i / 2];
        st->done &= m->winner >= 0;
        if (m->winner < 0 || place[i] <= 0 || place[i] > top)
            continue;
        seed = i % 2 == 0 ? m->seeds[m->winner] : m->seeds[1 - m->winner];
        if (seed < 0)
            continue;
        p = &st->rank[seed];
        p->place = place[i];
        p->last = place[i] + count[place[i]] - 1;
        if (p->last > st->nb_players)
            p->last = st->nb_players;
        p->out = i % 2 == 0 && place[i] <= winners ? 2 : 1;
    }
    free(place);
    free(count);
    return 0;
}

/*
** a match played only on a result: its sides wait for that match; if
** its side 1 won it, the match is not played and counts as won by its
** own side 1; returns 1 if it is not to be played (yet)
*/
static int not_played(stage_t *st, int i)
{
    int cond = st->fmt.matches[i].cond;
    tmatch_t *m = &st->m[i];

    if (cond < 0 || cond >= i)
        return 0;
    if (st->m[cond].winner < 0) {
        m->ids[0] = TOURNEY_TBD;
        m->ids[1] = TOURNEY_TBD;
        m->seeds[0] = -1;
        m->seeds[1] = -1;
        return 1;
    }
    if (st->m[cond].winner == 1)
        return 0;
    m->skip = 1;
    if (m->ids[0] != TOURNEY_TBD && m->ids[1] != TOURNEY_TBD)
        m->winner = m->ids[0] == TOURNEY_BYE ? 1 : 0;
    return 1;
}

int custom_build(tournament_t const *tour, phase_t const *ph, stage_t *st)
{
    if (stage_room(st, st->fmt.nb_matches, st->fmt.nb_cols) == 84)
        return 84;
    custom_layout(st);
    stage_sort_games(tour, st);
    for (int i = 0; i < st->nb; i++) {
        fill_side(st, ph, i, 0);
        fill_side(st, ph, i, 1);
        if (!not_played(st, i))
            stage_settle(tour, st, i);
    }
    stage_players(st, ph);
    if (standings(st) == 84)
        return 84;
    stage_sort_rank(st);
    return 0;
}
