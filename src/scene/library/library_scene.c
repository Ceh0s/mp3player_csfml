/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** library screen: list of the songs and the player bar
*/

#include "mp3player.h"

enum lib_ids {
    LIB_CLOSE,
    LIB_BACK,
    LIB_PLAY,
    LIB_PAUSE,
    LIB_PREV,
    LIB_NEXT
};

static const ui_def_t lib_ui[] = {
    {LIB_CLOSE, ANCHOR_TOP,
        {24, 16, 64, 64, ICON_X(ICON_POWER, 0), ICON_Y(ICON_POWER, 0),
            ATLAS_CELL, ATLAS_CELL}},
    {LIB_BACK, ANCHOR_TOP,
        {104, 16, 64, 64, ICON_X(ICON_BACK, 0), ICON_Y(ICON_BACK, 0),
            ATLAS_CELL, ATLAS_CELL}},
    {LIB_PLAY, ANCHOR_BOTTOM,
        {912, 966, 96, 96, ICON_X(ICON_PLAY, 1), ICON_Y(ICON_PLAY, 1),
            ATLAS_CELL, ATLAS_CELL}},
    {LIB_PAUSE, ANCHOR_BOTTOM,
        {912, 966, 96, 96, ICON_X(ICON_PAUSE, 1), ICON_Y(ICON_PAUSE, 1),
            ATLAS_CELL, ATLAS_CELL}},
    {LIB_PREV, ANCHOR_BOTTOM,
        {794, 978, 72, 72, ICON_X(ICON_PREV, 0), ICON_Y(ICON_PREV, 0),
            ATLAS_CELL, ATLAS_CELL}},
    {LIB_NEXT, ANCHOR_BOTTOM,
        {1054, 978, 72, 72, ICON_X(ICON_NEXT, 0), ICON_Y(ICON_NEXT, 0),
            ATLAS_CELL, ATLAS_CELL}}
};

int libscene_init(app_t *app)
{
    float panel[4] = {PANEL_X, 110, PANEL_W, PANEL_H};
    sfColor white = {10, 6, 24, 120};

    app->libscene = calloc(1, sizeof(libscene_t));
    if (!app->libscene)
        return 84;
    app->libscene->playlist_id = app->library_tab;
    app->libscene->drag_row = -1;
    app->libscene->sel.last = -1;
    library_restore_search(app);
    app->libscene->bg = background_create(BG_BLUR_PATH,
        &app->libscene->bg_texture);
    app->libscene->ui = ui_create(app->atlas, lib_ui, 6);
    app->libscene->panel = rect_create(panel, &white);
    if (!app->libscene->bg || !app->libscene->ui || !app->libscene->panel
        || list_create(app) == 84 || bar_create(app) == 84)
        return 84;
    library_restore_scroll(app);
    return 0;
}

/*
** in the selection mode, a click on a song checks it instead of
** playing it
*/
static void click(app_t *app)
{
    int id = ui_hit(app, app->libscene->ui);
    int row = app->libscene->selecting ? select_row(app) : list_click(app);

    if (id == LIB_CLOSE)
        app_quit(app);
    if (id == LIB_BACK)
        scene_back(app);
    if (id == LIB_PLAY || id == LIB_PAUSE)
        player_toggle(app);
    if (id == LIB_PREV || id == LIB_NEXT)
        player_skip(app, id == LIB_PREV ? -1 : 1);
    if (row == -1 || id != -1)
        return;
    if (app->libscene->selecting)
        select_click(app, row);
    else
        list_play(app, row);
}

/*
** on the tab of a playlist, its ranking (also the one of the battles)
*/
static void open_board(app_t *app)
{
    int id = app->libscene->playlist_id;

    if (id != 0 && board_by_id(app->lib, -id))
        app->arena.board = -id;
}

/*
** shortcuts (icons) to the download, statistics, battle and rankings
** screens (those two on the playlist of the tab); a playlist linked to an
** address can be downloaded again (its address is shown over the icon);
** "Albums" opens the albums found in the tags, all of them
*/
static void shortcuts(app_t *app)
{
    float sync[4] = {1505, 20, 56, 56};
    source_t *src = source_get(app->lib, app->libscene->playlist_id);

    if (widget_icon_button(app, (float [4]){810, 20, 220, 56}, ICON_ALBUM,
            "Albums")) {
        app->album_open = 0;
        scene_open(app, ALBUMS);
    }
    if (src && widget_icon_tip(app, sync, ICON_SYNC, src->url)) {
        app->sync_playlist = src->playlist_id;
        scene_open(app, DOWNLOAD);
    }
    if (widget_icon_tip(app, (float [4]){1573, 20, 56, 56}, ICON_DOWNLOAD,
            "Télécharger"))
        scene_open(app, DOWNLOAD);
    if (widget_icon_tip(app, (float [4]){1673, 20, 56, 56}, ICON_CHART,
            "Statistiques")) {
        app->stats_opt.playlist_id = app->libscene->playlist_id;
        scene_open(app, STATS);
    }
    if (widget_icon_tip(app, (float [4]){1741, 20, 56, 56}, ICON_SWORDS,
            "Battle"))
        scene_open(app, BATTLE);
    if (widget_icon_tip(app, (float [4]){1809, 20, 56, 56}, ICON_TROPHY,
            "Classements")) {
        open_board(app);
        scene_open(app, RANKING);
    }
}

