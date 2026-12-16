/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a phase of a tournament played again from its players and its games,
** whatever its format: room kept from one build to the next, games
** sorted by match, matches ready to be played, standings
*/

#include "mp3player.h"

int stage_grow(void **array, int *cap, int need, size_t size)
{
    void *bigger = NULL;

    if (need <= *cap)
        return 0;
    bigger = realloc(*array, need * size);
    if (!bigger)
        return 84;
    *array = bigger;
    *cap = need;
    return 0;
}

/*
** room for nb matches in rounds rounds, all of them empty; returns 84
** if the memory is missing
*/
int stage_room(stage_t *st, int nb, int rounds)
{
    if (stage_grow((void **)&st->m, &st->cap, nb, sizeof(tmatch_t)) == 84
        || stage_grow((void **)&st->first, &st->cap_first, nb + 1,
            sizeof(int)) == 84
        || stage_grow((void **)&st->base, &st->cap_base, rounds + 1,
            sizeof(int)) == 84)
        return 84;
    st->nb = nb;
    st->nb_rounds = rounds;
    for (int i = 0; i < nb; i++) {
        memset(&st->m[i], 0, sizeof(tmatch_t));
        st->m[i].ids[0] = TOURNEY_TBD;
        st->m[i].ids[1] = TOURNEY_TBD;
        st->m[i].seeds[0] = -1;
        st->m[i].seeds[1] = -1;
        st->m[i].winner = -1;
        st->m[i].from[0] = -1;
        st->m[i].from[1] = -1;
    }
    return 0;
}

/*
** room for the standings, the places of the first round and the games
*/
static int stage_room_players(stage_t *st, tournament_t const *tour,
    int players)
{
    if (stage_grow((void **)&st->rank, &st->cap_rank, players + 1,
            sizeof(tplace_t)) == 84
        || stage_grow((void **)&st->places, &st->cap_places, 2 * players + 2,
            sizeof(int)) == 84)
        return 84;
    return stage_grow((void **)&st->order, &st->cap_games, tour->nb_games + 1,
        sizeof(int));
}

void stage_free(stage_t *st)
{
    free(st->m);
    free(st->first);
    free(st->base);
    free(st->order);
    free(st->rank);
    free(st->places);
    free(st->groups);
    free(st->met);
    for (int i = 0; i < st->cap_parts; i++)
        stage_free(&st->parts[i]);
    free(st->parts);
    memset(st, 0, sizeof(stage_t));
}

/*
** index of the match (round, match), -1 if there is none
*/
int stage_index(stage_t const *st, int round, int match)
{
    if (round < 0 || round >= st->nb_rounds || match < 0)
        return -1;
    if (st->base[round] + match >= st->base[round + 1])
        return -1;
    return st->base[round] + match;
}

static int game_index(stage_t const *st, tgame_t const *game)
{
    if (game->phase != st->phase)
        return -1;
    return stage_index(st, game->round - st->round0, game->match);
}

/*
** counting sort of the games of the phase by match, each match keeping
** the order of its games: first[i] = games before the match i
*/
void stage_sort_games(tournament_t const *tour, stage_t *st)
{
    int index = 0;

    memset(st->first, 0, (st->nb + 1) * sizeof(int));
    for (int i = 0; i < tour->nb_games; i++) {
        index = game_index(st, &tour->games[i]);
        if (index >= 0)
            st->first[index + 1]++;
    }
    for (int i = 0; i < st->nb; i++)
        st->first[i + 1] += st->first[i];
    for (int i = 0; i < tour->nb_games; i++) {
        index = game_index(st, &tour->games[i]);
        if (index < 0)
            continue;
        st->order[st->first[index]] = i;
        st->first[index]++;
    }
    for (int i = st->nb; i > 0; i--)
        st->first[i] = st->first[i - 1];
    st->first[0] = 0;
}

/*
** the games of the match m[index] between its two players decide its
** winner; a bye loses at once (once the other side is known, or its seed
** in a phase shown before it is launched)
*/
void stage_settle(tournament_t const *tour, stage_t *st, int index)
{
    tmatch_t *m = &st->m[index];
    tgame_t const *game = NULL;

    if (m->ids[0] == TOURNEY_BYE || m->ids[1] == TOURNEY_BYE) {
        if ((m->ids[0] != TOURNEY_TBD || m->seeds[0] >= 0)
            && (m->ids[1] != TOURNEY_TBD || m->seeds[1] >= 0))
            m->winner = m->ids[0] == TOURNEY_BYE ? 1 : 0;
        return;
    }
    if (m->ids[0] < 0 || m->ids[1] < 0)
        return;
    for (int i = st->first[index]; i < st->first[index + 1]
        && m->winner < 0; i++) {
        game = &tour->games[st->order[i]];
        for (int side = 0; side < 2; side++)
            m->wins[side] += game->winner == m->ids[side]
                && game->loser == m->ids[1 - side];
        if (m->wins[0] >= m->need || m->wins[1] >= m->need)
            m->winner = m->wins[0] >= m->need ? 0 : 1;
    }
}

static void empty(stage_t *st)
{
    st->nb = 0;
    st->nb_rounds = 0;
    st->nb_players = 0;
    st->nb_parts = 0;
    st->done = 0;
}

static int build_type(tournament_t const *tour, phase_t const *ph,
    stage_t *st)
{
    if (split_count(&st->fmt, ph->nb_players) > 1)
        return split_build(tour, ph, st);
    if (st->fmt.type == FMT_SINGLE)
        return single_build(tour, ph, st);
    if (st->fmt.type == FMT_DOUBLE)
        return double_build(tour, ph, st);
    if (st->fmt.type == FMT_GROUPS)
        return groups_build(tour, ph, st);
    if (st->fmt.type == FMT_SWISS)
        return swiss_build(tour, ph, st);
    if (st->fmt.type == FMT_CUSTOM)
        return custom_build(tour, ph, st);
    return 84;
}

/*
** the phase ph played again in st (whose phase and round0 tell its
** games); ph may be a part of a phase (stage_split.c)
*/
int stage_play(tournament_t const *tour, phase_t const *ph, stage_t *st)
{
    empty(st);
    st->cols = 1;
    st->view_cols = 1;
    st->height = 0;
    memset(st->lower_y, 0, sizeof(st->lower_y));
    st->nb_groups = 0;
    st->fmt = ph->fmt;
    split_resolve(&st->fmt, ph->nb_players);
    if (stage_room_players(st, tour, ph->nb_players) == 84)
        return 84;
    st->nb_players = ph->nb_players;
    if (build_type(tour, ph, st) != 84) {
        stage_qualified(st);
        return 0;
    }
    empty(st);
    return 84;
}

/*
** returns 84 if the memory is missing (the phase is then shown empty)
*/
int stage_build(tournament_t const *tour, int phase, stage_t *st)
{
    if (phase < 0 || phase >= tour->nb_phases) {
        empty(st);
        st->cols = 1;
        st->view_cols = 1;
        st->height = 0;
        memset(st->lower_y, 0, sizeof(st->lower_y));
        st->nb_groups = 0;
        return 84;
    }
    st->phase = phase;
    st->follows = phase + 1 < tour->nb_phases
        || tournament_planned_left(tour) > 0;
    return stage_play(tour, &tour->phases[phase], st);
}
