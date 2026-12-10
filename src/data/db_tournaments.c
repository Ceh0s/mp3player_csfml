/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** reads and writes tournaments.tsv (settings), tournament_players.tsv
** (seeds), tournament_phases.tsv (format of each phase, in their order),
** tournament_phase_players.tsv (seeds of each phase) and
** tournament_games.tsv (games voted, the phases are played again from
** them); an old line of tournaments.tsv (with bo and third) gives one
** single elimination with all the players (tournament_legacy)
*/

#include "mp3player.h"

/*
** pool : names of categories separated by '|', "-" if none
*/
static void parse_pool(tournament_t *tour, char const *field)
{
    char copy[MAX_CATEGORIES * CAT_NAME_LEN];
    char *name = NULL;
    char *rest = NULL;

    tour->nb_pool = 0;
    if (strcmp(field, "-") == 0)
        return;
    snprintf(copy, sizeof(copy), "%s", field);
    name = strtok_r(copy, "|", &rest);
    while (name && tour->nb_pool < MAX_CATEGORIES) {
        snprintf(tour->pool[tour->nb_pool], CAT_NAME_LEN, "%s", name);
        tour->nb_pool++;
        name = strtok_r(NULL, "|", &rest);
    }
}

/*
** the old line: bo and third give its single elimination
*/
static void parse_legacy(tournament_t *tour, char **fields)
{
    format_t fmt = *format_builtin(0);

    fmt.bo = atoi(fields[4]);
    fmt.bo_final = fmt.bo;
    fmt.third = atoi(fields[8]) == 1;
    if (fmt.third)
        snprintf(fmt.name, TOURNEY_NAME, "%s", format_builtin(1)->name);
    format_resolve(&fmt, 0);
    if (tournament_phase_add(tour, &fmt, NULL, 0))
        tour->legacy = 1;
    format_clear(&fmt);
    tour->drawn = strcmp(fields[5], "all") != 0;
    tour->seeding = seeding_find(fields[6]);
    snprintf(tour->seed_cat, CAT_NAME_LEN, "%s", fields[7]);
    tour->created = atol(fields[9]);
}

/*
** fields: id, name, kind, board, draw, seeding, seed_category, created,
** pool, plan (absent: 0), prize (absent: -1, the default), tier (absent:
** none; old lines: id, name, kind, board, bo, draw, seeding,
** seed_category, third, created)
*/
void db_parse_tournament(library_t *lib, char **fields, int nb)
{
    tournament_t *tour = NULL;
    int kind = 0;

    if (nb < 9 || atoi(fields[0]) <= 0)
        return;
    kind = kind_find(fields[2]);
    tour = tournament_add(lib, atoi(fields[0]), 0);
    if (!tour)
        return;
    snprintf(tour->name, TOURNEY_NAME, "%s", fields[1]);
    tour->kind = kind == KIND_ARTIST ? KIND_ARTIST : KIND_SONG;
    tour->board = atoi(fields[3]);
    if (nb >= 10 && strcmp(fields[4], "random") != 0
        && strcmp(fields[4], "all") != 0) {
        parse_legacy(tour, fields);
        return;
    }
    tour->drawn = strcmp(fields[4], "all") != 0;
    tour->seeding = seeding_find(fields[5]);
    snprintf(tour->seed_cat, CAT_NAME_LEN, "%s", fields[6]);
    tour->created = atol(fields[7]);
    parse_pool(tour, fields[8]);
    tour->plan = nb >= 10 ? atoi(fields[9]) : 0;
    tour->prize = nb >= 11 ? atol(fields[10]) : -1;
    tour->tier = nb >= 12 ? atoi(fields[11]) : 0;
    if (tour->tier < 0 || tour->tier > NB_TOUR_TIERS)
        tour->tier = 0;
}

/*
** fields: tournament, seed, id, entry (absent from old lines: invited),
** region (absent: none), written in the order of the seeds
*/
void db_parse_tournament_player(library_t *lib, char **fields, int nb)
{
    tournament_t *tour = NULL;

    if (nb < 3)
        return;
    tour = tournament_by_id(lib, atoi(fields[0]));
    if (tour)
        tournament_player_add(tour, atoi(fields[2]),
            nb >= 4 ? entry_by_key(fields[3]) : ENTRY_INVITED,
            nb >= 5 ? atoi(fields[4]) : REGION_NONE);
}

/*
** fields: tournament, phase, then the format (db_format_parse)
*/
void db_parse_tournament_phase(library_t *lib, char **fields, int nb)
{
    tournament_t *tour = NULL;
    format_t fmt;

    if (nb < 2 + FORMAT_FIELDS)
        return;
    tour = tournament_by_id(lib, atoi(fields[0]));
    if (!tour || tour->legacy || atoi(fields[1]) != tour->nb_phases)
        return;
    db_format_parse(&fmt, fields + 2, nb - 2);
    db_format_split(&fmt, fields, nb, 2 + FORMAT_ALL_FIELDS);
    tournament_phase_add(tour, &fmt, NULL, 0);
    format_clear(&fmt);
}

/*
** fields: tournament, phase, seed, id (in the order of the seeds)
*/
void db_parse_tournament_phase_player(library_t *lib, char **fields, int nb)
{
    tournament_t *tour = NULL;
    phase_t *ph = NULL;
    int *players = NULL;

    if (nb < 4)
        return;
    tour = tournament_by_id(lib, atoi(fields[0]));
    if (!tour || atoi(fields[1]) < 0 || atoi(fields[1]) >= tour->nb_phases)
        return;
    ph = &tour->phases[atoi(fields[1])];
    players = realloc(ph->players, (ph->nb_players + 1) * sizeof(int));
    if (!players)
        return;
    ph->players = players;
    ph->players[ph->nb_players] = atoi(fields[3]);
    ph->nb_players++;
}

/*
** fields: tournament, timestamp, round, match, category, winner, loser,
** phase (absent from the old lines: 0), sim (absent: 0)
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
    game.phase = nb >= 8 ? atoi(fields[7]) : 0;
    game.sim = nb >= 9 ? atoi(fields[8]) != 0 : 0;
    tournament_game_add(tour, &game);
}

/*
** after the reading: the old tournaments get their phase
*/
void db_tournaments_loaded(library_t *lib)
{
    for (tournament_t *tour = lib->tournaments; tour; tour = tour->next)
        tournament_legacy(tour);
}
