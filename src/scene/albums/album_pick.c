/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** window over an open album (pencil of a track): the present songs, the
** ones whose title is the track's first, then the ones that contain it,
** then the others by title; the search field filters them. A click gives
** the song to the track (album_links.c), "Automatique" takes the link
** away; escape, the cross or a click outside close it
*/

#include "mp3player.h"
#include <strings.h>

#define PICK_X 400
#define PICK_W 1120
#define PICK_LIST_Y 280

/*
** a present song and how close its title is to the track (0 = same)
*/
typedef struct pick_cand_s {
    song_t *song;
    int rank;
} pick_cand_t;

static int compare_cands(void const *a, void const *b)
{
    pick_cand_t const *first = a;
    pick_cand_t const *second = b;

    if (first->rank != second->rank)
        return first->rank - second->rank;
    return strcasecmp(song_title(first->song), song_title(second->song));
}

static int closeness(song_t *song, album_track_t const *track)
{
    char core[NAME_LEN];
    char prefix[NAME_LEN];

    dup_core(song_title(song), core, prefix);
    if (track->core[0] != '\0' && strcmp(core, track->core) == 0)
        return 0;
    return str_contains(song_title(song), track->title) ? 1 : 2;
}

static void make_cands(app_t *app, album_track_t const *track)
{
    albumscene_t *scene = app->albums;
    library_t *lib = app->lib;
    pick_cand_t *all = malloc(sizeof(pick_cand_t) * (lib->nb + 1));

    scene->cands = malloc(sizeof(song_t *) * (lib->nb + 1));
    scene->nb_cands = 0;
    if (!all || !scene->cands) {
        free(all);
        return;
    }
    for (int i = 0; i < lib->nb; i++) {
        all[i].song = lib->present[i];
        all[i].rank = closeness(lib->present[i], track);
    }
    qsort(all, lib->nb, sizeof(pick_cand_t), &compare_cands);
    for (int i = 0; i < lib->nb; i++)
        scene->cands[i] = all[i].song;
    scene->nb_cands = lib->nb;
    free(all);
}

static void pick_close(app_t *app)
{
    albumscene_t *scene = app->albums;

    free(scene->cands);
    scene->cands = NULL;
    scene->nb_cands = 0;
    scene->pick = -1;
    app->search.text[0] = '\0';
    app->search.focus = 0;
}

void album_pick_open(app_t *app, int row)
{
    albumscene_t *scene = app->albums;

    pick_close(app);
    if (row < 0 || row >= scene->nb_rows || !scene->rows[row].track)
        return;
    scene->pick = row;
    scroll_jump(&scene->pick_list, 0);
    make_cands(app, scene->rows[row].track);
}

/*
** the link changed: saved, the albums made again, the window closed
** (the album open keeps its place in the list)
*/
static void changed(app_t *app)
{
    db_save_album_links(app->lib);
    albums_build(app->lib);
    pick_close(app);
    album_rows(app);
}

static void choose(app_t *app, album_t const *album, song_t *song)
{
    album_track_t const *track = app->albums->rows[app->albums->pick].track;

    if (song && album_link_set(app->lib, album, track, song->id) == 84)
        return;
    if (!song)
        album_link_remove(app->lib, album, track);
    changed(app);
}

static void cand_row(app_t *app, album_t const *album, song_t *song,
    float y)
{
    rank_t rank = {song, NULL, 0, 0, 0, 0, 0};
    float rect[4] = {PICK_X + 20, y, PICK_W - 60, ALBUM_ROW - 6};
    song_t *now = app->albums->rows[app->albums->pick].song;

    if (app->wg->mode == WG_CLICK && mouse_in_rect(app, rect)) {
        app->wg->mode = WG_IDLE;
        choose(app, album, song);
        return;
    }
    if (app->wg->mode != WG_DRAW)
        return;
    if (mouse_in_rect(app, rect))
        widget_box(app, rect, 1);
    widget_image(app, image_get(app, &rank, 1), (float [4]){rect[0] + 8,
        y + 4, 50, 50}, 0);
    widget_song(app, song, (float [4]){rect[0] + 74, y + 2, rect[2] - 90,
        ALBUM_ROW - 10}, song == now ? &sfYellow : &sfWhite);
}

