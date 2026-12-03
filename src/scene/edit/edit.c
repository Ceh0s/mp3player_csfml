/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** edit screen of a song (title, artists, merge), opened with a right
** click in the library; a song chosen on an artist page is loaded here
** (edit_load, see edit_trail.c)
*/

#include "mp3player.h"
#include <stddef.h>

static void load_role(app_t *app, edit_t *edit, role_t role)
{
    artist_t *artist = NULL;
    artist_role_t *slot = NULL;

    for (link_t *link = app->lib->links; link; link = link->next) {
        if (link->song_id != edit->song->id || link->role != role
            || edit->nb_artists >= EDIT_ARTISTS)
            continue;
        artist = artist_by_id(app->lib, link->artist_id);
        if (!artist)
            continue;
        slot = &edit->artists[edit->nb_artists];
        snprintf(slot->name, NAME_LEN, "%s", artist->name);
        slot->role = role;
        edit->nb_artists++;
    }
}

/*
** everything edited is read again for song (NULL for an artist page
** alone); the background, the panel and the way back (trail, the last
** fields of edit_t) stay
*/
void edit_load(app_t *app, song_t *song)
{
    edit_t *edit = app->edit;
    sfTexture *texture = edit->bg_texture;
    sfSprite *bg = edit->bg;
    sfRectangleShape *panel = edit->panel;

    memset(edit, 0, offsetof(edit_t, trail));
    edit->bg_texture = texture;
    edit->bg = bg;
    edit->panel = panel;
    edit->song = song;
    if (!song) {
        edit->mode = EDIT_ARTIST;
        return;
    }
    snprintf(edit->title, NAME_LEN, "%s", song_title(song));
    for (int role = 0; role < NB_ROLES; role++)
        load_role(app, edit, role);
    edit_summary_read(app);
}

int edit_init(app_t *app)
{
    float panel[4] = {87, 110, 1745, PANEL_H};
    sfColor dark = {0, 0, 0, 140};

    app->edit = calloc(1, sizeof(edit_t));
    if (!app->edit || (!app->edit_song && !app->edit_artist))
        return 84;
    app->edit->bg = background_create(BG_BLUR_PATH, &app->edit->bg_texture);
    app->edit->panel = rect_create(panel, &dark);
    if (!app->edit->bg || !app->edit->panel)
        return 84;
    edit_load(app, app->edit_song);
    if (!app->edit->song) {
        app->edit->artist = app->edit_artist;
        app->edit_artist = NULL;
    }
    return 0;
}

/*
** the window of the stats, or of the description of one of them, over
** the page
*/
static void overlays(app_t *app)
{
    statpanel_t *panel = &app->edit->stats;
    rank_t subject = panel->subject;

    if (app->catlist.edit) {
        if (catdesc_view(app) == 3)
            stat_panel_open(app, panel, &subject);
    } else
        stat_panel(app, &app->edit->stats);
}

/*
** a window over the page takes the clicks first and is drawn last
*/
static void build(app_t *app)
{
    void (*const screens[6])(app_t *) = {&edit_main, &edit_search,
        &edit_confirm, &edit_artist, &edit_titles, &edit_notes};

    if (app->wg->mode == WG_CLICK
        && (app->catlist.edit || app->edit->stats.open)) {
        overlays(app);
        return;
    }
    screens[app->edit->mode](app);
    if (app->wg->mode == WG_DRAW)
        overlays(app);
}

/*
** while the stats are shown, Escape closes them and a right click opens
** the description of a stat; returns 1 if the event is taken
*/
static int panel_event(app_t *app, sfEvent *event)
{
    statpanel_t *panel = &app->edit->stats;

    if (catlist_event(app, event))
        return 1;
    if (!panel->open || (event->type == sfEvtMouseButtonReleased
        && event->mouseButton.button == sfMouseLeft))
        return 0;
    if (event->type == sfEvtKeyPressed && event->key.code == sfKeyEscape)
        panel->open = 0;
    if (event->type == sfEvtMouseButtonPressed
        && event->mouseButton.button == sfMouseRight)
        stat_panel_right(app, panel);
    return 1;
}

static void handle_event(app_t *app, sfEvent *event)
{
    edit_t *edit = app->edit;

    if (panel_event(app, event))
        return;
    if (event->type == sfEvtTextEntered)
        edit_text_entered(app, event->text.unicode);
    if (event->type == sfEvtKeyPressed && event->key.code == sfKeyEscape) {
        if (edit->mode == EDIT_MAIN || !edit->song) {
            edit_leave(app);
            return;
        }
        if (edit->mode == EDIT_NOTES)
            edit->focus = FOCUS_TITLE;
        edit->mode = edit->mode == EDIT_CONFIRM ? EDIT_SEARCH : EDIT_MAIN;
    }
    if (event->type == sfEvtMouseWheelScrolled && edit->mode == EDIT_NOTES)
        edit_notes_scroll(app, event->mouseWheelScroll.delta);
    if (event->type == sfEvtMouseWheelScrolled && edit->mode == EDIT_MAIN
        && mouse_in_rect(app, edit->summary.area))
        scroll_wheel(app, &edit->summary,
            event->mouseWheelScroll.delta, 36);
    if (event->type == sfEvtMouseWheelScrolled && edit->mode == EDIT_ARTIST)
        scroll_wheel(app, &edit->titles,
            event->mouseWheelScroll.delta, 40);
    if (event->type != sfEvtMouseButtonReleased
        || event->mouseButton.button != sfMouseLeft)
        return;
    app->wg->mode = WG_CLICK;
    build(app);
    app->wg->mode = WG_DRAW;
}

/*
** leaving the page (edit_leave) is done once the event is handled
*/
void edit_event(app_t *app, sfEvent *event)
{
    handle_event(app, event);
    edit_leave_now(app);
}

/*
** lists that scroll: the block under the artists, the page "Découverte",
** the songs of the artist page
*/
void edit_update(app_t *app)
{
    edit_leave_now(app);
    if (app->edit->stats.open || app->catlist.edit)
        return;
    if (app->edit->mode == EDIT_NOTES)
        edit_notes_update(app);
    if (app->edit->mode == EDIT_MAIN) {
        scroll_grab(app, &app->edit->summary);
        scroll_update(app, &app->edit->summary);
    }
    if (app->edit->mode != EDIT_ARTIST)
        return;
    scroll_grab(app, &app->edit->titles);
    scroll_update(app, &app->edit->titles);
}

void edit_draw(app_t *app)
{
    background_draw(app, app->edit->bg);
    sfRenderWindow_drawRectangleShape(app->window, app->edit->panel, NULL);
    app->wg->mode = WG_DRAW;
    build(app);
    widget_tip_draw(app);
}

void edit_layout(app_t *app)
{
    sfVector2f size = {1745, PANEL_H + app->extra_h};

    background_layout(app, app->edit->bg);
    sfRectangleShape_setSize(app->edit->panel, size);
}

void edit_destroy(app_t *app)
{
    if (!app->edit)
        return;
    if (app->edit->bg)
        sfSprite_destroy(app->edit->bg);
    if (app->edit->bg_texture)
        sfTexture_destroy(app->edit->bg_texture);
    if (app->edit->panel)
        sfRectangleShape_destroy(app->edit->panel);
    free(app->edit);
    app->edit = NULL;
}
