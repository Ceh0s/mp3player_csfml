/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** home screen: a big play button to open the library, and the menu
** of the other screens
*/

#include "mp3player.h"

#define HOME_X 90
#define HOME_W 240
#define HOME_STEP 250

enum home_ids {
    HOME_PLAY,
    HOME_CLOSE
};

static const ui_def_t home_ui[] = {
    {HOME_PLAY, ANCHOR_CENTER,
        {806, 386, 307, 307, ICON_X(ICON_PLAY, 1), ICON_Y(ICON_PLAY, 1),
            ATLAS_CELL, ATLAS_CELL}},
    {HOME_CLOSE, ANCHOR_TOP,
        {24, 16, 64, 64, ICON_X(ICON_POWER, 0), ICON_Y(ICON_POWER, 0),
            ATLAS_CELL, ATLAS_CELL}}
};

int home_init(app_t *app)
{
    app->home = calloc(1, sizeof(home_t));
    if (!app->home)
        return 84;
    app->home->bg = background_create(BG_PATH, &app->home->bg_texture);
    app->home->ui = ui_create(app->atlas, home_ui, 2);
    if (!app->home->bg || !app->home->ui)
        return 84;
    return 0;
}

/*
** drawn with the widgets, under the play button (centered anchor), one
** button every HOME_STEP pixels
*/
static void menu_left(app_t *app, float y)
{
    if (widget_icon_button(app, (float [4]){HOME_X, y, HOME_W, 64},
            ICON_NOTE, "Bibliothèque"))
        scene_open(app, LIBRARY);
    if (widget_icon_button(app, (float [4]){HOME_X + HOME_STEP, y, HOME_W,
            64}, ICON_SWORDS, "Battle"))
        scene_open(app, BATTLE);
    if (widget_icon_button(app, (float [4]){HOME_X + 2 * HOME_STEP, y,
            HOME_W, 64}, ICON_BRACKET, "Tournois"))
        scene_open(app, TOURNAMENT);
    if (widget_icon_button(app, (float [4]){HOME_X + 3 * HOME_STEP, y,
            HOME_W, 64}, ICON_TROPHY, "Classements"))
        scene_open(app, RANKING);
}

static void menu(app_t *app)
{
    float y = 740 + app->extra_h / 2;

    menu_left(app, y);
    if (widget_icon_button(app, (float [4]){HOME_X + 4 * HOME_STEP, y,
            HOME_W, 64}, ICON_CHART, "Statistiques"))
        scene_open(app, STATS);
    if (widget_icon_button(app, (float [4]){HOME_X + 5 * HOME_STEP, y,
            HOME_W, 64}, ICON_COPY, "Doublons")) {
        app->dup_since = 0;
        scene_open(app, DUPLICATES);
    }
    if (widget_icon_button(app, (float [4]){HOME_X + 6 * HOME_STEP, y,
            HOME_W, 64}, ICON_GEAR, "Paramètres"))
        scene_open(app, SETTINGS);
}

void home_event(app_t *app, sfEvent *event)
{
    int id = -1;

    if (event->type != sfEvtMouseButtonReleased
        || event->mouseButton.button != sfMouseLeft)
        return;
    id = ui_hit(app, app->home->ui);
    if (id == HOME_PLAY)
        scene_open(app, LIBRARY);
    if (id == HOME_CLOSE)
        sfRenderWindow_close(app->window);
    app->wg->mode = WG_CLICK;
    menu(app);
    app->wg->mode = WG_DRAW;
}

void home_draw(app_t *app)
{
    background_draw(app, app->home->bg);
    ui_draw(app, app->home->ui);
    app->wg->mode = WG_DRAW;
    menu(app);
}

void home_layout(app_t *app)
{
    background_layout(app, app->home->bg);
    ui_layout(app->home->ui, app->extra_h);
}

void home_destroy(app_t *app)
{
    if (!app->home)
        return;
    if (app->home->bg)
        sfSprite_destroy(app->home->bg);
    if (app->home->bg_texture)
        sfTexture_destroy(app->home->bg_texture);
    ui_destroy(app->home->ui);
    free(app->home);
    app->home = NULL;
}
