/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** list of the tournaments: creation, search by id, removal, players
** and games added one by one (the phases: tournament_phase.c)
*/

#include "mp3player.h"

/*
** first : 1 to put it at the top of the list (a new one), 0 at the
** bottom (read from the file, already in this order)
*/
tournament_t *tournament_add(library_t *lib, int id, int first)
{
    tournament_t *tour = calloc(1, sizeof(tournament_t));
    tournament_t *last = lib->tournaments;

    if (!tour)
        return NULL;
    tour->id = id;
    tour->drawn = 1;
    if (id >= lib->next_tournament)
        lib->next_tournament = id + 1;
    if (first || !last) {
        tour->next = lib->tournaments;
        lib->tournaments = tour;
        return tour;
    }
    while (last->next)
        last = last->next;
    last->next = tour;
    return tour;
}

tournament_t *tournament_by_id(library_t *lib, int id)
{
    for (tournament_t *tour = lib->tournaments; tour; tour = tour->next)
        if (tour->id == id)
            return tour;
    return NULL;
}

static void tournament_free(tournament_t *tour)
{
    for (int i = 0; i < tour->nb_phases; i++)
        free(tour->phases[i].players);
    free(tour->phases);
    free(tour->players);
    free(tour->games);
    free(tour);
}

/*
** tour = NULL removes all of them (when the app closes)
*/
void tournament_remove(library_t *lib, tournament_t *tour)
{
    tournament_t **link = &lib->tournaments;
    tournament_t *next = NULL;

    while (*link) {
        next = (*link)->next;
        if (!tour || *link == tour) {
            tournament_free(*link);
            *link = next;
        } else
            link = &(*link)->next;
    }
}

int tournament_player_add(tournament_t *tour, int id)
{
    int *players = realloc(tour->players, (tour->nb_players + 1) * sizeof(int));
    if (!players)
        return 84;
    tour->players = players;
    tour->players[tour->nb_players] = id;
    tour->nb_players++;
    return 0;
}

int tournament_game_add(tournament_t *tour, tgame_t const *game)
{
    tgame_t *games = tour->games;

    if (tour->nb_games >= tour->size_games) {
        games = realloc(tour->games, (tour->size_games * 2 + 16)
            * sizeof(tgame_t));
        if (!games)
            return 84;
        tour->games = games;
        tour->size_games = tour->size_games * 2 + 16;
    }
    tour->games[tour->nb_games] = *game;
    tour->nb_games++;
    return 0;
}
