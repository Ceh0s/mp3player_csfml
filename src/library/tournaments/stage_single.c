/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** single elimination phase, played again from its seeds and its games:
** the winner of a match goes up to the next round, a player alone (bye)
** goes up at once; the round r starts at m[size - (size >> r)], the
** match for the third place is the second match of the last round, with
** as many games as the matches before the final; with
** fmt.qualify, it stops at the round that leaves as many players (the
** rounds after it are hidden), its winners are qualified
*/

#include "mp3player.h"

/*
** places[slot] = seed (0 = the first) at this place of the first round:
** 1 8 4 5 2 7 3 6 for 8, so the best seeds meet as late as possible
*/
void seed_places(int size, int *places)
{
    int nb = 1;

    places[0] = 0;
    while (nb < size) {
        for (int i = nb - 1; i >= 0; i--) {
            places[2 * i + 1] = 2 * nb - 1 - places[i];
            places[2 * i] = places[i];
        }
        nb *= 2;
    }
}

/*
** offset of the middle of the match (round, match) from the top of the
** bracket; the third place goes under the final
*/
float single_center(int rounds, int round, int match)
{
    float first = (float)match * (1 << round) + ((1 << round) - 1) / 2.0;

    if (round == rounds - 1 && match == 1)
        return single_center(rounds, round, 0) + TOUR_BOX_H + 56;
    return TOUR_UNIT * first + TOUR_UNIT / 2;
}

/*
** rounds, places of the matches on the screen, lines between them
*/
static void layout(stage_t *st, int third)
{
    tmatch_t *m = NULL;

    for (int r = 0; r < st->rounds; r++) {
        st->base[r] = st->size - (st->size >> r);
        for (int k = 0; k < st->size >> (r + 1); k++) {
            m = &st->m[st->base[r] + k];
            m->round = r;
            m->match = k;
            m->col = r;
            m->y = single_center(st->rounds, r, k);
            m->need = (r == elim_last_round(st) ? st->fmt.bo_final
                : st->fmt.bo) / 2 + 1;
            m->from[0] = r > 0 ? st->base[r - 1] + 2 * k : -1;
            m->from[1] = r > 0 ? st->base[r - 1] + 2 * k + 1 : -1;
        }
    }
    st->base[st->rounds] = st->size - 1 + third;
    st->height = TOUR_UNIT * st->size / 2 + 8;
    if (!third)
        return;
    m = &st->m[st->size - 1];
    *m = st->m[st->size - 2];
    m->match = 1;
    m->y = single_center(st->rounds, st->rounds - 1, 1);
    m->from[0] = -1;
    m->from[1] = -1;
    m->tag = 1;
    m->need = st->fmt.bo / 2 + 1;
    if (m->y + TOUR_BOX_H + 8 > st->height)
        st->height = m->y + TOUR_BOX_H + 8;
}

/*
** the winner goes up; the losers of the semi-finals meet for the third
** place if it is played
*/
static void advance(stage_t *st, int round, int match, int third)
{
    tmatch_t const *m = &st->m[st->base[round] + match];

    tmatch_t *next = NULL;

    if (m->winner < 0 || round >= st->rounds - 1)
        return;
    next = &st->m[st->base[round + 1] + match / 2];
    next->ids[match % 2] = m->ids[m->winner];
    next->seeds[match % 2] = m->seeds[m->winner];
    if (!third || round != st->rounds - 2)
        return;
    next = &st->m[st->size - 1];
    next->ids[match % 2] = m->ids[1 - m->winner];
    next->seeds[match % 2] = m->seeds[1 - m->winner];
}

/*
** p gets the places place to last; out : 1 if it plays no more
*/
static void set_place(tplace_t *p, int place, int last, int out)
{
    p->place = place;
    p->last = last;
    p->out = out;
}

/*
** with fmt.qualify: the winners of its last round share the first places
** and go to the next phase; the rounds after it are hidden
*/
static void qualified(stage_t *st)
{
    int last = elim_last_round(st);
    tmatch_t *m = NULL;

    st->done = 1;
    for (int i = st->base[last + 1]; i < st->base[st->rounds]; i++)
        st->m[i].skip = 1;
    for (int k = 0; k < st->size >> (last + 1); k++) {
        m = &st->m[st->base[last] + k];
        if (m->winner < 0)
            st->done = 0;
        if (m->winner >= 0 && m->seeds[m->winner] >= 0)
            set_place(&st->rank[m->seeds[m->winner]], 1, st->fmt.qualify, 2);
    }
    st->cols = last + 1;
}

