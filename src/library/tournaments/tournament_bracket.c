/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** single elimination bracket of a tournament, played again from its
** seeds and its games: the winner of a match goes up to the next
** round, a player alone (bye) goes up at once
*/

#include "mp3player.h"

/*
** index of the first match of the round r
*/
int bracket_base(bracket_t const *b, int round)
{
    return b->size - (b->size >> round);
}

/*
** places[slot] = seed (0 = the first) at this place of the first round:
** 1 8 4 5 2 7 3 6 for 8, so the best seeds meet as late as possible
*/
static void seed_places(int size, int *places)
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
** the games of this match between these two players decide its winner
** (only its own games are read, sorted by sort_games)
*/
static void settle(tournament_t const *tour, bracket_t *b, int round,
    int match)
{
    int index = bracket_base(b, round) + match;
    tmatch_t *m = &b->m[index];
    tgame_t const *game = NULL;

    if (m->ids[0] == TOURNEY_BYE || m->ids[1] == TOURNEY_BYE) {
        m->winner = m->ids[0] == TOURNEY_BYE ? 1 : 0;
        return;
    }
    if (m->ids[0] < 0 || m->ids[1] < 0)
        return;
    for (int i = b->first[index]; i < b->first[index + 1] && m->winner < 0;
        i++) {
        game = &tour->games[b->order[i]];
        for (int side = 0; side < 2; side++)
            m->wins[side] += game->winner == m->ids[side]
                && game->loser == m->ids[1 - side];
        if (m->wins[0] >= b->need || m->wins[1] >= b->need)
            m->winner = m->wins[0] >= b->need ? 0 : 1;
    }
}

/*
** index of the match of a game, -1 if it is not in this bracket
*/
static int game_index(bracket_t const *b, tgame_t const *game)
{
    int index = 0;

    if (game->round < 0 || game->round >= b->rounds || game->match < 0)
        return -1;
    index = bracket_base(b, game->round) + game->match;
    return index < b->size ? index : -1;
}

/*
** counting sort of the games by match, each match keeping the order of
** its games: first[i] = games before the match i, then order is filled
*/
static void sort_games(tournament_t const *tour, bracket_t *b)
{
    int index = 0;

    memset(b->first, 0, (b->size + 1) * sizeof(int));
    for (int i = 0; i < tour->nb_games; i++) {
        index = game_index(b, &tour->games[i]);
        if (index >= 0)
            b->first[index + 1]++;
    }
    for (int i = 0; i < b->size; i++)
        b->first[i + 1] += b->first[i];
    for (int i = 0; i < tour->nb_games; i++) {
        index = game_index(b, &tour->games[i]);
        if (index < 0)
            continue;
        b->order[b->first[index]] = i;
        b->first[index]++;
    }
    for (int i = b->size; i > 0; i--)
        b->first[i] = b->first[i - 1];
    b->first[0] = 0;
}

/*
** the winner goes up; the losers of the semi-finals meet for the third
** place if it is played
*/
static void advance(bracket_t *b, int round, int match)
{
    tmatch_t const *m = &b->m[bracket_base(b, round) + match];

    if (m->winner < 0 || round >= b->rounds - 1)
        return;
    b->m[bracket_base(b, round + 1) + match / 2].ids[match % 2] =
        m->ids[m->winner];
    if (b->third && round == b->rounds - 2)
        b->m[b->size - 1].ids[match % 2] = m->ids[1 - m->winner];
}

/*
** room for size matches and the games; returns 84 if it is missing
*/
static int bracket_room(bracket_t *b, int size, int games)
{
    void *m = NULL;
    void *places = NULL;
    void *first = NULL;
    void *order = NULL;

    if (size > b->cap) {
        m = realloc(b->m, size * sizeof(tmatch_t));
        b->m = m ? m : b->m;
        places = realloc(b->places, size * sizeof(int));
        b->places = places ? places : b->places;
        first = realloc(b->first, (size + 1) * sizeof(int));
        b->first = first ? first : b->first;
        if (!m || !places || !first)
            return 84;
        b->cap = size;
    }
    if (games > b->cap_games) {
        order = realloc(b->order, games * sizeof(int));
        if (!order)
            return 84;
        b->order = order;
        b->cap_games = games;
    }
    return 0;
}

static void bracket_empty(bracket_t *b)
{
    for (int i = 0; i < b->size; i++) {
        b->m[i].ids[0] = TOURNEY_TBD;
        b->m[i].ids[1] = TOURNEY_TBD;
        b->m[i].wins[0] = 0;
        b->m[i].wins[1] = 0;
        b->m[i].winner = -1;
    }
}

/*
** returns 84 if the memory is missing (the bracket is then an empty
** final, never played)
*/
int bracket_build(tournament_t const *tour, bracket_t *b)
{
    int size = 2;
    int rounds = 1;

    while (size < tour->nb_players) {
        size *= 2;
        rounds++;
    }
    if (bracket_room(b, size, tour->nb_games) == 84) {
        b->size = b->cap >= 2 ? 2 : 0;
        b->rounds = 1;
        b->third = 0;
        bracket_empty(b);
        return 84;
    }
    b->size = size;
    b->rounds = rounds;
    b->third = tour->third && b->rounds >= 2;
    b->need = tour->bo / 2 + 1;
    bracket_empty(b);
    seed_places(b->size, b->places);
    for (int slot = 0; slot < b->size; slot++)
        b->m[slot / 2].ids[slot % 2] = b->places[slot] < tour->nb_players
            ? tour->players[b->places[slot]] : TOURNEY_BYE;
    sort_games(tour, b);
    for (int r = 0; r < b->rounds; r++)
        for (int k = 0; k < b->size >> (r + 1); k++) {
            settle(tour, b, r, k);
            advance(b, r, k);
        }
    if (b->third)
        settle(tour, b, b->rounds - 1, 1);
    return 0;
}

void bracket_free(bracket_t *b)
{
    free(b->m);
    free(b->places);
    free(b->first);
    free(b->order);
    memset(b, 0, sizeof(bracket_t));
}