static void cands(app_t *app, album_t const *album)
{
    albumscene_t *scene = app->albums;
    float area[4] = {PICK_X + 10, PICK_LIST_Y, PICK_W - 20,
        1000 + app->extra_h - PICK_LIST_Y};
    int nb = 0;
    float y = 0;

    for (int i = 0; i < scene->nb_cands; i++)
        nb += search_song(app, scene->cands[i]);
    scroll_frame(&scene->pick_list, area, nb * ALBUM_ROW);
    if (app->wg->mode == WG_DRAW)
        scroll_bar_draw(app, &scene->pick_list);
    if (!scroll_rows_begin(app, &scene->pick_list))
        return;
    nb = 0;
    for (int i = 0; i < scene->nb_cands && app->wg->mode != WG_IDLE; i++) {
        if (!search_song(app, scene->cands[i]))
            continue;
        y = scroll_y(&scene->pick_list, nb * ALBUM_ROW);
        nb++;
        if (scroll_seen(&scene->pick_list, y, ALBUM_ROW))
            cand_row(app, album, scene->cands[i], y);
    }
    scroll_rows_end(app);
}

static void frame(app_t *app, album_track_t const *track)
{
    sfFloatRect view = app->view_rect;
    float all[4] = {view.left, view.top, view.width, view.height};
    sfColor shade = {0, 0, 0, 170};
    sfColor back = {30, 30, 30, 245};

    widget_rect(app, all, &shade);
    widget_rect(app, (float [4]){PICK_X, 120, PICK_W, 900 + app->extra_h},
        &back);
    widget_fit(app, track->title, (float [4]){PICK_X + 30, 140, 32,
        PICK_W - 60}, &sfWhite);
}

void album_pick(app_t *app)
{
    albumscene_t *scene = app->albums;
    album_t *album = album_by_id(app->lib, app->album_open);
    album_track_t const *track = NULL;
    float box[4] = {PICK_X, 120, PICK_W, 900 + app->extra_h};

    if (!album || scene->pick < 0 || scene->pick >= scene->nb_rows)
        return;
    if (app->search.changed) {
        app->search.changed = 0;
        scroll_jump(&scene->pick_list, 0);
    }
    track = scene->rows[scene->pick].track;
    if (app->wg->mode == WG_DRAW)
        frame(app, track);
    search_field(app, (float [4]){PICK_X + 30, 200, 560, 52});
    if (album_link_find(app->lib, album, track) && widget_icon_button(app,
            (float [4]){PICK_X + 620, 200, 260, 52}, ICON_UNDO,
            "Automatique")) {
        choose(app, album, NULL);
        return;
    }
    if (app->wg->mode != WG_IDLE && widget_icon_tip(app, (float [4]){PICK_X
            + PICK_W + 10, 120, 56, 56}, ICON_CLOSE, "Fermer")) {
        pick_close(app);
        return;
    }
    if (app->wg->mode != WG_IDLE)
        cands(app, album);
    if (app->wg->mode == WG_CLICK && !mouse_in_rect(app, box)) {
        app->wg->mode = WG_IDLE;
        pick_close(app);
    }
}

/*
** returns 1 if the event is used by the window
*/
int album_pick_event(app_t *app, sfEvent const *event)
{
    albumscene_t *scene = app->albums;

    if (scene->pick < 0)
        return 0;
    if (event->type == sfEvtMouseWheelScrolled) {
        scroll_wheel(app, &scene->pick_list, event->mouseWheelScroll.delta,
            ALBUM_ROW);
        return 1;
    }
    if (event->type == sfEvtKeyPressed && event->key.code == sfKeyEscape) {
        pick_close(app);
        return 1;
    }
    if (event->type == sfEvtMouseButtonReleased
        && event->mouseButton.button == sfMouseRight)
        return 1;
    return 0;
}
