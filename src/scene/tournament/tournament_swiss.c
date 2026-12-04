/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a swiss phase: its table on the left of the rounds (the ones out in
** gray), a line under the qualified ones once it is over
*/

#include "mp3player.h"

void tour_swiss_draw(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    stage_t const *st = &scene->stage;
    int qualified = 0;

    if (st->fmt.type != FMT_SWISS || app->wg->mode != WG_DRAW)
        return;
    for (int i = 0; i < st->nb_players && st->done; i++)
        qualified += st->rank[i].out == 2;
    tour_table(app, (int [4]){0, st->nb_players, st->nb_players, qualified},
        scroll_y(&scene->list, 0));
}
