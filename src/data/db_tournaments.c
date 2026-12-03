/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** reads and writes tournaments.tsv (settings), tournament_players.tsv
** (seeds) and tournament_games.tsv (games voted, the bracket is played
** again from them)
*/

#include "mp3player.h"

/*
** fields: id, name, kind, board, bo, draw, seeding, seed_category,
** third, created
*/
void db_parse_tournament(library_t *lib, char **fields, int nb)
{
    tournament_t *tour = NULL;
    int kind = 0;

    if (nb < 10 || atoi(fields[0]) <= 0)
        return;
    kind = kind_find(fields[2]);
    tour = tournament_add(lib, atoi(fields[0]), 0);
    if (!tour)
        return;
    snprintf(tour->name, TOURNEY_NAME, "%s", fields[1]);
    tour->kind = kind == KIND_ARTIST ? KIND_ARTIST : KIND_SONG;
    tour->board = atoi(fields[3]);
    tour->bo = atoi(fields[4]);
    if (tour->bo != 3 && tour->bo != 5)
        tour->bo = 1;
    tour->drawn = strcmp(fields[5], "all") != 0;
    tour->seeding = strcmp(fields[6], "random") != 0;
    snprintf(tour->seed_cat, CAT_NAME_LEN, "%s", fields[7]);
    tour->third = atoi(fields[8]) == 1;
    tour->created = atol(fields[9]);
}

/*
** fields: tournament, seed, id (written in the order of the seeds)
*/
void db_parse_tournament_player(library_t *lib, char **fields, int nb)
{
    tournament_t *tour = NULL;

    if (nb < 3)
        return;
    tour = tournament_by_id(lib, atoi(fields[0]));
    if (tour)
        tournament_player_add(tour, atoi(fields[2]));
}

/*
** fields: tournament, timestamp, round, match, category, winner, loser
*/
void db_parse_tournament_game(library_t *lib, char **fields, int nb)
{
    tournament_t *tour = NULL;
    tgame_t game = {0};

    if (nb < 7)
        return;
    tour = tournament_by_id(lib, atoi(fields[0]));
    if (!tour)
        return;
    game.date = atol(fields[1]);
    game.round = atoi(fields[2]);
    game.match = atoi(fields[3]);
    snprintf(game.category, CAT_NAME_LEN, "%s", fields[4]);
    game.winner = atoi(fields[5]);
    game.loser = atoi(fields[6]);
    tournament_game_add(tour, &game);
}

static int save_players(library_t *lib)
{
    FILE *file = tsv_create(TOURNEY_PLAYERS_DB, TOURNEY_PLAYERS_COLUMNS);

    if (!file)
        return 84;
    for (tournament_t *tour = lib->tournaments; tour; tour = tour->next)
        for (int i = 0; i < tour->nb_players; i++)
            fprintf(file, "%d\t%d\t%d\n", tour->id, i + 1, tour->players[i]);
    return tsv_commit(file, TOURNEY_PLAYERS_DB);
}

static int save_games(library_t *lib)
{
    FILE *file = tsv_create(TOURNEY_GAMES_DB, TOURNEY_GAMES_COLUMNS);
    tgame_t const *game = NULL;

    if (!file)
        return 84;
    for (tournament_t *tour = lib->tournaments; tour; tour = tour->next)
        for (int i = 0; i < tour->nb_games; i++) {
            game = &tour->games[i];
            fprintf(file, "%d\t%ld\t%d\t%d\t%s\t%d\t%d\n", tour->id,
                game->date, game->round, game->match,
                game->category, game->winner,
                game->loser);
        }
    return tsv_commit(file, TOURNEY_GAMES_DB);
}

int db_save_tournaments(library_t *lib)
{
    FILE *file = tsv_create(TOURNEYS_DB, TOURNEYS_COLUMNS);

    if (!file)
        return 84;
    for (tournament_t *tour = lib->tournaments; tour; tour = tour->next)
        fprintf(file, "%d\t%s\t%s\t%d\t%d\t%s\t%s\t%s\t%d\t%ld\n", tour->id,
            tour->name, kind_name(tour->kind), tour->board, tour->bo,
            tour->drawn ? "random" : "all",
            tour->seeding ? "elo" : "random",
            tour->seed_cat, tour->third, tour->created);
    if (tsv_commit(file, TOURNEYS_DB) == 84 || save_players(lib) == 84)
        return 84;
    return save_games(lib);
}
