/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** phases of a tournament: one added with its format and its players, a
** player of the tournament in no phase yet (qualified for a later one)
*/

#include "mp3player.h"

/*
** a new phase at the end (fmt copied, its players too); NULL if the
** memory is missing
*/
phase_t *tournament_phase_add(tournament_t *tour, format_t const *fmt,
    int const *players, int nb)
{
    phase_t *phases = realloc(tour->phases, (tour->nb_phases + 1)
        * sizeof(phase_t));
    phase_t *ph = NULL;

    if (!phases)
        return NULL;
    tour->phases = phases;
    ph = &tour->phases[tour->nb_phases];
    memset(ph, 0, sizeof(phase_t));
    ph->players = malloc((nb + 1) * sizeof(int));
    if (!ph->players)
        return NULL;
    if (nb > 0)
        memcpy(ph->players, players, nb * sizeof(int));
    ph->nb_players = nb;
    if (format_copy(&ph->fmt, fmt) == 84) {
        free(ph->players);
        return NULL;
    }
    tour->nb_phases++;
    return ph;
}

/*
** the last phase, without its games (taken back first)
*/
void tournament_phase_drop(tournament_t *tour)
{
    int last = tour->nb_phases - 1;
    int kept = 0;

    if (last < 0)
        return;
    for (int i = 0; i < tour->nb_games; i++)
        if (tour->games[i].phase != last) {
            tour->games[kept] = tour->games[i];
            kept++;
        }
    tour->nb_games = kept;
    free(tour->phases[last].players);
    format_clear(&tour->phases[last].fmt);
    tour->nb_phases--;
}

/*
** 1 if this player plays in the phase
*/
int phase_has(phase_t const *ph, int id)
{
    for (int i = 0; i < ph->nb_players; i++)
        if (ph->players[i] == id)
            return 1;
    return 0;
}

/*
** 1 if this player of the tournament is in no phase (it waits)
*/
int tournament_waiting(tournament_t const *tour, int id)
{
    for (int i = 0; i < tour->nb_phases; i++)
        if (phase_has(&tour->phases[i], id))
            return 0;
    return 1;
}

static int by_id(void const *a, void const *b)
{
    return *(int const *)a - *(int const *)b;
}

/*
** players of the tournament in no phase: the ids of the phases sorted,
** then each player looked for in them (fast with many players)
*/
int tournament_nb_waiting(tournament_t const *tour)
{
    int total = 0;
    int nb = 0;
    int *ids = NULL;

    for (int i = 0; i < tour->nb_phases; i++)
        total += tour->phases[i].nb_players;
    ids = malloc((total + 1) * sizeof(int));
    if (!ids)
        return 0;
    for (int i = 0; i < tour->nb_phases; i++)
        for (int k = 0; k < tour->phases[i].nb_players; k++) {
            ids[nb] = tour->phases[i].players[k];
            nb++;
        }
    qsort(ids, nb, sizeof(int), &by_id);
    total = 0;
    for (int i = 0; i < tour->nb_players; i++)
        total += !bsearch(&tour->players[i], ids, nb, sizeof(int), &by_id);
    free(ids);
    return total;
}

/*
** an old line gave one single elimination with all the players
*/
void tournament_legacy(tournament_t *tour)
{
    if (!tour->legacy || tour->nb_phases != 1)
        return;
    free(tour->phases[0].players);
    tour->phases[0].players = malloc((tour->nb_players + 1) * sizeof(int));
    tour->phases[0].nb_players = 0;
    if (!tour->phases[0].players)
        return;
    memcpy(tour->phases[0].players, tour->players,
        tour->nb_players * sizeof(int));
    tour->phases[0].nb_players = tour->nb_players;
    tour->legacy = 0;
}
