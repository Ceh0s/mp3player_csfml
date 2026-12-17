/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** closing the app while a music plays or a download runs asks first:
** a window over any screen takes every event, its cursor on "Annuler"
** (arrows, Enter; Escape cancels); nothing is asked otherwise
*/

#include "mp3player.h"

static const float cancel_rect[4] = {640, 560, 300, 60};
static const float close_rect[4] = {980, 560, 300, 60};

static int is_playing(sfMusic *music)
{
    return music && sfMusic_getStatus(music) == sfPlaying;
}

/*
** a download runs while its queue of links is not empty (download_cancel
** stops yt-dlp when the app closes)
*/
static int is_downloading(app_t *app)
{
    return app->download.queue != NULL;
}

void app_quit(app_t *app)
{
    if (!is_playing(app->player->music) && !is_playing(app->player->preview)
        && !is_downloading(app)) {
        sfRenderWindow_close(app->window);
        return;
    }
    app->quit_ask = QUIT_CANCEL;
    app->quit_blink = 0;
}

static void choose(app_t *app, int choice)
{
    app->quit_ask = QUIT_NO;
    if (choice == QUIT_CLOSE)
        sfRenderWindow_close(app->window);
}

static void key(app_t *app, sfKeyCode code)
{
    if (code == sfKeyLeft || code == sfKeyRight) {
        app->quit_ask = code == sfKeyLeft ? QUIT_CANCEL : QUIT_CLOSE;
        app->quit_blink = 0;
    }
    if (code == sfKeyEscape)
        choose(app, QUIT_CANCEL);
    if (code == sfKeyEnter)
        choose(app, app->quit_ask);
}

/*
** returns 1 if the event is taken by the window (what is under it must
** not move either: the left button is not seen as held)
*/
int quit_event(app_t *app, sfEvent const *event)
{
    if (app->quit_ask == QUIT_NO)
        return 0;
    if (event->type == sfEvtResized)
        return 0;
    app->left_down = 0;
    if (event->type == sfEvtKeyPressed)
        key(app, event->key.code);
    if (event->type != sfEvtMouseButtonReleased
        || event->mouseButton.button != sfMouseLeft)
        return 1;
    if (mouse_in_rect(app, cancel_rect))
        choose(app, QUIT_CANCEL);
    else if (mouse_in_rect(app, close_rect))
        choose(app, QUIT_CLOSE);
    return 1;
}

void quit_draw(app_t *app)
{
    sfFloatRect view = app->view_rect;
    sfColor shade = {0, 0, 0, 170};
    sfColor back = {30, 30, 30, 250};
    sfColor frame;
    char const *text = "Une musique est en cours. Quitter ?";

    if (app->quit_ask == QUIT_NO)
        return;
    if (is_downloading(app))
        text = "Un téléchargement est en cours. Quitter ?";
    app->wg->mode = WG_DRAW;
    widget_rect(app, (float [4]){view.left, view.top, view.width,
        view.height}, &shade);
    widget_rect(app, (float [4]){580, 420, 760, 240}, &back);
    widget_text(app, text, (float [3]){960 - widget_text_width(app, text, 30)
        / 2, 466, 30}, &sfWhite);
    widget_button(app, cancel_rect, "Annuler");
    widget_button(app, close_rect, "Continuer");
    app->quit_blink = (app->quit_blink + app->delta_us) % FOCUS_BLINK;
    frame = focus_color(app->quit_blink);
    widget_frame(app, app->quit_ask == QUIT_CANCEL ? cancel_rect : close_rect,
        6, &frame);
}
