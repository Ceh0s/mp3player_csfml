/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** writes the tournaments: settings, seeds, phases with their format and
** their seeds, games (see db_tournaments.c for the columns)
*/

#include "mp3player.h"

static void write_pool(FILE *file, tournament_t const *tour)
{
    if (tour->nb_pool == 0)
        fprintf(file, "-");
    for (int i = 0; i < tour->nb_pool; i++)
        fprintf(file, "%s%s", i > 0 ? "|" : "", tour->pool[i]);
    fprintf(file, "\t%d\t%ld\t%d\n", tour->plan, tour->prize, tour->tier);
}

static int save_players(library_t *lib)
{
    FILE *file = tsv_create(TOURNEY_PLAYERS_DB, TOURNEY_PLAYERS_COLUMNS);

    if (!file)
        return 84;
    for (tournament_t *tour = lib->tournaments; tour; tour = tour->next)
        for (int i = 0; i < tour->nb_players; i++)
            fprintf(file, "%d\t%d\t%d\t%s\t%d\n", tour->id, i + 1,
                tour->players[i], entry_key(tour->entry[i]), tour->region[i]);
    return tsv_commit(file, TOURNEY_PLAYERS_DB);
}

static int save_phases(library_t *lib)
{
    FILE *file = tsv_create(TOURNEY_PHASES_DB, TOURNEY_PHASES_COLUMNS);

    if (!file)
        return 84;
    for (tournament_t *tour = lib->tournaments; tour; tour = tour->next)
        for (int i = 0; i < tour->nb_phases; i++) {
            fprintf(file, "%d\t%d\t", tour->id, i);
            db_format_write(file, &tour->phases[i].fmt);
            fprintf(file, "\t%d\n", tour->phases[i].fmt.split);
        }
    return tsv_commit(file, TOURNEY_PHASES_DB);
}

static int save_phase_players(library_t *lib)
{
    FILE *file = tsv_create(TOURNEY_PHASE_PLAYERS_DB,
        TOURNEY_PHASE_PLAYERS_COLUMNS);
    phase_t const *ph = NULL;

    if (!file)
        return 84;
    for (tournament_t *tour = lib->tournaments; tour; tour = tour->next)
        for (int i = 0; i < tour->nb_phases; i++) {
            ph = &tour->phases[i];
            for (int k = 0; k < ph->nb_players; k++)
                fprintf(file, "%d\t%d\t%d\t%d\n", tour->id, i, k + 1,
                    ph->players[k]);
        }
    return tsv_commit(file, TOURNEY_PHASE_PLAYERS_DB);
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
            fprintf(file, "%d\t%ld\t%d\t%d\t%s\t%d\t%d\t%d\t%d\n",
                tour->id, game->date, game->round, game->match,
                game->category, game->winner, game->loser, game->phase,
                game->sim);
        }
    return tsv_commit(file, TOURNEY_GAMES_DB);
}

int db_save_tournaments(library_t *lib)
{
    FILE *file = tsv_create(TOURNEYS_DB, TOURNEYS_COLUMNS);

    if (!file)
        return 84;
    for (tournament_t *tour = lib->tournaments; tour; tour = tour->next) {
        fprintf(file, "%d\t%s\t%s\t%d\t%s\t%s\t%s\t%ld\t", tour->id,
            tour->name, kind_name(tour->kind), tour->board,
            tour->drawn ? "random" : "all",
            seeding_key(tour->seeding), tour->seed_cat, tour->created);
        write_pool(file, tour);
    }
    if (tsv_commit(file, TOURNEYS_DB) == 84 || save_players(lib) == 84
        || save_phases(lib) == 84 || save_phase_players(lib) == 84
        || db_save_planned(lib) == 84)
        return 84;
    return save_games(lib);
}
