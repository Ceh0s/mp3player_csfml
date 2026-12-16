/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a swiss phase: its table on the left of the rounds (the ones out in
** gray), a line under the qualified places
*/

#include "mp3player.h"

/*
** the qualified ones once it is over, before that as many as expected
** (none if it is not known: not as many wins as losses)
*/
static int qualified_count(stage_t const *st)
{
    int nb = 0;

    if (!st->done)
        return one_outgoing(&st->fmt, st->nb_players, NULL);
    for (int i = 0; i < st->nb_players; i++)
        nb += st->rank[i].out == 2;
    return nb;
}

static void table(app_t *app, stage_t const *st, float top)
{
    int qualified = qualified_count(st);

    tour_table(app, st, (int [4]){0, st->nb_players, st->nb_players,
        qualified}, scroll_y(&app->tourscene->list, top));
}

/*
** a table for each part when the phase is cut into several ones
*/
void tour_swiss_draw(app_t *app)
{
    stage_t const *st = &app->tourscene->stage;

    if (st->fmt.type != FMT_SWISS || app->wg->mode != WG_DRAW)
        return;
    for (int p = 0; p < st->nb_parts; p++)
        table(app, &st->parts[p], st->parts[p].top + SPLIT_HEAD);
    if (st->nb_parts == 0)
        table(app, st, 0);
}
