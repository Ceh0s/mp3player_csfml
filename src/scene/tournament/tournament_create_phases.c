/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** creation of a tournament: its phases planned (scene->draft_plan, a copy
** of the template chosen or set by hand), edited on the right as in a
** template (tournament_plan_edit.c), saved as a template if wanted; the
** tournament keeps its copy
*/

#include "mp3player.h"

/*
** the phases planned become a copy of plan (none if NULL)
*/
void tour_draft_plan_set(tourscene_t *scene, tplan_t const *plan)
{
    plan_phases_free(&scene->draft_plan);
    memset(&scene->draft_plan, 0, sizeof(tplan_t));
    scene->draft_phase = -1;
    if (plan && plan_copy(&scene->draft_plan, plan) == 84)
        plan_phases_free(&scene->draft_plan);
}

/*
** a new template with the phases planned, named as the tournament
*/
static void save_plan(app_t *app, tourscene_t *scene)
{
    tplan_t copy = scene->draft_plan;
    tplan_t const *added = NULL;

    copy.id = 0;
    snprintf(copy.name, TOURNEY_NAME, "%s", scene->draft.name[0] != '\0'
        ? scene->draft.name : "Modèle");
    added = plan_add(app->lib, &copy);
    if (!added)
        return;
    db_save_plans(app->lib);
    scene->draft.plan = added->id;
}

void tour_create_phases_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int before = plan_total(&scene->draft_plan);

    if (scene->draft_plan.nb_phases > 0 && scene->draft_phase < 0
        && widget_icon_button(app, (float [4]){1000, 180, 460, 56},
            ICON_SAVE, "Enregistrer comme modèle"))
        save_plan(app, scene);
    tour_plan_phases(app, &(plan_edit_t){&scene->draft_plan,
        &scene->draft_phase, 0, tour_checked(scene)});
    if (scene->draft.board == BOARD_VRS
        && plan_total(&scene->draft_plan) != before)
        tour_plan_checks(app);
}
