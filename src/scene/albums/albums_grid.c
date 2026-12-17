/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** every album as a cover with its name, its artist and its number of
** songs, ALBUM_COLS per row; a click opens it
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

static int count_albums(library_t *lib)
{
    int nb = 0;

    for (album_t *album = lib->albums; album; album = album->next)
        nb++;
    return nb;
}

/*
** "15 titres", or "6 / 15 titres" when the library has only some of the
** tracks of the album (nb : songs of the album in the library)
*/
void album_count_text(album_t const *album, int nb, char *out, int size)
{
    if (album->info && album->found < album->info->nb)
        snprintf(out, size, "%d / %d titres", album->found,
            album->info->nb);
    else
        snprintf(out, size, "%d titres", nb);
}

/*
** "C418 · 15 titres", or several artists
*/
static void artist_line(app_t *app, album_t const *album, char *out,
    int size)
{
    artist_t *artist = artist_by_id(app->lib, album->artist);
    char count[64];

    album_count_text(album, album->list.nb, count, sizeof(count));
    snprintf(out, size, "%s · %s", artist ? artist->name
        : "Artistes variés", count);
}

static void card(app_t *app, album_t const *album, float x, float y)
{
    float rect[4] = {x, y, ALBUM_CARD_W - 20, ALBUM_CARD_H - 20};
    rank_t rank = {NULL, NULL, 0, 0, 0, 0, 0};
    char line[NAME_LEN + 32];

    if (app->wg->mode == WG_CLICK && mouse_in_rect(app, rect)) {
        album_show(app, album->list.id);
        app->wg->mode = WG_IDLE;
        return;
    }
    if (app->wg->mode != WG_DRAW)
        return;
    if (mouse_in_rect(app, rect))
        widget_box(app, rect, 1);
    rank.song = song_resolve(app->lib, song_by_id(app->lib,
        album->list.songs[0]));
    widget_image(app, image_get(app, &rank, 0), (float [4]){x + 10, y + 10,
        ALBUM_CARD_W - 40, ALBUM_CARD_W - 40}, 0);
    widget_fit(app, album->list.name, (float [4]){x + 10, y + ALBUM_CARD_W
        - 20, 26, ALBUM_CARD_W - 40}, &sfWhite);
    artist_line(app, album, line, sizeof(line));
    widget_fit(app, line, (float [4]){x + 10, y + ALBUM_CARD_W + 16, 20,
        ALBUM_CARD_W - 40}, &gray);
}

void albums_grid(app_t *app)
{
    albumscene_t *scene = app->albums;
    float area[4] = {ALBUM_X - 10, ALBUM_TOP, ALBUM_COLS * ALBUM_CARD_W
        + 40, 1060 + app->extra_h - ALBUM_TOP};
    int nb = count_albums(app->lib);
    int i = 0;
    float y = 0;
    char title[32];

    snprintf(title, sizeof(title), "Albums (%d)", nb);
    widget_text(app, title, (float [3]){ALBUM_X + 70, 30, 40}, &sfWhite);
    scroll_frame(&scene->list, area, (nb + ALBUM_COLS - 1) / ALBUM_COLS
        * ALBUM_CARD_H);
    if (app->wg->mode == WG_DRAW)
        scroll_bar_draw(app, &scene->list);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    for (album_t *album = app->lib->albums; album && app->wg->mode !=
            WG_IDLE; album = album->next) {
        y = scroll_y(&scene->list, i / ALBUM_COLS * ALBUM_CARD_H);
        if (scroll_seen(&scene->list, y, ALBUM_CARD_H))
            card(app, album, ALBUM_X + i % ALBUM_COLS * ALBUM_CARD_W, y);
        i++;
    }
    scroll_rows_end(app);
}
