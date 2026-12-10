/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a planned phase shown before it is launched: its empty brackets or
** tables, built for as many unknown players as it should have (its
** entrants and the qualified ones of the phase before); a side whose
** origin is known writes it ("A2", placement.c)
*/

#include "mp3player.h"

/*
** st = a phase of nb unknown players (empty if nb < 2) followed by left
** planned ones
*/
void tour_stage_empty(format_t const *fmt, int nb, int left, stage_t *st)
{
    tournament_t empty = {0};
    phase_t ph = {0};

    if (nb >= 2)
        ph.players = malloc(nb * sizeof(int));
    if (ph.players) {
        ph.fmt = *fmt;
        ph.nb_players = nb;
        for (int i = 0; i < nb; i++)
            ph.players[i] = TOURNEY_TBD;
        empty.phases = &ph;
        empty.nb_phases = 1;
        empty.planned.nb_phases = 1 + left;
    }
    stage_build(&empty, 0, st);
    free(ph.players);
}

/*
** players of a phase launched or planned, counted from the last one
** launched; -1 if they cannot be known
*/
static int phase_size(tournament_t const *tour, tplan_t const *plan,
    int phase)
{
    int at = tour->nb_phases - 1;
    int nb = at >= 0 ? tour->phases[at].nb_players : 0;
    format_t const *fmt = at >= 0 ? &tour->phases[at].fmt : NULL;

    for (int k = at + 1; nb >= 0 && k <= phase; k++) {
        nb = fmt ? phase_outgoing(fmt, nb, NULL) : 0;
        nb = nb < 0 ? -1 : nb + plan->phases[k].entrants;
        fmt = &plan->phases[k].fmt;
    }
    return nb;
}

/*
** who its players will be: the real results of the phase before once it
** is played, else those expected; returns 84 if they cannot be known
*/
static int preview_origins(app_t *app, tplan_t const *plan, int phase,
    origins_t *out)
{
    tourscene_t const *scene = app->tourscene;
    tournament_t const *tour = scene->tour;
    plan_phase_t const *ph = &plan->phases[phase];
    int *entrants = calloc(ph->entrants + 1, sizeof(int));
    stage_t st = {0};
    int ret = 84;

    if (entrants && phase == tour->nb_phases && phase > 0 && scene->last_done)
        ret = stage_build(tour, phase - 1, &st) == 84 ? 84
            : placement_real(ph, &st, entrants, ph->entrants, out);
    else if (entrants)
        ret = placement_expected(ph, phase == 0 ? NULL
            : phase <= tour->nb_phases ? &tour->phases[phase - 1].fmt
            : &plan->phases[phase - 1].fmt, phase == 0 ? 0
            : phase < tour->nb_phases + 1 ? tour->phases[phase - 1].nb_players
            : phase_size(tour, plan, phase - 1), out);
    stage_free(&st);
    free(entrants);
    return ret;
}

/*
** scene->stage = the planned phase without its players (empty if their
** number is not known); none of its matches can be played
*/
void tour_preview(app_t *app, int phase)
{
    tourscene_t *scene = app->tourscene;
    tplan_t const *plan = tournament_plan(app->lib, scene->tour);

    if (!plan || phase >= plan->nb_phases
        || preview_origins(app, plan, phase, &scene->origins) == 84)
        scene->origins.nb = 0;
    tour_stage_empty(plan && phase < plan->nb_phases
        ? &plan->phases[phase].fmt : NULL, scene->origins.nb, plan
        ? plan->nb_phases - phase - 1 : 0, &scene->stage);
    scene->stage.phase = phase;
}