/*
** the buttons around the list (drawn, or tested for a click); the
** search filters the list in both modes
*/
static void widgets(app_t *app)
{
    float search[4] = {1350, SORT_Y, 480, 52};

    library_likes(app);
    list_likes(app);
    if (app->wg->mode == WG_DRAW)
        bar_cover(app);
    shortcuts(app);
    library_play_modes(app);
    library_select_toggle(app);
    library_tabs(app);
    if (app->libscene->selecting) {
        search[0] = 1000;
        search[2] = 560;
        library_select_bar(app);
    } else
        library_sort_bar(app);
    if (!app->libscene->sel.open)
        search_field(app, search);
}

static void right_click(app_t *app)
{
    int row = list_click(app);

    if (bar_hit(app) && !app->libscene->sel.open) {
        bar_open_song(app);
        return;
    }
    if (row == -1 || app->libscene->sel.open)
        return;
    app->edit_song = app->libscene->view[row];
    scene_open(app, EDIT);
}

/*
** the release of a dragged song is not a click; the actions window
** takes the clicks while it is open; a click on the bar out of its
** buttons opens "En écoute"
*/
static void left_release(app_t *app)
{
    int seek = 0;

    if (app->libscene->sel.open) {
        app->wg->mode = WG_CLICK;
        library_actions(app);
        app->wg->mode = WG_DRAW;
        return;
    }
    if (drag_release(app))
        return;
    seek = bar_seek(app);
    if (!seek)
        click(app);
    app->wg->mode = WG_CLICK;
    widgets(app);
    if (app->wg->mode == WG_CLICK && !seek && bar_hit(app)
        && ui_hit(app, app->libscene->ui) == -1)
        scene_open(app, NOW_PLAYING);
    app->wg->mode = WG_DRAW;
}

/*
** escape closes the list of the sort criteria or the actions window,
** then leaves the selection mode
*/
static void key(app_t *app, sfEvent const *event)
{
    libscene_t *scene = app->libscene;

    if (event->type == sfEvtTextEntered && scene->sel.open)
        library_actions_key(app, event->text.unicode);
    if (event->type != sfEvtKeyPressed || event->key.code != sfKeyEscape)
        return;
    if (scene->sort_open || scene->sel.open) {
        scene->sort_open = 0;
        scene->sel.open = 0;
        return;
    }
    if (scene->selecting) {
        scene->selecting = 0;
        select_all(app, 0);
        return;
    }
    scene_back(app);
}

void libscene_event(app_t *app, sfEvent *event)
{
    key(app, event);
    if (event->type == sfEvtMouseWheelScrolled) {
        list_scroll(app, 0);
        scroll_wheel(app, &app->libscene->list,
            event->mouseWheelScroll.delta, LIST_STEP);
    }
    if (event->type == sfEvtMouseButtonPressed
        && event->mouseButton.button == sfMouseLeft
        && !app->libscene->selecting)
        drag_press(app);
    if (event->type == sfEvtMouseButtonReleased
        && event->mouseButton.button == sfMouseRight)
        right_click(app);
    if (event->type == sfEvtMouseButtonReleased
        && event->mouseButton.button == sfMouseLeft)
        left_release(app);
}

void libscene_update(app_t *app)
{
    int playing = app->player->music
        && sfMusic_getStatus(app->player->music) == sfPlaying;

    ui_show(app->libscene->ui, LIB_PLAY, !playing);
    ui_show(app->libscene->ui, LIB_PAUSE, playing);
    if (app->search.changed) {
        app->search.changed = 0;
        list_create(app);
    }
    drag_update(app);
    list_scroll_update(app);
    bar_update(app);
}

static void draw_rows(app_t *app)
{
    float area[4];

    list_area(app->libscene, area);
    clip_begin(app, area);
    list_draw(app);
    library_select_boxes(app);
    list_values(app);
    drag_draw(app);
    clip_end(app);
    scroll_bar_draw(app, &app->libscene->list);
}

void libscene_draw(app_t *app)
{
    background_draw(app, app->libscene->bg);
    sfRenderWindow_drawRectangleShape(app->window, app->libscene->panel,
        NULL);
    app->wg->mode = WG_DRAW;
    draw_rows(app);
    bar_draw(app);
    ui_draw(app, app->libscene->ui);
    widgets(app);
    if (app->libscene->sel.open)
        library_actions(app);
    widget_tip_draw(app);
}
