/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** "En écoute" (shortcut Q, from every screen where nothing is typed):
** the song playing in big on the left, the queue on the right (a click
** plays a song of it), the controls of the player at the bottom; a right
** click on a song opens its page
*/

#include "mp3player.h"

#define NOW_ROW 64
#define NOW_TOP 200

static const sfColor gray = {180, 180, 180, 255};
static const sfColor full = {255, 200, 0, 255};
static const sfColor empty = {110, 110, 110, 255};

int now_init(app_t *app)
{
    float panel[4] = {0, 926, VIEW_W, 154};
    sfColor bar = {40, 40, 40, 235};

    app->now = calloc(1, sizeof(nowscene_t));
    if (!app->now)
        return 84;
    app->now->bg = background_create(BG_BLUR_PATH, &app->now->bg_texture);
    app->now->bar = rect_create(panel, &bar);
    if (!app->now->bg || !app->now->bar)
        return 84;
    app->now->jumped = 0;
    return 0;
}

/*
** the song playing, its cover in big, its title and its artists
*/
static void current(app_t *app)
{
    rank_t rank = {app->player->song, NULL, 0, 0, 0, 0, 0};

    if (!rank.song) {
        widget_text(app, "Aucune lecture", (float [3]){130, 400, 36},
            &gray);
        return;
    }
    if (mouse_in_rect(app, (float [4]){130, 140, 640, 730}))
        app->now->hover = rank;
    widget_image(app, image_get(app, &rank, 0), (float [4]){130, 140, 600,
        600}, 0);
    widget_fit(app, song_title(rank.song), (float [4]){130, 770, 38, 640},
        &sfWhite);
    widget_fit(app, rank.song->artists ? rank.song->artists : "",
        (float [4]){130, 826, 26, 640}, &gray);
}

static void queue_row(app_t *app, int i, float y)
{
    player_t *player = app->player;
    rank_t rank = {player->queue[i], NULL, 0, 0, 0, 0, 0};
    float row[4] = {820, y, 960, NOW_ROW - 6};

    if (app->wg->mode == WG_CLICK && mouse_in_rect(app, row)) {
        player_play(app, i);
        app->wg->mode = WG_IDLE;
        return;
    }
    if (app->wg->mode != WG_DRAW)
        return;
    if (mouse_in_rect(app, row))
        app->now->hover = rank;
    if (i == player->index)
        widget_box(app, row, 1);
    widget_image(app, image_get(app, &rank, 1), (float [4]){828, y + 4, 50,
        50}, 0);
    widget_song(app, player->queue[i], (float [4]){894, y + 2, 870,
        NOW_ROW - 10}, i == player->index ? &sfWhite : &gray);
}

static void queue(app_t *app)
{
    nowscene_t *scene = app->now;
    player_t *player = app->player;
    float area[4] = {810, NOW_TOP, 990, 900 + app->extra_h - NOW_TOP};
    float y = 0;

    widget_text(app, "File de lecture", (float [3]){820, 140, 28},
        &sfWhite);
    scroll_frame(&scene->list, area, player->nb * NOW_ROW);
    if (app->wg->mode == WG_DRAW)
        scroll_bar_draw(app, &scene->list);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    for (int i = 0; i < player->nb; i++) {
        y = scroll_y(&scene->list, i * NOW_ROW);
        if (scroll_seen(&scene->list, y, NOW_ROW))
            queue_row(app, i, y);
        if (app->wg->mode == WG_IDLE)
            break;
    }
    scroll_rows_end(app);
}

