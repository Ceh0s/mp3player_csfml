/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** "Albums" (button of the library): the albums found in the tags as
** covers (albums_grid.c), a click opens one (album_page.c); escape or
** the arrow go back to the covers, then to the library
*/

#include "mp3player.h"

static int seen_in_tracks(album_t const *album, song_t const *song)
{
    for (int t = 0; album->info && t < album->info->nb; t++)
        if (album->tracks[t] == song)
            return 1;
    return 0;
}

/*
** the tracks of the album in their order (the missing ones too), or
** its songs when none of its tracks was found (album_order.c)
*/
static void make_rows(albumscene_t *scene, album_t const *album)
{
    int size = scene->nb_view + (album->info ? album->info->nb : 0);

    scene->rows = malloc(sizeof(album_row_t) * (size + 1));
    if (!scene->rows)
        return;
    for (int t = 0; album->info && t < album->info->nb; t++) {
        scene->rows[scene->nb_rows].song = album->tracks[t];
        scene->rows[scene->nb_rows].track = &album->info->tracks[t];
        scene->nb_rows++;
    }
    for (int i = 0; i < scene->nb_view; i++)
        if (!seen_in_tracks(album, scene->view[i])) {
            scene->rows[scene->nb_rows].song = scene->view[i];
            scene->rows[scene->nb_rows].track = NULL;
            scene->nb_rows++;
        }
}

/*
** the songs and lines of the album open made again, the place in the
** list kept (its tracks were just read on YouTube Music)
*/
void album_rows(app_t *app)
{
    albumscene_t *scene = app->albums;
    album_t *album = album_by_id(app->lib, app->album_open);

    free(scene->view);
    free(scene->rows);
    scene->view = NULL;
    scene->rows = NULL;
    scene->nb_view = 0;
    scene->nb_rows = 0;
    if (!album)
        return;
    scene->view = malloc(sizeof(song_t *) * (app->lib->nb + 1));
    if (!scene->view)
        return;
    scene->nb_view = playlist_sorted_view(app->lib, &album->list,
        scene->view);
    make_rows(scene, album);
}

/*
** id 0 shows every album; an album no longer found too. The covers are
** shown again where they were left, an album from its top
*/
int album_show(app_t *app, int id)
{
    free(app->albums->cands);
    app->albums->cands = NULL;
    app->albums->nb_cands = 0;
    app->albums->pick = -1;
    if (!app->album_open)
        app->album_keep.grid = app->albums->list.to;
    app->album_open = album_by_id(app->lib, id) ? id : 0;
    scroll_jump(&app->albums->list,
        app->album_open ? 0 : app->album_keep.grid);
    album_rows(app);
    return 0;
}

/*
** back from a page opened by a right click: the screen as it was left
*/
static void keep_restore(app_t *app)
{
    album_keep_t *keep = &app->album_keep;

    if (!keep->active)
        return;
    scroll_jump(&app->albums->list,
        app->album_open ? keep->page : keep->grid);
    keep->active = 0;
}

int albums_init(app_t *app)
{
    app->albums = calloc(1, sizeof(albumscene_t));
    if (!app->albums)
        return 84;
    app->albums->pick = -1;
    app->albums->bg = background_create(BG_BLUR_PATH,
        &app->albums->bg_texture);
    if (!app->albums->bg)
        return 84;
    app->albums->list.to = app->album_keep.grid;
    album_show(app, app->album_open);
    keep_restore(app);
    return 0;
}

/*
** while a track's song is chosen (album_pick.c), the page is only drawn
** under the window, out of reach of the mouse
*/
static void view(app_t *app)
{
    sfVector2f mouse = app->mouse;

    if (app->album_open && app->albums->pick >= 0) {
        if (app->wg->mode == WG_DRAW) {
            app->mouse = (sfVector2f){-10000, -10000};
            album_page(app);
            app->mouse = mouse;
        }
        album_pick(app);
        return;
    }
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

    if (album_pick_event(app, event))
        return;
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
        && event->mouseButton.button == sfMouseRight
        && (scene->hover.song || scene->hover.artist)) {
        if (app->album_open)
            app->album_keep.page = scene->list.to;
        else
            app->album_keep.grid = scene->list.to;
        app->album_keep.active = 1;
        page_open(app, &scene->hover);
        return;
    }
    if (event->type != sfEvtMouseButtonReleased
        || event->mouseButton.button != sfMouseLeft)
        return;
    app->wg->mode = WG_CLICK;
    view(app);
    app->wg->mode = WG_DRAW;
}

void albums_update(app_t *app)
{
    if (app->albums->pick >= 0) {
        scroll_grab(app, &app->albums->pick_list);
        scroll_update(app, &app->albums->pick_list);
        return;
    }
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
    free(app->albums->rows);
    free(app->albums->cands);
    free(app->albums);
    app->albums = NULL;
}
