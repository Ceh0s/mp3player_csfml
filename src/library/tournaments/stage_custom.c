/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** free bracket phase (drawn by the author, format_t.matches), played
** again from its seeds and its games: each side takes its seed (a bye
** past the players of the phase) or the winner / loser of an earlier
** match; a winner or loser who goes nowhere after its match gets its
** place (given by hand, else the automatic one); the drawing follows the
** columns, a match at the height of the matches whose winners it takes,
** the lower brackets (if it has some) under the upper one
*/

#include "mp3player.h"

#include <math.h>

/*
** used[2 * i + out] = 1 if the winner (out 0) or the loser (out 1) of
** the match i goes to another match
*/
void custom_used(format_t const *fmt, char *used)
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
** the number of its last lower bracket, 0 if it has none
*/
int custom_lowers(format_t const *fmt)
{
    int most = 0;

    for (int i = 0; i < fmt->nb_matches; i++)
        if (fmt->matches[i].lower > most)
            most = fmt->matches[i].lower;
    return most;
}

/*
** "Tour 2", "Bas : Tour 2", "Bas 2 : Tour 2" or the name given (buf : 64 bytes)
*/
void custom_round_name(format_t const *fmt, int col, int lower, char *buf)
{
    char const *name = custom_column_name(fmt, col, lower);

    if (name[0] != '\0')
        snprintf(buf, 64, "%s", name);
    else if (lower > 1)
        snprintf(buf, 64, "Bas %d : Tour %d", lower, col + 1);
    else
        snprintf(buf, 64, "%sTour %d", lower ? "Bas : " : "", col + 1);
}

/*
** the winners of a bracket (lower : 0 for the upper one) going nowhere get
** the next places, the last column first
*/
static int block_places(format_t const *fmt, char const *used, int lower,
    int *place, int next)
{
    for (int col = fmt->nb_cols - 1; col >= 0; col--)
        for (int i = 0; i < fmt->nb_matches; i++) {
            if (fmt->matches[i].col != col || fmt->matches[i].lower != lower
                || used[2 * i])
                continue;
            place[2 * i] = next++;
            if (!used[2 * i + 1])
                place[2 * i + 1] = next++;
        }
    return next;
}

/*
** with a lower bracket, the upper winners going nowhere are placed before
** everyone else (as in a double elimination that qualifies players); with
** several ones, those of the first lower bracket follow, and so on
*/
static int upper_places(format_t const *fmt, char const *used, int *place)
{
    int lowers = custom_lowers(fmt);
    int next = 1;

    for (int k = 0; lowers > 0 && k < lowers; k++)
        next = block_places(fmt, used, k, place, next);
    return next;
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
        if (fmt->matches[i].col != col || used[2 * i] || place[2 * i] > 0)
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
    custom_used(fmt, used);
    next = upper_places(fmt, used, place);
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
** the first places that qualify: as many as winners going nowhere and
** losers qualified by hand
*/
int custom_qualified_places(format_t const *fmt, int const *place)
{
    int nb = 0;

    for (int i = 0; i < fmt->nb_matches; i++)
        nb += (place[2 * i] > 0) + (place[2 * i + 1] > 0
            && fmt->matches[i].pass);
    return nb;
}

/*
** 1 if the one who goes out of place[out] (2 * match, + 1 for its loser)
** is qualified for the next phase: a loser when it was set by hand, a
** winner going nowhere if its place is among the first ones (first :
** custom_qualified_places; a final: only the first; four brackets whose
** winners are 1-4: the four of them)
*/
int custom_qualifies(format_t const *fmt, int const *place, int out,
    int first)
{
    if (place[out] <= 0)
        return 0;
    if (out % 2 == 1)
        return fmt->matches[out / 2].pass;
    return place[out] <= first;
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
** height of m[i]: the one placed by hand, else the mean of the matches of
** its block whose winners it takes, never over the match above it in its
** column (with room over it for its condition, if any)
*/
static float match_y(stage_t const *st, int i)
{
    tmatch_t const *m = &st->m[i];
    bmatch_t const *b = &st->fmt.matches[i];
    int first = i == 0 || b[-1].col != b->col || b[-1].lower != b->lower;
    float top = st->lower_y[b->lower];
    float lowest = first ? top + TOUR_UNIT / 2 : st->m[i - 1].y + TOUR_UNIT;
    float sum = 0;
    int nb = 0;

    if (b->y > 0)
        return top + b->y;
    if (b->cond >= 0)
        lowest += CUSTOM_COND_H;
    for (int s = 0; s < 2; s++)
        if (m->from[s] >= 0
            && st->fmt.matches[m->from[s]].lower == b->lower) {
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
** heights of the matches of a block (lower : 0 for the upper bracket)
*/
static void block_heights(stage_t *st, int lower)
{
    tmatch_t *m = NULL;

    for (int i = 0; i < st->fmt.nb_matches; i++) {
        if (st->fmt.matches[i].lower != lower)
            continue;
        m = &st->m[i];
        m->y = match_y(st, i);
        if (m->y + TOUR_UNIT / 2 + 8 > st->height)
            st->height = m->y + TOUR_UNIT / 2 + 8;
    }
}

/*
** the place of the lower bracket k under the others, with room for a match
** when it is empty
*/
void stage_add_lower(stage_t *st, int k)
{
    st->lower_y[k] = st->height + CUSTOM_LOWER_GAP;
    block_heights(st, k);
    if (st->height < st->lower_y[k])
        st->height = st->lower_y[k] + TOUR_UNIT;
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
    }
    block_heights(st, 0);
    memset(st->lower_y, 0, sizeof(st->lower_y));
    for (int k = 1; k <= custom_lowers(fmt); k++)
        stage_add_lower(st, k);
    for (int i = 0; i < fmt->nb_matches; i++)
        lines(st, i);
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
** the byes going out take no place: count[p] loses those of the place p,
** before[p] = byes at a better place
*/
static int *byes_before(stage_t const *st, int const *place, int *count,
    int top)
{
    int *before = calloc(top + 2, sizeof(int));
    tmatch_t const *m = NULL;

    for (int i = 0; before && i < 2 * st->nb; i++) {
        m = &st->m[i / 2];
        if (m->winner < 0 || place[i] <= 0 || place[i] > top
            || m->ids[i % 2 == 0 ? m->winner : 1 - m->winner] != TOURNEY_BYE)
            continue;
        count[place[i]]--;
        before[place[i] + 1]++;
    }
    for (int p = 1; before && p <= top + 1; p++)
        before[p] += before[p - 1];
    return before;
}

/*
** a player going nowhere after its match gets its place, shared with
** the others at the same one; qualified or out: custom_qualifies
*/
static int standings(stage_t *st)
{
    int top = 2 * st->nb + 1;
    int *place = custom_places_new(&st->fmt);
    int *count = calloc(top + 1, sizeof(int));
    int *before = NULL;
    tmatch_t const *m = NULL;
    tplace_t *p = NULL;
    int seed = 0;
    int first = 0;

    if (!place || !count) {
        free(place);
        free(count);
        return 84;
    }
    first = custom_qualified_places(&st->fmt, place);
    for (int i = 0; i < 2 * st->nb; i++)
        if (place[i] > 0 && place[i] <= top)
            count[place[i]]++;
    before = byes_before(st, place, count, top);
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
        p->place = place[i] - (before ? before[place[i]] : 0);
        p->last = p->place + count[place[i]] - 1;
        if (p->last > st->nb_players)
            p->last = st->nb_players;
        p->out = custom_qualifies(&st->fmt, place, i, first) ? 2 : 1;
    }
    free(place);
    free(count);
    free(before);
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
