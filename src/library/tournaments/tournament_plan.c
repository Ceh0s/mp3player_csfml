/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the next phase of a tournament made from a template (its own copy, or
** the template itself for those made before): its format, and
** its players: the entrants of this phase (the lowest seeds among those
** waiting, the best ones come in later) and those qualified by the
** phase before, in the order of its placement (placement.c)
*/

#include "mp3player.h"

/*
** the waiting players who come in at this phase, by their seeds;
** returns their number
*/
static int entrants(tournament_t const *tour, int wanted, int *players)
{
    int *where = malloc((tour->nb_players + 1) * sizeof(int));
    int waiting = 0;
    int skip = 0;
    int nb = 0;

    if (!where || tournament_phases_of(tour, where, 0) == 84) {
        free(where);
        return 0;
    }
    for (int i = 0; i < tour->nb_players; i++)
        waiting += where[i] < 0;
    skip = waiting > wanted ? waiting - wanted : 0;
    for (int i = 0; i < tour->nb_players; i++) {
        if (where[i] >= 0)
            continue;
        if (skip > 0) {
            skip--;
            continue;
        }
        players[nb] = tour->players[i];
        nb++;
    }
    free(where);
    return nb;
}

/*
** its own phases planned, else those of its template (NULL if none)
*/
tplan_t const *tournament_plan(library_t const *lib,
    tournament_t const *tour)
{
    if (tour->planned.nb_phases > 0)
        return &tour->planned;
    return plan_by_id(lib, tour->plan);
}

/*
** phases planned for this tournament and not launched yet: it is not
** over, even when its last phase is played and nobody waits
*/
int tournament_planned_left(tournament_t const *tour)
{
    int left = tour->planned.nb_phases - tour->nb_phases;

    return left > 0 ? left : 0;
}

/*
** players : room for all the players of the tournament; returns the
** number of players of the next phase, 0 if none is planned; fmt gets
** its own copy of the format (format_clear) when it is not 0
*/
int tournament_plan_next(library_t *lib, tournament_t const *tour,
    format_t *fmt, int *players)
{
    tplan_t const *plan = tournament_plan(lib, tour);
    int phase = tour->nb_phases;
    origins_t origins = {NULL, 0, 1};
    stage_t st = {0};
    int nb = 0;

    if (!plan || phase >= plan->nb_phases
        || format_copy(fmt, &plan->phases[phase].fmt) == 84)
        return 0;
    nb = entrants(tour, plan->phases[phase].entrants, players);
    if (phase > 0 && stage_build(tour, phase - 1, &st) == 0
        && placement_real(&plan->phases[phase], &st, players, nb, &origins)
        == 0) {
        nb = origins.nb;
        for (int i = 0; i < nb; i++)
            players[i] = origins.list[i].id;
    }
    free(origins.list);
    stage_free(&st);
    return nb;
}
