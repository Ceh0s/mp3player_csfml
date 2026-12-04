/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** games of a tournament: category of the next game (drawn as the maps
** of a match, never twice in the same match while others are left),
** vote, last vote taken back
*/

#include "mp3player.h"

/*
** 1 if the match m[at[0]] already had a game in the category at[1]
*/
static int played(library_t const *lib, tournament_t const *tour,
    bracket_t const *b, int const *at)
{
    int index = at[0];
    tmatch_t const *m = &b->m[index];
    tgame_t const *game = NULL;
    int round = 0;
    int match = 0;

    bracket_place(b, index, &round, &match);
    for (int i = 0; i < tour->nb_games; i++) {
        game = &tour->games[i];
        if (game->round == round && game->match == match
            && strcmp(game->category, category_name(lib, at[1])) == 0
            && (game->winner == m->ids[0] || game->winner == m->ids[1]))
            return 1;
    }
    return 0;
}

/*
** CAT_ALL if the categories are not drawn (or none is in the total)
*/
int tournament_category(library_t const *lib, tournament_t const *tour,
    bracket_t const *b, int index)
{
    int choices[MAX_CATEGORIES];
    int nb = 0;

    if (!tour->drawn)
        return CAT_ALL;
    for (int pass = 0; pass < 2 && nb == 0; pass++)
        for (int i = 0; i < lib->nb_cats; i++) {
            if (category_rated(lib, i)
                && (pass == 1 || !played(lib, tour, b, (int [2]){index, i}))) {
                choices[nb] = i;
                nb++;
            }
        }
    return nb == 0 ? CAT_ALL : choices[rand() % nb];
}

/*
** game_at : {index of the match in the bracket, side of the winner (0 or
** 1), category of the game}
*/
int tournament_vote(library_t *lib, tournament_t *tour, bracket_t *b,
    int const *game_at)
{
    tmatch_t const *m = &b->m[game_at[0]];
    tgame_t game = {0};

    game.date = time(NULL);
    bracket_place(b, game_at[0], &game.round, &game.match);
    snprintf(game.category, CAT_NAME_LEN, "%s",
        category_name(lib, game_at[2]));
    game.winner = m->ids[game_at[1]];
    game.loser = m->ids[1 - game_at[1]];
    if (tournament_game_add(tour, &game) == 84)
        return 84;
    db_save_tournaments(lib);
    return bracket_build(tour, b);
}

int tournament_undo(library_t *lib, tournament_t *tour, bracket_t *b)
{
    if (tour->nb_games == 0)
        return 0;
    tour->nb_games--;
    db_save_tournaments(lib);
    return bracket_build(tour, b);
}
