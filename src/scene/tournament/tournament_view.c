/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** page of a tournament: its name and format, the next match or its
** winner, the bracket (tournament_bracket.c), the last vote taken back,
** its removal (two clicks)
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

static void header(app_t *app, tourscene_t *scene)
{
    tournament_t const *tour = scene->tour;
    char line[NAME_LEN];

    widget_fit(app, tour->name, (float [4]){130, 115, 40, 1000}, &sfWhite);
    snprintf(line, sizeof(line), "%d %s   -   BO%d   -   %s",
        tour->nb_players, tour->kind == KIND_SONG ? "musiques" : "artistes",
        tour->bo, tour->drawn ? "catégories tirées au hasard"
        : "Tout confondu");
    widget_text(app, line, (float [3]){130, 170, 22}, &gray);
}

/*
** "Prochain match" while it goes on, then the winner and its image
*/
static int next(app_t *app, tourscene_t *scene)
{
    int champion = bracket_champion(&scene->bracket);
    rank_t const *rank = tour_rank(scene, champion);
    char line[NAME_LEN + 16];

    if (!rank) {
        if (widget_icon_button(app, (float [4]){1430, 115, 350, 56},
                ICON_SWORDS, "Prochain match")) {
            tour_play(app, bracket_next(&scene->bracket));
            return 1;
        }
        return 0;
    }
    widget_image(app, image_get(app, rank, 1), (float [4]){1130, 110, 72,
        72}, rank->artist != NULL);
    widget_icon(app, (float [4]){1220, 118, 56, 56}, ICON_TROPHY,
        ICON_FILLED);
    snprintf(line, sizeof(line), "%s", rank_name(rank));
    widget_fit(app, line, (float [4]){1290, 128, 30, 500}, &sfWhite);
    return 0;
}

/*
** returns 1 if the tournament was removed
*/
static int bottom(app_t *app, tourscene_t *scene)
{
    float y = 840 + app->extra_h;

    if (scene->tour->nb_games > 0 && widget_icon_button(app,
            (float [4]){130, y, 440, 56}, ICON_UNDO,
            "Annuler le dernier vote")) {
        scene->remove_ask = 0;
        tournament_undo(app->lib, scene->tour, &scene->bracket);
    }
    widget_text(app, "Clic droit sur un nom : sa page",
        (float [3]){620, y + 16, 22}, &gray);
    if (!widget_icon_button(app, (float [4]){1380, y, 400, 56}, ICON_TRASH,
            scene->remove_ask ? "Confirmer la suppression"
            : "Supprimer le tournoi"))
        return 0;
    if (!scene->remove_ask) {
        scene->remove_ask = 1;
        return 0;
    }
    tournament_remove(app->lib, scene->tour);
    db_save_tournaments(app->lib);
    tour_back_to_list(app);
    return 1;
}

void tour_bracket_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    header(app, scene);
    if (next(app, scene) || bottom(app, scene))
        return;
    tour_bracket_rounds(app);
    if (scene->mode == TOUR_BRACKET && widget_back(app))
        tour_back_to_list(app);
}
