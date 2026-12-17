/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** main loop running at a fixed tick (from wolf3d's update_events):
** the program sleeps between two ticks instead of looping for nothing
*/

#include "mp3player.h"

static void wait_tick(app_t *app)
{
    long elapsed = sfTime_asMilliseconds(sfClock_getElapsedTime(app->ticks));

    if (elapsed < app->tick_loop)
        sfSleep(sfMilliseconds(app->tick_loop - elapsed));
    sfClock_restart(app->ticks);
}

/*
** the screens where text is typed handle escape and space themselves
*/
static int typing(app_t *app)
{
    scene_id_t scene = app->scene;

    if (app->search.focus || app->catlist.edit
        || app->picker.open == PICK_NUMBER)
        return 1;
    if (scene == RANKING)
        return app->ranking && app->ranking->reset;
    if (scene == LIBRARY)
        return app->libscene && app->libscene->sel.open;
    if (scene == STATS)
        return app->stats && app->stats->focus;
    if (scene == TOURNAMENT)
        return app->tourscene && (app->tourscene->mode == TOUR_CREATE
            || (app->tourscene->mode == TOUR_FORMAT
                && (app->tourscene->fmt_open
                    || app->tourscene->plan_open))
            || app->tourscene->fmt_saving
            || app->tourscene->renaming
            || (app->tourscene->mode == TOUR_VRS
                && app->tourscene->rec_focus)
            || (app->tourscene->mode == TOUR_BEDIT
                && app->tourscene->bedit.col_edit >= 0));
    if (scene == SETTINGS)
        return app->settings && app->settings->wait_key;
    return scene == EDIT || scene == PLAYLIST || scene == BOARDS
        || scene == DOWNLOAD;
}

/*
** the screens with pages or lists over them handle escape themselves
** (the list of the categories too, category_list.c)
*/
static int own_escape(app_t *app)
{
    scene_id_t scene = app->scene;

    if (app->catlist.open || app->catlist.edit)
        return 1;
    if (scene == SETTINGS)
        return app->settings && app->settings->wait_key;
    return scene == EDIT || scene == BOARDS || scene == DOWNLOAD
        || scene == RANKING || scene == LIBRARY || scene == STATS
        || scene == TOURNAMENT || scene == ALBUMS;
}

static void global_event(app_t *app, sfEvent *event)
{
    if (event->type == sfEvtClosed)
        app_quit(app);
    if (event->type == sfEvtResized)
        view_update(app);
    if (event->type != sfEvtKeyPressed)
        return;
    if (event->key.code == sfKeyF11)
        app->toggle_fullscreen = 1;
    if (event->key.code == sfKeyEscape && !own_escape(app))
        scene_back(app);
    if (!typing(app) && !event->key.control)
        shortcut_run(app, event->key.code);
}

static void autosave(app_t *app)
{
    app->save_us += app->delta_us;
    if (app->save_us < AUTOSAVE_US)
        return;
    app->save_us = 0;
    db_save_all(app->lib);
}

static void draw(app_t *app)
{
    sfRenderWindow_clear(app->window, sfBlack);
    app->search.shown = 0;
    app->search.find = 0;
    app->wg->caret.shown = 0;
    scenes[app->scene].draw(app);
    focus_check(app);
    picker_draw(app);
    quit_draw(app);
    sfRenderWindow_display(app->window);
}

/*
** the ranking of the arena is changed by several screens: kept here
*/
static void keep_arena(app_t *app)
{
    if (app->lib->settings.arena_board == app->arena.board)
        return;
    app->lib->settings.arena_board = app->arena.board;
    db_save_settings(app->lib);
}

/*
** the lists that move set the tick back to TICK_SMOOTH (scroll.c)
*/
static void update(app_t *app)
{
    app->delta_us = sfTime_asMicroseconds(sfClock_restart(app->delta));
    app->tick_loop = TICK_MS;
    app->scroll_held = 0;
    player_update(app);
    download_poll(app);
    loudness_poll(app);
    album_fetch_poll(app);
    if (scenes[app->scene].update)
        scenes[app->scene].update(app);
    keep_arena(app);
    autosave(app);
    window_apply_toggle(app);
}

/*
** the release of a held slider is not a click on what is under it
*/
static int released_slider(app_t *app, sfEvent const *event)
{
    return app->scroll_held && event->type == sfEvtMouseButtonReleased
        && event->mouseButton.button == sfMouseLeft;
}

/*
** kept from the events and not asked to the system, which can know of a
** release before its event comes: what was held would be let go, then
** the release would be taken as a click
*/
static void left_button(app_t *app, sfEvent const *event)
{
    if (event->type == sfEvtLostFocus)
        app->left_down = 0;
    if ((event->type == sfEvtMouseButtonPressed
            || event->type == sfEvtMouseButtonReleased)
        && event->mouseButton.button == sfMouseLeft)
        app->left_down = event->type == sfEvtMouseButtonPressed;
}

static void poll_events(app_t *app)
{
    sfEvent event;

    while (sfRenderWindow_pollEvent(app->window, &event)) {
        left_button(app, &event);
        if (key_repeated(app, &event))
            continue;
        if (quit_event(app, &event))
            continue;
        if (event.type == sfEvtMouseButtonPressed
            && event.mouseButton.button == sfMouseLeft)
            app->wg->press = app->mouse;
        arrow_scroll(app, &event);
        if (picker_event(app, &event))
            continue;
        if ((typing(app) && caret_key(app, &event))
            || search_event(app, &event))
            continue;
        if (released_slider(app, &event))
            continue;
        global_event(app, &event);
        scenes[app->scene].event(app, &event);
    }
}

int loop_run(app_t *app)
{
    wait_tick(app);
    view_mouse(app);
    poll_events(app);
    if (signals_pending())
        sfRenderWindow_close(app->window);
    update(app);
    if (scene_switch(app) == 84)
        return 84;
    if (app->relayout) {
        scenes[app->scene].layout(app);
        app->relayout = 0;
    }
    if (sfRenderWindow_isOpen(app->window))
        draw(app);
    return 0;
}
