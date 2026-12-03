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
*/
static void settle(tournament_t const *tour, bracket_t *b, int round,
    int match)
{
    tmatch_t *m = &b->m[bracket_base(b, round) + match];
    tgame_t const *game = NULL;

    if (m->ids[0] == TOURNEY_BYE || m->ids[1] == TOURNEY_BYE) {
        m->winner = m->ids[0] == TOURNEY_BYE ? 1 : 0;
        return;
    }
    if (m->ids[0] < 0 || m->ids[1] < 0)
        return;
    for (int i = 0; i < tour->nb_games && m->winner < 0; i++) {
        game = &tour->games[i];
        if (game->round != round || game->match != match)
            continue;
        for (int side = 0; side < 2; side++)
            m->wins[side] += game->winner == m->ids[side]
                && game->loser == m->ids[1 - side];
        if (m->wins[0] >= b->need || m->wins[1] >= b->need)
            m->winner = m->wins[0] >= b->need ? 0 : 1;
    }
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

void bracket_build(tournament_t const *tour, bracket_t *b)
{
    int places[TOURNEY_MAX];

    memset(b, 0, sizeof(bracket_t));
    b->size = 2;
    b->rounds = 1;
    while (b->size < tour->nb_players) {
        b->size *= 2;
        b->rounds++;
    }
    b->third = tour->third && b->rounds >= 2;
    b->need = tour->bo / 2 + 1;
    for (int i = 0; i < b->size; i++) {
        b->m[i].ids[0] = TOURNEY_TBD;
        b->m[i].ids[1] = TOURNEY_TBD;
        b->m[i].winner = -1;
    }
    seed_places(b->size, places);
    for (int slot = 0; slot < b->size; slot++)
        b->m[slot / 2].ids[slot % 2] = places[slot] < tour->nb_players
            ? tour->players[places[slot]] : TOURNEY_BYE;
    for (int r = 0; r < b->rounds; r++)
        for (int k = 0; k < b->size >> (r + 1); k++) {
            settle(tour, b, r, k);
            advance(b, r, k);
        }
    if (b->third)
        settle(tour, b, b->rounds - 1, 1);
}
