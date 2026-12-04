/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** tabs of the page of a tournament: one per phase ("Phase 1 : name of
** its format"), then "+" to add a phase once the last one is played
*/

#include "mp3player.h"

    #define TABS_TOP 205

static int tab(app_t *app, float *x, char const *name, int on)
{
    char label[TOURNEY_NAME + 32];
    float width = 0;
    int clicked = 0;

    snprintf(label, sizeof(label), on ? "> %s <" : "%s", name);
    width = widget_text_width(app, label, 22) + 32;
    if (width > 560)
        width = 560;
    if (*x + width > 1700)
        return 0;
    clicked = widget_button(app, (float [4]){*x, TABS_TOP, width, 44},
        label);
    *x += width + 10;
    return clicked;
}

/*
** returns 1 if the screen changed
*/
int tour_tabs(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tournament_t *tour = scene->tour;
    char name[TOURNEY_NAME + 16];
    float x = 130;

    for (int i = 0; i < tour->nb_phases; i++) {
        snprintf(name, sizeof(name), "Phase %d : %s", i + 1,
            tour->phases[i].fmt.name);
        if (tab(app, &x, name, i == scene->tab) && i != scene->tab) {
            tour_show_phase(app, i);
            return 1;
        }
    }
    if (scene->last_done && widget_icon_tip(app, (float [4]){x, TABS_TOP, 44, 44},
            ICON_PLUS, "Ajouter une phase")) {
        tour_phase_start(app);
        return 1;
    }
    return 0;
}