/*
** progress (a click moves in the song), time, previous / play / next
*/
static void controls(app_t *app)
{
    sfMusic *music = app->player->music;
    float y = app->extra_h;
    float bar[4] = {460, 944 + y, 1000, 6};
    float seek[4] = {460, 930 + y, 1000, 34};
    long now = music ? sfTime_asMilliseconds(sfMusic_getPlayingOffset(music))
        : 0;
    long total = music ? sfTime_asMilliseconds(sfMusic_getDuration(music)) : 0;
    char times[2][16];
    char label[40];
    int playing = music && sfMusic_getStatus(music) == sfPlaying;

    if (music && app->wg->mode == WG_CLICK && mouse_in_rect(app, seek)) {
        sfMusic_setPlayingOffset(music, sfMilliseconds(total
            * (app->mouse.x - seek[0]) / seek[2]));
        app->wg->mode = WG_IDLE;
        return;
    }
    widget_rect(app, bar, &empty);
    if (total > 0)
        widget_rect(app, (float [4]){bar[0], bar[1], bar[2] * now / total,
            bar[3]}, &full);
    format_time(times[0], sizeof(times[0]), now);
    format_time(times[1], sizeof(times[1]), total);
    snprintf(label, sizeof(label), "%s / %s", times[0], times[1]);
    widget_text(app, label, (float [3]){1480, 932 + y, 22}, &sfWhite);
    if (widget_icon(app, (float [4]){794, 978 + y, 72, 72}, ICON_PREV,
            ICON_OUTLINE))
        player_skip(app, -1);
    if (widget_icon(app, (float [4]){912, 966 + y, 96, 96},
            playing ? ICON_PAUSE : ICON_PLAY, ICON_FILLED))
        player_toggle(app);
    if (widget_icon(app, (float [4]){1054, 978 + y, 72, 72}, ICON_NEXT,
            ICON_OUTLINE))
        player_skip(app, 1);
    library_play_modes(app);
}

static void view(app_t *app)
{
    if (app->wg->mode == WG_DRAW)
        current(app);
    queue(app);
    if (app->wg->mode == WG_IDLE)
        return;
    controls(app);
    if (app->wg->mode != WG_IDLE && widget_back(app))
        scene_back(app);
}

void now_event(app_t *app, sfEvent *event)
{
    if (event->type == sfEvtMouseWheelScrolled)
        scroll_wheel(app, &app->now->list, event->mouseWheelScroll.delta,
            NOW_ROW);
    if (event->type == sfEvtMouseButtonReleased
        && event->mouseButton.button == sfMouseRight
        && (app->now->hover.song || app->now->hover.artist)) {
        app->now_scroll = app->now->list.to;
        app->now_kept = 1;
        page_open(app, &app->now->hover);
        return;
    }
    if (event->type != sfEvtMouseButtonReleased
        || event->mouseButton.button != sfMouseLeft)
        return;
    app->wg->mode = WG_CLICK;
    view(app);
    app->wg->mode = WG_DRAW;
}

/*
** the song playing is shown in the queue when the screen opens, except
** back from a page opened from it: the queue where it was left
*/
void now_update(app_t *app)
{
    nowscene_t *scene = app->now;

    if (!scene->jumped && app->now_kept) {
        scroll_jump(&scene->list, app->now_scroll);
        app->now_kept = 0;
        scene->jumped = 1;
    }
    if (!scene->jumped && app->player->index >= 0) {
        scroll_jump(&scene->list, (app->player->index - 2) * NOW_ROW);
        scene->jumped = 1;
    }
    scroll_grab(app, &scene->list);
    scroll_update(app, &scene->list);
}

void now_draw(app_t *app)
{
    background_draw(app, app->now->bg);
    sfRenderWindow_drawRectangleShape(app->window, app->now->bar, NULL);
    app->wg->mode = WG_DRAW;
    memset(&app->now->hover, 0, sizeof(rank_t));
    view(app);
    widget_tip_draw(app);
}

/*
** the bar at the bottom takes the whole width of the view
*/
void now_layout(app_t *app)
{
    background_layout(app, app->now->bg);
    sfRectangleShape_setPosition(app->now->bar,
        (sfVector2f){app->view_rect.left, 926 + app->extra_h});
    sfRectangleShape_setSize(app->now->bar,
        (sfVector2f){app->view_rect.width, 154});
}

void now_destroy(app_t *app)
{
    if (!app->now)
        return;
    if (app->now->bg)
        sfSprite_destroy(app->now->bg);
    if (app->now->bg_texture)
        sfTexture_destroy(app->now->bg_texture);
    if (app->now->bar)
        sfRectangleShape_destroy(app->now->bar);
    free(app->now);
    app->now = NULL;
}