/*
** the losers of a round share the places after those still in (5-8);
** places 3 and 4 when the third is played
*/
static void standings(stage_t *st, int third)
{
    tmatch_t const *m = NULL;
    tplace_t *p = NULL;
    int final = st->base[st->rounds - 1];

    for (int i = 0; i < st->base[st->rounds]; i++) {
        m = &st->m[i];
        if (third && i == st->size - 1 && m->winner >= 0
            && m->seeds[m->winner] >= 0)
            set_place(&st->rank[m->seeds[m->winner]], 3, 3, 1);
        if (m->winner < 0 || m->seeds[1 - m->winner] < 0)
            continue;
        p = &st->rank[m->seeds[1 - m->winner]];
        set_place(p, (st->size >> (m->round + 1)) + 1,
            st->size >> m->round, 1);
        if (p->last > st->nb_players)
            p->last = st->nb_players;
        if (third && m->round == st->rounds - 2)
            set_place(p, 3, 4, 0);
        if (third && i == st->size - 1)
            set_place(p, 4, 4, 1);
    }
    if (st->fmt.qualify > 0) {
        qualified(st);
        return;
    }
    m = &st->m[final];
    if (m->winner >= 0 && m->seeds[m->winner] >= 0)
        set_place(&st->rank[m->seeds[m->winner]], 1, 1, 2);
    st->done = m->winner >= 0 && (!third || st->m[st->size - 1].winner >= 0);
}

/*
** before 2026-12-10 the match for the third place had the games of the
** final: more wins than it can have now tell one played then, its result
** is kept
*/
static void third_games(tournament_t const *tour, stage_t *st)
{
    int index = st->size - 1;
    tmatch_t *m = &st->m[index];
    int wins[2] = {0, 0};

    for (int i = st->first[index]; i < st->first[index + 1]; i++)
        for (int side = 0; side < 2; side++)
            wins[side] += tour->games[st->order[i]].winner == m->ids[side];
    if (wins[0] > m->need || wins[1] > m->need)
        m->need = st->fmt.bo_final / 2 + 1;
}

int single_build(tournament_t const *tour, phase_t const *ph, stage_t *st)
{
    int third = 0;

    st->size = 2;
    st->rounds = 1;
    while (st->size < ph->nb_players) {
        st->size *= 2;
        st->rounds++;
    }
    third = st->fmt.third && st->rounds >= 2 && st->fmt.qualify == 0;
    if (stage_room(st, st->size, st->rounds) == 84)
        return 84;
    layout(st, third);
    st->nb = st->size - 1 + third;
    st->cols = st->rounds;
    seed_places(st->size, st->places);
    for (int slot = 0; slot < st->size; slot++) {
        st->m[slot / 2].ids[slot % 2] = st->places[slot] < ph->nb_players
            ? ph->players[st->places[slot]] : TOURNEY_BYE;
        st->m[slot / 2].seeds[slot % 2] = st->places[slot] < ph->nb_players
            ? st->places[slot] : -1;
    }
    stage_sort_games(tour, st);
    for (int r = 0; r < st->rounds; r++)
        for (int k = 0; k < st->size >> (r + 1); k++) {
            stage_settle(tour, st, st->base[r] + k);
            advance(st, r, k, third);
        }
    if (third) {
        third_games(tour, st);
        stage_settle(tour, st, st->size - 1);
    }
    stage_players(st, ph);
    standings(st, third);
    stage_sort_rank(st);
    return 0;
}

/*
** the last round played: the one that leaves fmt.qualify players (the
** last one of the upper bracket in a double elimination), else the final
*/
int elim_last_round(stage_t const *st)
{
    int left = st->size / 2;
    int target = st->fmt.qualify;
    int r = 0;

    if (st->fmt.qualify < 2)
        return st->rounds - 1;
    if (st->fmt.type == FMT_DOUBLE)
        target /= double_both(st) ? 3 : 2;
    while (left > target) {
        left /= 2;
        r++;
    }
    return r;
}

/*
** named from the end, as on the sites of the competitions
*/
void single_round_name(stage_t const *st, int round, int match, char *buf)
{
    int left = st->rounds - 1 - round;
    char const *names[4] = {"Finale", "Demi-finales", "Quarts de finale",
        "Huitièmes de finale"};

    if (left == 0 && match == 1)
        snprintf(buf, 64, "Match pour la 3e place");
    else if (left < 4 && left >= 0)
        snprintf(buf, 64, "%s", names[left]);
    else
        snprintf(buf, 64, "Tour %d", round + 1);
}
