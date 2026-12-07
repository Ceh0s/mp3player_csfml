/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** final standings of a tournament (tournament_final.c): place, image,
** name, phase where the player stopped, prize money once the place is
** known and paid (tournament_prize.c), VRS points of the player now (vrs.c, built
** when the tab is opened); "provisoire" while it goes on
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};
static const sfColor medals[3] = {
    {235, 190, 60, 255},
    {200, 200, 210, 255},
    {205, 130, 70, 255}
};

    #define ROW_H 64

static void header(app_t *app)
{
    tourscene_t const *scene = app->tourscene;

    if (!scene->finished)
        widget_text(app, "Classement provisoire",
            (float [3]){496, 268, 22}, &gray);
    widget_text(app, "Place", (float [3]){300, 270, 20}, &gray);
    widget_text(app, "Phase", (float [3]){1160, 270, 20}, &gray);
    widget_text(app, "Récompense", (float [3]){1400, 270, 20}, &gray);
    widget_text(app, "VRS", (float [3]){1640, 270, 20}, &gray);
}

static void row(app_t *app, tfinal_t const *f, float y)
{
    tourscene_t *scene = app->tourscene;
    rank_t const *rank = &scene->ranks[f->seed];
    sfColor const *color = &sfWhite;
    tplace_t place = {0};
    long prize = 0;
    char text[32];

    place.place = f->place;
    place.last = f->last;
    if (f->place >= 1 && f->place <= 3 && f->last == f->place)
        color = &medals[f->place - 1];
    place_text(&place, text);
    widget_text(app, text, (float [3]){300, y + 16, 26}, color);
    if (mouse_in_rect(app, (float [4]){130, y, 1640, ROW_H})
        && (rank->song || rank->artist))
        scene->hover = *rank;
    if (rank->song || rank->artist) {
        widget_image(app, image_get(app, rank, 1), (float [4]){420, y + 4,
            56, 56}, rank->artist != NULL);
        widget_rank(app, rank, (float [4]){496, y + 6, 640, 52}, &sfWhite);
    }
    if (f->phase < 0)
        snprintf(text, sizeof(text), "Qualifié d'office");
    else
        snprintf(text, sizeof(text), "Phase %d", f->phase + 1);
    widget_fit(app, text, (float [4]){1160, y + 18, 22, 220}, &gray);
    prize = f->place > 0 ? tournament_prize(scene->tour, f->place, f->last)
        : 0;
    if (prize > 0)
        money_text(prize, text, sizeof(text));
    else
        snprintf(text, sizeof(text), "-");
    widget_text(app, text, (float [3]){1400, y + 18, 22},
        prize > 0 ? &sfWhite : &gray);
    vrs_points_text(scene->vrs, scene->nb_vrs, subject_resolve(app->lib,
        scene->tour->kind, f->id), text, sizeof(text));
    widget_text(app, text, (float [3]){1640, y + 18, 22}, &sfWhite);
}

void tour_standings_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int nb = scene->tour->nb_players;
    float y = 0;

    if (app->wg->mode != WG_DRAW)
        return;
    header(app);
    tour_list_area(app, nb * ROW_H);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    for (int i = 0; i < nb; i++) {
        y = scroll_y(&scene->list, i * ROW_H);
        if (scroll_seen(&scene->list, y, ROW_H))
            row(app, &scene->final[i], y);
    }
    scroll_rows_end(app);
}
