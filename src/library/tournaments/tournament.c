/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** list of the tournaments: creation, search by id, removal, players
** (with how they got in) and games added one by one (the phases: tournament_phase.c)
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
    tour->prize = -1;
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
    for (int i = 0; i < tour->nb_phases; i++) {
        free(tour->phases[i].players);
        format_clear(&tour->phases[i].fmt);
    }
    free(tour->phases);
    free(tour->players);
    free(tour->entry);
    free(tour->region);
    free(tour->games);
    plan_phases_free(&tour->planned);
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

/*
** region : ranking of the quota it came in by (REGION_NONE if none)
*/
int tournament_player_add(tournament_t *tour, int id, entry_t entry,
    int region)
{
    int *players = realloc(tour->players, (tour->nb_players + 1) * sizeof(int));
    char *entries = NULL;
    int *regions = NULL;

    if (!players)
        return 84;
    tour->players = players;
    entries = realloc(tour->entry, tour->nb_players + 1);
    if (!entries)
        return 84;
    tour->entry = entries;
    regions = realloc(tour->region, (tour->nb_players + 1) * sizeof(int));
    if (!regions)
        return 84;
    tour->region = regions;
    tour->players[tour->nb_players] = id;
    tour->entry[tour->nb_players] = entry;
    tour->region[tour->nb_players] = region;
    tour->nb_players++;
    return 0;
}

static char const *const entry_names[NB_ENTRIES] = {"Invité", "VRS"};
static char const *const entry_keys[NB_ENTRIES] = {"invited", "vrs"};
static char const *const seeding_keys[4] = {"random", "elo", "vrs",
    "mixed"};

/*
** the ranking its games and its Elo seeds are read in: the general one
** for a tournament from the VRS
*/
int tournament_board(tournament_t const *tour)
{
    return tour->board == BOARD_VRS ? BOARD_GENERAL : tour->board;
}

char const *seeding_key(int seeding)
{
    return seeding >= 0 && seeding < 4 ? seeding_keys[seeding]
        : seeding_keys[1];
}

/*
** "random", "vrs", "mixed", else by the Elo (1)
*/
int seeding_find(char const *key)
{
    for (int i = 0; i < 4; i++)
        if (strcmp(key, seeding_keys[i]) == 0)
            return i;
    return 1;
}

char const *entry_name(entry_t entry)
{
    return entry < NB_ENTRIES ? entry_names[entry] : entry_names[0];
}

char const *entry_key(entry_t entry)
{
    return entry < NB_ENTRIES ? entry_keys[entry] : entry_keys[0];
}

/*
** ENTRY_INVITED when the key is not known (or absent from old lines)
*/
entry_t entry_by_key(char const *key)
{
    for (int i = 0; i < NB_ENTRIES; i++)
        if (strcmp(key, entry_keys[i]) == 0)
            return i;
    return ENTRY_INVITED;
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
