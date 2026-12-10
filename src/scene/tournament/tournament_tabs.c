/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** tabs of the page of a tournament: one per phase ("Phase 1 : name of
** its format"), then "+" to add a phase once the last one is played;
** "Participants" and "Classement" on the right, never cut
*/

#include "mp3player.h"

    #define TABS_TOP 205
    #define TOUR_TABS_RIGHT 1780

static float tab_width(app_t *app, char const *label)
{
    float width = widget_text_width(app, label, 22) + 32;

    return width > 560 ? 560 : width;
}

/*
** "Phase 2 : name", with its own tier if it has one planned ("Phase 1
** (Tier C) : name"); name : TOURNEY_NAME + 32 bytes
*/
static void phase_name(library_t *lib, tournament_t const *tour, int i,
    char *name)
{
    tplan_t const *plan = tournament_plan(lib, tour);
    int tier = plan && i < plan->nb_phases ? plan->phases[i].tier : 0;
    char label[TOURNEY_NAME];

    format_label(lib, &tour->phases[i].fmt, label);
    if (tier > 0)
        snprintf(name, TOURNEY_NAME + 32, "Phase %d (Tier %s) : %s", i + 1,
            tier_name(tier), label);
    else
        snprintf(name, TOURNEY_NAME + 32, "Phase %d : %s", i + 1,
            label);
}

/*
** xl : left of the tab (moved after it), right it may not pass (it is
** not drawn then)
*/
static int tab(app_t *app, float *xl, char const *name, int on)
{
    char label[TOURNEY_NAME + 48];
    float width = 0;
    int clicked = 0;

    snprintf(label, sizeof(label), on ? "> %s <" : "%s", name);
    width = tab_width(app, label);
    if (xl[0] + width > xl[1])
        return 0;
    clicked = widget_button(app, (float [4]){xl[0], TABS_TOP, width, 44},
        label);
    xl[0] += width + 10;
    return clicked;
}

/*
** the phase, the players or the standings shown, from the top
*/
void tour_page(app_t *app, int page)
{
    tourscene_t *scene = app->tourscene;

    scene->page = page;
    scene->navigate = 0;
    scroll_jump(&scene->list, 0);
    if (page == TOUR_PAGE_STANDINGS)
        tour_vrs_load(app, scene->tour->kind);
}

/*
** "Participants" and "Classement" from their left x; returns 1 if the
** screen changed
*/
static int pages(app_t *app, float x)
{
    tourscene_t *scene = app->tourscene;
    char const *names[2] = {"Participants", "Classement"};
    int on = 0;
    float xl[2] = {x, TOUR_TABS_RIGHT};

    for (int i = 0; i < 2; i++) {
        on = (int)scene->page == TOUR_PAGE_PLAYERS + i;
        if (tab(app, xl, names[i], on) && !on) {
            tour_page(app, TOUR_PAGE_PLAYERS + i);
            return 1;
        }
    }
    return 0;
}

/*
** returns 1 if the screen changed
*/
int tour_tabs(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tournament_t *tour = scene->tour;
    char name[TOURNEY_NAME + 32];
    float right = TOUR_TABS_RIGHT - tab_width(app, "> Participants <")
        - tab_width(app, "> Classement <") - 10;
    float xl[2] = {130, right - 64};
    int on = 0;

    if (pages(app, right))
        return 1;
    for (int i = 0; i < tour->nb_phases; i++) {
        phase_name(app->lib, tour, i, name);
        on = i == scene->tab && scene->page == TOUR_PAGE_PHASE;
        if (tab(app, xl, name, on) && !on) {
            tour_show_phase(app, i);
            return 1;
        }
    }
    if (scene->last_done && widget_icon_tip(app, (float [4]){xl[0], TABS_TOP,
            44, 44}, ICON_PLUS, "Ajouter une phase")) {
        tour_phase_start(app);
        return 1;
    }
    return 0;
}
