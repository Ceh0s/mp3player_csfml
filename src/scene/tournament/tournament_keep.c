/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the tournament screen is shown again as it was left when coming back
** from a page (right click on a name) or from "En écoute": the phase or
** the tab shown, its place, the unfolded cards, the creation, or
** "Classement VRS" (app->tour_keep)
*/

#include "mp3player.h"

/*
** the two lists of the cards are taken from the scene, which is being
** destroyed
*/
static void keep_tournament(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tour_keep_t *keep = &app->tour_keep;

    keep->mode = TOUR_BRACKET;
    keep->tour = scene->tour->id;
    keep->page = scene->page;
    keep->tab = scene->tab;
    keep->scroll = scene->list.to;
    keep->x = scene->x_to;
    keep->nb = scene->tour->nb_players;
    keep->unfold_all = scene->unfold_all;
    keep->unfold = scene->unfold;
    keep->card_tab = scene->card_tab;
    scene->unfold = NULL;
    scene->card_tab = NULL;
}

/*
** called when the screen is left
*/
void tour_keep_save(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tour_keep_t *keep = &app->tour_keep;

    free(keep->unfold);
    free(keep->card_tab);
    memset(keep, 0, sizeof(tour_keep_t));
    if (scene->tour && scene->mode == TOUR_BRACKET)
        keep_tournament(app);
    if (scene->creating)
        keep->mode = TOUR_CREATE;
    tour_draft_keep(app);
    if (scene->mode == TOUR_VRS) {
        keep->mode = TOUR_VRS;
        keep->vrs = (vrs_keep_t){scene->vrs_kind, scene->vrs_board,
            scene->vrs_view, scene->peak_by, scene->list.to};
    }
}

static void show_tournament(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tour_keep_t const *keep = &app->tour_keep;

    if (keep->tab != scene->tab)
        tour_show_phase(app, keep->tab);
    if (keep->page != TOUR_PAGE_PHASE)
        tour_page(app, keep->page);
    if (keep->nb == scene->tour->nb_players && keep->unfold
        && keep->card_tab) {
        memcpy(scene->unfold, keep->unfold, keep->nb);
        memcpy(scene->card_tab, keep->card_tab, keep->nb);
        scene->unfold_all = keep->unfold_all;
    }
    scroll_jump(&scene->list, keep->scroll);
    scene->x_to = keep->x;
    scene->x_pos = keep->x;
}

/*
** once the screen is made (its tournament open, if there was one)
*/
void tour_keep_restore(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tour_keep_t const *keep = &app->tour_keep;

    if (keep->mode == TOUR_CREATE) {
        tour_create_start(app);
        return;
    }
    if (keep->mode == TOUR_VRS) {
        tour_vrs_restore(app, &keep->vrs);
        return;
    }
    if (keep->mode == TOUR_BRACKET && scene->tour
        && scene->tour->id == keep->tour)
        show_tournament(app);
}
