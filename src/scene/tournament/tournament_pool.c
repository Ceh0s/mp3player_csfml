/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** creation of a tournament, right column when "Pool" is open: the
** categories its games may be drawn in, checked (those of the total at
** first), in the order of the list of the categories
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

static void row(app_t *app, int cat, float y)
{
    tourscene_t *scene = app->tourscene;

    if (widget_icon(app, (float [4]){960, y + 4, 40, 40}, ICON_CHECK,
            scene->pool[cat] ? ICON_FILLED : ICON_DIM))
        scene->pool[cat] = !scene->pool[cat];
    widget_fit(app, category_name(app->lib, cat), (float [4]){1020, y + 8, 26,
        740}, scene->pool[cat] ? &sfWhite : &gray);
}

void tour_pool_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    float top = 200;
    float area[4] = {950, top, 840, CONTENT_BOTTOM + app->extra_h - top};
    int nb = 0;
    int cat = 0;
    float y = 0;

    for (int i = 0; i < app->lib->nb_cats; i++)
        nb += stat_at(app->lib, i) != CAT_ALL;
    widget_text(app, "Pool des manches", (float [3]){960, 140, 26}, &sfWhite);
    scroll_frame(&scene->list, area, nb * 56);
    scroll_bar_draw(app, &scene->list);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    nb = 0;
    for (int i = 0; i < app->lib->nb_cats; i++) {
        cat = stat_at(app->lib, i);
        if (cat == CAT_ALL || cat < 0 || cat >= MAX_CATEGORIES)
            continue;
        y = scroll_y(&scene->list, nb * 56);
        nb++;
        if (scroll_seen(&scene->list, y, 48))
            row(app, cat, y);
    }
    scroll_rows_end(app);
}
