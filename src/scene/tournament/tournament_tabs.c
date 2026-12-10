/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** tabs of the page of a tournament: one per phase ("Phase 1 : name of
** its format", shorter when they do not all fit), those only planned in
** gray, then once the last one is played "+" to add a phase (a pencil to
** change the next one planned); "Participants" and "Classement" on the right, never cut
*/

#include "mp3player.h"

    #define TABS_TOP 205
    #define TOUR_TABS_RIGHT 1780
    #define TAB_ON 1
    #define TAB_GRAY 2

static float tab_width(app_t *app, char const *label)
{
    float width = widget_text_width(app, label, 22) + 32;

    return width > 560 ? 560 : width;
}

/*
** phases launched, then planned
*/
static int count(library_t *lib, tournament_t const *tour)
{
    tplan_t const *plan = tournament_plan(lib, tour);

    if (plan && plan->nb_phases > tour->nb_phases)
        return plan->nb_phases;
    return tour->nb_phases;
}

/*
** "Phase 2 : name", with its own tier if it has one planned ("Phase 1
** (Tier C) : name"); only "Phase 2" from the size 1 (the tab shown from
** the size 2), "2" at the size 3; name : TOURNEY_NAME + 32 bytes
*/
static void phase_name(app_t *app, int i, int size, char *name)
{
    tournament_t const *tour = app->tourscene->tour;
    tplan_t const *plan = tournament_plan(app->lib, tour);
    int tier = plan && i < plan->nb_phases ? plan->phases[i].tier : 0;
    char label[TOURNEY_NAME];

    if (size == 3 || size == 2 || (size == 1 && i != app->tourscene->tab)) {
        snprintf(name, TOURNEY_NAME + 32, size == 3 ? "%d" : "Phase %d",
            i + 1);
        return;
    }
    format_label(app->lib, i < tour->nb_phases ? &tour->phases[i].fmt
        : &plan->phases[i].fmt, label);
    if (tier > 0)
        snprintf(name, TOURNEY_NAME + 32, "Phase %d (Tier %s) : %s", i + 1,
            tier_name(tier), label);
    else
        snprintf(name, TOURNEY_NAME + 32, "Phase %d : %s", i + 1,
            label);
}

/*
** the first size (0 = the whole names) with which every tab fits in the
** width, as if the shown one was written with "> <" on every page
*/
static int fitting(app_t *app, float width)
{
    int nb = count(app->lib, app->tourscene->tour);
    char name[TOURNEY_NAME + 32];
    char label[TOURNEY_NAME + 48];
    float used = 0;

    for (int size = 0; size < 3; size++) {
        used = 0;
        for (int i = 0; i < nb; i++) {
            phase_name(app, i, size, name);
            snprintf(label, sizeof(label), i == app->tourscene->tab
                ? "> %s <" : "%s", name);
            used += tab_width(app, label) + 10;
        }
        if (used <= width)
            return size;
    }
    return 3;
}

/*
** xl : left of the tab (moved after it), right it may not pass (it is
** not drawn then); state : 0, TAB_ON (shown), TAB_GRAY (planned)
*/
static int tab(app_t *app, float *xl, char const *name, int state)
{
    static const sfColor gray = {150, 150, 150, 255};
    char label[TOURNEY_NAME + 48];
    float width = 0;
    int clicked = 0;

    snprintf(label, sizeof(label), state & TAB_ON ? "> %s <" : "%s", name);
    width = tab_width(app, label);
    if (xl[0] + width > xl[1])
        return 0;
    clicked = widget_button(app, (float [4]){xl[0], TABS_TOP, width, 44},
        state & TAB_GRAY ? "" : label);
    if (state & TAB_GRAY)
        widget_text(app, label, (float [3]){xl[0] + (width
            - widget_text_width(app, label, 22)) / 2, TABS_TOP + 8, 22},
            &gray);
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
** returns 1 if the screen of the next phase is now open
*/
static int add_button(app_t *app, float x)
{
    int planned = tour_plan_left(app);

    if (!app->tourscene->last_done || app->tourscene->sim_running
        || !widget_icon_tip(app, (float [4]){x, TABS_TOP, 44, 44}, planned
            ? ICON_EDIT : ICON_PLUS, planned ? "Modifier la phase suivante"
            : "Ajouter une phase"))
        return 0;
    tour_phase_start(app);
    return 1;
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
    int size = fitting(app, xl[1] - xl[0]);
    int on = 0;

    if (pages(app, right))
        return 1;
    for (int i = 0; i < count(app->lib, tour); i++) {
        phase_name(app, i, size, name);
        on = i == scene->tab && scene->page == TOUR_PAGE_PHASE;
        if (tab(app, xl, name, (on ? TAB_ON : 0) | (i >= tour->nb_phases
                ? TAB_GRAY : 0)) && !on) {
            tour_show_phase(app, i);
            return 1;
        }
    }
    return add_button(app, xl[0]);
}
