/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** simulation of the games of a tournament: the category of a game is
** drawn as for a real one, its winner at random with the chance given
** by the Elo formula, from the ratings of the two players in this
** category (in the ranking of the tournament), from their VRS points
** (VRS_LOW if not in it), the mean of the two chances, or from their
** mixed scores (vrs_mixed.c) put on the scale of the VRS; the game is
** saved as a real one, marked as simulated
*/

#include <math.h>
#include "mp3player.h"

static double expected(double mine, double other)
{
    return 1.0 / (1.0 + pow(10.0, (other - mine) / 400.0));
}

static double rating(library_t *lib, tournament_t const *tour, int id,
    int category)
{
    arena_t arena = {tour->kind, tournament_board(tour), category};
    rank_t rank = {0};

    if (tour->kind == KIND_SONG)
        rank.song = song_resolve(lib, song_by_id(lib, id));
    else
        rank.artist = artist_by_id(lib, id);
    if (!rank.song && !rank.artist)
        return ELO_START;
    elo_score(lib, &arena, &rank);
    return rank.rating;
}

/*
** the points of a player, or its mixed score from VRS_LOW (0 %) to
** VRS_LOW + VRS_SPAN (100 %); VRS_LOW if it is not in the VRS
*/
static double points(library_t *lib, sim_t const *sim, int id)
{
    vrs_t const *found = vrs_find(sim->vrs, sim->nb_vrs,
        subject_resolve(lib, sim->tour->kind, id));

    if (!found)
        return VRS_LOW;
    if (sim->base == SIM_MIXED)
        return VRS_LOW + VRS_SPAN * found->mixed / 100;
    return found->points;
}

/*
** chance that ids[0] beats ids[1] in a game of this category (by the Elo
** of a flaw, the one rated higher has more of it: it is likelier to lose)
*/
double tournament_sim_chance(library_t *lib, sim_t const *sim,
    int const *ids, int category)
{
    double by_elo = 0;
    double by_vrs = 0;

    if (sim->base == SIM_CATEGORIES || sim->base == SIM_BOTH)
        by_elo = expected(rating(lib, sim->tour, ids[0], category),
            rating(lib, sim->tour, ids[1], category));
    if (tournament_flaw(lib, sim->tour, category))
        by_elo = 1 - by_elo;
    if (sim->base != SIM_CATEGORIES)
        by_vrs = expected(points(lib, sim, ids[0]), points(lib, sim, ids[1]));
    if (sim->base == SIM_CATEGORIES)
        return by_elo;
    if (sim->base == SIM_VRS || sim->base == SIM_MIXED)
        return by_vrs;
    return (by_elo + by_vrs) / 2;
}

/*
** one game of the match m[index] (not saved: the caller saves once at
** the end), then the phase is played again
*/
int tournament_sim_game(library_t *lib, sim_t const *sim, stage_t *st,
    int index)
{
    tmatch_t const *m = &st->m[index];
    int category = tournament_category(lib, sim->tour, st, index);
    double chance = tournament_sim_chance(lib, sim, m->ids, category);
    int side = rand() / (RAND_MAX + 1.0) < chance ? 0 : 1;
    tgame_t game = {0};

    game.date = time(NULL);
    game.phase = st->phase;
    game.round = m->round;
    game.match = m->match;
    snprintf(game.category, CAT_NAME_LEN, "%s",
        category_name(lib, category));
    game.winner = m->ids[side];
    game.loser = m->ids[1 - side];
    game.sim = 1;
    if (tournament_game_add(sim->tour, &game) == 84)
        return 84;
    return stage_build(sim->tour, st->phase, st);
}

/*
** 1 if a game of the match m[index] was simulated
*/
int tournament_sim_match(tournament_t const *tour, stage_t const *st,
    int index)
{
    for (int j = st->first[index]; j < st->first[index + 1]; j++)
        if (tour->games[st->order[j]].sim)
            return 1;
    return 0;
}
