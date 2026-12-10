/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a planned phase shown before it is launched: its empty brackets or
** tables, built for as many unknown players as it should have (its
** entrants and the qualified ones of the phase before)
*/

#include "mp3player.h"

/*
** players of the planned phase, counted from the last one launched (its
** real qualified ones once it is played); -1 if they cannot be known
*/
static int preview_size(tourscene_t const *scene, tplan_t const *plan,
    int phase)
{
    tournament_t const *tour = scene->tour;
    phase_t const *last = NULL;
    stage_t st = {0};
    int nb = 0;

    if (tour->nb_phases > 0) {
        last = &tour->phases[tour->nb_phases - 1];
        nb = phase_outgoing(&last->fmt, last->nb_players, NULL);
        if (scene->last_done
            && stage_build(tour, tour->nb_phases - 1, &st) == 0) {
            nb = 0;
            for (int i = 0; i < st.nb_players; i++)
                nb += st.rank[i].out == 2;
        }
        stage_free(&st);
    }
    for (int k = tour->nb_phases; nb >= 0 && k < phase; k++)
        nb = phase_outgoing(&plan->phases[k].fmt, plan->phases[k].entrants
            + nb, NULL);
    return nb < 0 ? -1 : nb + plan->phases[phase].entrants;
}

/*
** scene->stage = the planned phase without its players (empty if their
** number is not known); none of its matches can be played
*/
void tour_preview(app_t *app, int phase)
{
    tourscene_t *scene = app->tourscene;
    tplan_t const *plan = tournament_plan(app->lib, scene->tour);
    tournament_t empty = {0};
    phase_t ph = {0};
    int nb = 0;

    if (plan && phase < plan->nb_phases)
        nb = preview_size(scene, plan, phase);
    if (nb >= 2)
        ph.players = malloc(nb * sizeof(int));
    if (ph.players) {
        ph.fmt = plan->phases[phase].fmt;
        ph.nb_players = nb;
        for (int i = 0; i < nb; i++)
            ph.players[i] = TOURNEY_TBD;
        empty.phases = &ph;
        empty.nb_phases = 1;
        empty.planned.nb_phases = plan->nb_phases - phase;
    }
    stage_build(&empty, 0, &scene->stage);
    scene->stage.phase = phase;
    free(ph.players);
}
