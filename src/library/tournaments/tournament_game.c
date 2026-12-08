/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** games of a tournament: category of the next game (drawn in the pool
** of the tournament as the maps of a match, never twice in the same
** match while others are left), vote, last vote taken back
*/

#include "mp3player.h"

/*
** 1 if the match m[at[0]] of the phase already had a game in the
** category at[1]
*/
static int played(library_t const *lib, tournament_t const *tour,
    stage_t const *st, int const *at)
{
    tmatch_t const *m = &st->m[at[0]];
    tgame_t const *game = NULL;

    for (int i = 0; i < tour->nb_games; i++) {
        game = &tour->games[i];
        if (game->phase == st->phase && game->round == m->round
            && game->match == m->match
            && strcmp(game->category, category_name(lib, at[1])) == 0
            && (game->winner == m->ids[0] || game->winner == m->ids[1]))
            return 1;
    }
    return 0;
}

/*
** 1 if a game may be drawn in this category: one of the pool, or one of
** the total when the pool is empty (a category of the pool removed since
** is not found)
*/
int tournament_in_pool(library_t const *lib, tournament_t const *tour,
    int category)
{
    if (tour->nb_pool == 0)
        return category_rated(lib, category);
    for (int i = 0; i < tour->nb_pool; i++)
        if (category_find(lib, tour->pool[i]) == category)
            return 1;
    return 0;
}

/*
** CAT_ALL if the categories are not drawn (or none is in the pool)
*/
int tournament_category(library_t const *lib, tournament_t const *tour,
    stage_t const *st, int index)
{
    int choices[MAX_CATEGORIES];
    int nb = 0;

    if (!tour->drawn)
        return CAT_ALL;
    for (int pass = 0; pass < 2 && nb == 0; pass++)
        for (int i = 0; i < lib->nb_cats; i++) {
            if (i != CAT_ALL && tournament_in_pool(lib, tour, i)
                && (pass == 1 || !played(lib, tour, st, (int [2]){index, i}))) {
                choices[nb] = i;
                nb++;
            }
        }
    return nb == 0 ? CAT_ALL : choices[rand() % nb];
}

/*
** 1 if a game of this category measures a flaw in the ranking of the
** tournament: the one who has more of it loses the game (in a battle it
** goes up, as the best example of the category)
*/
int tournament_flaw(library_t *lib, tournament_t const *tour, int category)
{
    return category >= 0 && category < lib->nb_cats && category != CAT_ALL
        && category_flaw(lib, tournament_board(tour), category);
}

/*
** game_at : {index of the match in the phase, side chosen (0 or 1: the
** winner, or the loser in a flaw), category of the game}
*/
int tournament_vote(library_t *lib, tournament_t *tour, stage_t *st,
    int const *game_at)
{
    tmatch_t const *m = &st->m[game_at[0]];
    tgame_t game = {0};
    int side = 0;

    game.date = time(NULL);
    game.phase = st->phase;
    game.round = m->round;
    game.match = m->match;
    snprintf(game.category, CAT_NAME_LEN, "%s",
        category_name(lib, game_at[2]));
    side = tournament_flaw(lib, tour, game_at[2]) ? 1 - game_at[1]
        : game_at[1];
    game.winner = m->ids[side];
    game.loser = m->ids[1 - side];
    if (tournament_game_add(tour, &game) == 84)
        return 84;
    db_save_tournaments(lib);
    return stage_build(tour, st->phase, st);
}

/*
** 1 if the phase shown has a game to take back (the last phase)
*/
int tournament_can_undo(tournament_t const *tour, int phase)
{
    return phase == tour->nb_phases - 1 && tour->nb_games > 0
        && tour->games[tour->nb_games - 1].phase == phase;
}

/*
** the last game of the last phase is taken back (never one of an
** earlier phase: its standings gave the players of the next one)
*/
int tournament_undo(library_t *lib, tournament_t *tour, stage_t *st)
{
    if (!tournament_can_undo(tour, st->phase))
        return 0;
    tour->nb_games--;
    db_save_tournaments(lib);
    return stage_build(tour, st->phase, st);
}

/*
** games of the match m[index] in the order they were played (indices in
** tour->games, out : room for all of them); returns their number
*/
int tournament_match_games(tournament_t const *tour, stage_t const *st,
    int index, int *out)
{
    tmatch_t const *m = &st->m[index];
    tgame_t const *game = NULL;
    int nb = 0;

    for (int j = st->first[index]; j < st->first[index + 1]; j++) {
        game = &tour->games[st->order[j]];
        if (game->winner == m->ids[0] || game->winner == m->ids[1]) {
            out[nb] = st->order[j];
            nb++;
        }
    }
    return nb;
}

/*
** categories of the pool still to be drawn in the match m[index] (out :
** MAX_CATEGORIES); none when the categories are not drawn
*/
int tournament_left_categories(library_t const *lib,
    tournament_t const *tour, stage_t const *st, int index, int *out)
{
    int nb = 0;

    if (!tour->drawn)
        return 0;
    for (int i = 0; i < lib->nb_cats; i++)
        if (i != CAT_ALL && tournament_in_pool(lib, tour, i)
            && !played(lib, tour, st, (int [2]){index, i})) {
            out[nb] = i;
            nb++;
        }
    return nb;
}
