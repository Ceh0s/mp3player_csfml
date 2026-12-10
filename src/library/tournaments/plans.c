/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** templates of tournaments (lib->plans, tournament_plans.tsv): a list of
** phases, each with its format and its entrants; a template copied,
** added, removed, and its phases added or removed at the end
*/

#include "mp3player.h"

tplan_t const *plan_by_id(library_t const *lib, int id)
{
    for (tplan_t const *plan = lib->plans; plan; plan = plan->next)
        if (plan->id == id)
            return plan;
    return NULL;
}

/*
** players of the template: the sum of its entrants
*/
int plan_total(tplan_t const *plan)
{
    int total = 0;

    for (int i = 0; i < plan->nb_phases; i++)
        total += plan->phases[i].entrants;
    return total;
}

/*
** a phase added at the end of plan (fmt copied first: it may be one of
** its phases, moved by realloc); returns 84 on failure
*/
int plan_phase_add(tplan_t *plan, format_t const *fmt, int entrants)
{
    plan_phase_t *phases = NULL;
    format_t copy;

    if (format_copy(&copy, fmt) == 84)
        return 84;
    phases = realloc(plan->phases, (plan->nb_phases + 1)
        * sizeof(plan_phase_t));
    if (!phases) {
        format_clear(&copy);
        return 84;
    }
    plan->phases = phases;
    memset(&plan->phases[plan->nb_phases], 0, sizeof(plan_phase_t));
    plan->phases[plan->nb_phases].fmt = copy;
    plan->phases[plan->nb_phases].entrants = entrants;
    plan->nb_phases++;
    return 0;
}

/*
** the last phase taken away
*/
void plan_phase_drop(tplan_t *plan)
{
    plan->nb_phases--;
    format_clear(&plan->phases[plan->nb_phases].fmt);
    free(plan->phases[plan->nb_phases].hand);
}

/*
** its phases and their formats freed (no phase left)
*/
void plan_phases_free(tplan_t *plan)
{
    while (plan->nb_phases > 0)
        plan_phase_drop(plan);
    free(plan->phases);
    plan->phases = NULL;
}

/*
** to = from with its own phases (to->next is NULL); returns 84 on failure
** (to has no phase then)
*/
int plan_copy(tplan_t *to, tplan_t const *from)
{
    *to = *from;
    to->next = NULL;
    to->phases = NULL;
    to->nb_phases = 0;
    for (int i = 0; i < from->nb_phases; i++) {
        if (plan_phase_add(to, &from->phases[i].fmt,
                from->phases[i].entrants) == 84)
            return 84;
        to->phases[i].tier = from->phases[i].tier;
        to->phases[i].placement = from->phases[i].placement;
        if (placement_set(&to->phases[i], from->phases[i].hand,
                from->phases[i].nb_hand) == 84)
            return 84;
    }
    return 0;
}

/*
** a copy of plan added at the end of the list (a new id when its id is
** not > 0)
*/
tplan_t *plan_add(library_t *lib, tplan_t const *plan)
{
    tplan_t *copy = malloc(sizeof(tplan_t));
    tplan_t **last = &lib->plans;

    if (!copy)
        return NULL;
    if (plan_copy(copy, plan) == 84) {
        plan_phases_free(copy);
        free(copy);
        return NULL;
    }
    if (copy->id <= 0)
        copy->id = lib->next_plan > 0 ? lib->next_plan : 1;
    if (copy->id >= lib->next_plan)
        lib->next_plan = copy->id + 1;
    while (*last)
        last = &(*last)->next;
    *last = copy;
    return copy;
}

/*
** plan = NULL removes all of them (when the app closes)
*/
void plan_remove(library_t *lib, tplan_t const *plan)
{
    tplan_t **link = &lib->plans;
    tplan_t *next = NULL;

    while (*link) {
        next = (*link)->next;
        if (!plan || *link == plan) {
            plan_phases_free(*link);
            free(*link);
            *link = next;
        } else
            link = &(*link)->next;
    }
}
