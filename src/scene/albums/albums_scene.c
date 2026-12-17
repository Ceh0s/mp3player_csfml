/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** "Albums" (button of the library): the albums found in the tags as
** covers (albums_grid.c), a click opens one (album_page.c); escape or
** the arrow go back to the covers, then to the library
*/

#include "mp3player.h"

/*
** id 0 shows every album; an album no longer found too; returns 84 if
** the memory is full
*/
int album_show(app_t *app, int id)
{
    albumscene_t *scene = app->albums;
    album_t *album = album_by_id(app->lib, id);

    free(scene->view);
    scene->view = NULL;
    scene->nb_view = 0;
    scroll_jump(&scene->list, 0);
    app->album_open = album ? id : 0;
    if (!album)
        return 0;
    scene->view = malloc(sizeof(song_t *) * (app->lib->nb + 1));
    if (!scene->view)
        return 84;
    scene->nb_view = playlist_sorted_view(app->lib, &album->list,
        scene->view);
    return 0;
}

int albums_init(app_t *app)
{
    app->albums = calloc(1, sizeof(albumscene_t));
    if (!app->albums)
        return 84;
    app->albums->bg = background_create(BG_BLUR_PATH,
        &app->albums->bg_texture);
    if (!app->albums->bg)
        return 84;
    return album_show(app, app->album_open);
}

static void view(app_t *app)
{
    if (app->album_open)
        album_page(app);
    else
        albums_grid(app);
    if (app->wg->mode == WG_IDLE || !widget_back(app))
        return;
    if (app->album_open)
        album_show(app, 0);
    else
        scene_back(app);
}

void albums_event(app_t *app, sfEvent *event)
{
    albumscene_t *scene = app->albums;

    if (event->type == sfEvtMouseWheelScrolled)
        scroll_wheel(app, &scene->list, event->mouseWheelScroll.delta,
            app->album_open ? ALBUM_ROW : ALBUM_CARD_H);
    if (event->type == sfEvtKeyPressed && event->key.code == sfKeyEscape) {
        if (app->album_open)
            album_show(app, 0);
        else
            scene_back(app);
    }
    if (event->type == sfEvtMouseButtonReleased
        && event->mouseButton.button == sfMouseRight)
        page_open(app, &scene->hover);
    if (event->type != sfEvtMouseButtonReleased
        || event->mouseButton.button != sfMouseLeft)
        return;
    app->wg->mode = WG_CLICK;
    view(app);
    app->wg->mode = WG_DRAW;
}

void albums_update(app_t *app)
{
    scroll_grab(app, &app->albums->list);
    scroll_update(app, &app->albums->list);
}

void albums_draw(app_t *app)
{
    background_draw(app, app->albums->bg);
    app->wg->mode = WG_DRAW;
    memset(&app->albums->hover, 0, sizeof(rank_t));
    view(app);
    widget_tip_draw(app);
}

void albums_layout(app_t *app)
{
    background_layout(app, app->albums->bg);
}

void albums_destroy(app_t *app)
{
    if (!app->albums)
        return;
    if (app->albums->bg)
        sfSprite_destroy(app->albums->bg);
    if (app->albums->bg_texture)
        sfTexture_destroy(app->albums->bg_texture);
    free(app->albums->view);
    free(app->albums);
    app->albums = NULL;
}
