/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** an album open: its cover, name, artist and length on the left, its
** songs on the right (a click plays the album from it, right click =
** page of the song), "Lire" / "Aléatoire" play the whole album. Once its
** page on YouTube Music was read (album_fetch.c), the songs are in the
** order of its tracks, the tracks missing from the library in gray
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

static void about(app_t *app, album_t const *album)
{
    albumscene_t *scene = app->albums;
    artist_t *artist = artist_by_id(app->lib, album->artist);
    rank_t rank = {scene->view[0], NULL, 0, 0, 0, 0, 0};
    long total = 0;
    char count[64];
    char line[128];

    for (int i = 0; i < scene->nb_view; i++)
        total += scene->view[i]->duration_ms > 0
            ? scene->view[i]->duration_ms : 0;
    album_count_text(album, scene->nb_view, count, sizeof(count));
    if (album->info && album->info->year > 0)
        snprintf(line, sizeof(line), "%d · %s · %ld min", album->info->year,
            count, (total + 30000) / 60000);
    else
        snprintf(line, sizeof(line), "%s · %ld min", count,
            (total + 30000) / 60000);
    widget_image(app, image_get(app, &rank, 0), (float [4]){ALBUM_X, 140,
        440, 440}, 0);
    widget_fit(app, album->list.name, (float [4]){ALBUM_X, 610, 36, 440},
        &sfWhite);
    widget_fit(app, artist ? artist->name : "Artistes variés",
        (float [4]){ALBUM_X, 664, 26, 440}, &gray);
    widget_text(app, line, (float [3]){ALBUM_X, 708, 22}, &gray);
}

static void play_row(app_t *app, album_t const *album, song_t *song)
{
    player_queue(app, album->list.id, "");
    if (song == app->player->song)
        player_toggle(app);
    else
        player_play_song(app, song);
}

/*
** a track the library does not have: its title in gray, nothing to click
*/
static void missing_row(app_t *app, album_track_t const *track, float y)
{
    static const sfColor dim = {130, 130, 130, 255};

    if (app->wg->mode != WG_DRAW)
        return;
    widget_fit(app, track->title, (float [4]){ALBUM_LIST_X + 74, y + 14, 26,
        1830 - ALBUM_LIST_X - 90}, &dim);
}

static void row(app_t *app, album_t const *album, album_row_t const *line,
    float y)
{
    song_t *song = line->song;
    rank_t rank = {song, NULL, 0, 0, 0, 0, 0};
    float rect[4] = {ALBUM_LIST_X, y, 1830 - ALBUM_LIST_X, ALBUM_ROW - 6};
    int over = 0;

    if (!song) {
        missing_row(app, line->track, y);
        return;
    }
    over = mouse_in_rect(app, rect);
    if (app->wg->mode == WG_CLICK && over) {
        play_row(app, album, song);
        app->wg->mode = WG_IDLE;
        return;
    }
    if (app->wg->mode != WG_DRAW)
        return;
    if (over) {
        app->albums->hover = rank;
        widget_box(app, rect, 1);
    }
    widget_image(app, image_get(app, &rank, 1), (float [4]){ALBUM_LIST_X
        + 8, y + 4, 50, 50}, 0);
    widget_song(app, song, (float [4]){ALBUM_LIST_X + 74, y + 2, rect[2]
        - 90, ALBUM_ROW - 10}, song == app->player->song ? &sfYellow
        : &sfWhite);
}

static void songs(app_t *app, album_t const *album)
{
    albumscene_t *scene = app->albums;
    float area[4] = {ALBUM_LIST_X - 10, 140, 1840 - ALBUM_LIST_X,
        1060 + app->extra_h - 140};
    float y = 0;

    scroll_frame(&scene->list, area, scene->nb_rows * ALBUM_ROW);
    if (app->wg->mode == WG_DRAW)
        scroll_bar_draw(app, &scene->list);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    for (int i = 0; i < scene->nb_rows && app->wg->mode != WG_IDLE; i++) {
        y = scroll_y(&scene->list, i * ALBUM_ROW);
        if (scroll_seen(&scene->list, y, ALBUM_ROW))
            row(app, album, &scene->rows[i], y);
    }
    scroll_rows_end(app);
}

void album_page(app_t *app)
{
    album_t *album = album_by_id(app->lib, app->album_open);

    if (!album || app->albums->nb_view == 0) {
        album_show(app, 0);
        return;
    }
    if (app->wg->mode == WG_DRAW)
        about(app, album);
    if (widget_icon_button(app, (float [4]){ALBUM_X, 760, 190, 56},
            ICON_PLAY, "Lire"))
        player_start(app, album->list.id, "", 0);
    if (app->wg->mode != WG_IDLE && widget_icon_button(app,
            (float [4]){ALBUM_X + 210, 760, 230, 56}, ICON_SHUFFLE,
            "Aléatoire"))
        player_start(app, album->list.id, "", 1);
    if (app->wg->mode != WG_IDLE)
        songs(app, album);
}
