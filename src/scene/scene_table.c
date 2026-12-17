/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** table of the scenes (same principle as st_update in wolf3d)
*/

#include "mp3player.h"

const scene_t scenes[NB_SCENES] = {
    {HOME, &home_init, &home_event, NULL, &home_draw,
        &home_layout, &home_destroy},
    {LIBRARY, &libscene_init, &libscene_event, &libscene_update,
        &libscene_draw, &libscene_layout, &libscene_destroy},
    {EDIT, &edit_init, &edit_event, &edit_update, &edit_draw, &edit_layout,
        &edit_destroy},
    {BATTLE, &battle_init, &battle_event, NULL, &battle_draw,
        &battle_layout, &battle_destroy},
    {RANKING, &ranking_init, &ranking_event, &ranking_update, &ranking_draw,
        &ranking_layout, &ranking_destroy},
    {PLAYLIST, &pledit_init, &pledit_event, &pledit_update, &pledit_draw,
        &pledit_layout, &pledit_destroy},
    {BOARDS, &boards_init, &boards_event, &boards_update, &boards_draw,
        &boards_layout, &boards_destroy},
    {DOWNLOAD, &dlscene_init, &dlscene_event, &dlscene_update, &dlscene_draw,
        &dlscene_layout, &dlscene_destroy},
    {DUPLICATES, &dupscene_init, &dupscene_event, &dupscene_update,
        &dupscene_draw, &dupscene_layout, &dupscene_destroy},
    {SETTINGS, &settings_init, &settings_event, NULL, &settings_draw,
        &settings_layout, &settings_destroy},
    {STATS, &stats_init, &stats_event, &stats_update, &stats_draw, &stats_layout,
        &stats_destroy},
    {TOURNAMENT, &tour_init, &tour_event, &tour_update, &tour_draw,
        &tour_layout, &tour_destroy},
    {NOW_PLAYING, &now_init, &now_event, &now_update, &now_draw,
        &now_layout, &now_destroy},
    {ALBUMS, &albums_init, &albums_event, &albums_update, &albums_draw,
        &albums_layout, &albums_destroy}
};

/*
** Only the resources of the displayed scene are loaded:
** the old scene and its images are freed before the new one is created.
** next_scene is set by scene_open / scene_back (scene_nav.c).
*/
int scene_switch(app_t *app)
{
    if (app->next_scene == app->scene)
        return 0;
    scenes[app->scene].destroy(app);
    image_cache_clear(app);
    picker_close(app);
    memset(&app->search, 0, sizeof(search_t));
    memset(&app->wg->caret, 0, sizeof(caret_t));
    memset(&app->catlist, 0, sizeof(catlist_t));
    app->scene = app->next_scene;
    if (scenes[app->scene].init(app) == 84)
        return 84;
    scenes[app->scene].layout(app);
    if (scenes[app->scene].update)
        scenes[app->scene].update(app);
    return 0;
}
