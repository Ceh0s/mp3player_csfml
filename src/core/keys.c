/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** key repeat: on, so that a held backspace keeps erasing, but a held
** key must not repeat an action (Enter voting twice, Space toggling
** the music again and again); held keys are followed here. The up and
** down arrows, Page Up / Down, Home and End scroll the lists, like the
** wheel.
*/

#include "mp3player.h"

/*
** the keys whose repeat is useful: erasing and moving
*/
static int repeatable(sfKeyCode code)
{
    return code == sfKeyBackspace || code == sfKeyLeft
        || code == sfKeyRight || code == sfKeyUp || code == sfKeyDown
        || code == sfKeyPageUp || code == sfKeyPageDown;
}

/*
** a control character (Enter = 13, Tab = 9...) follows the KeyPressed
** of its key: it is dropped with it, backspace (8) is kept
*/
static int text_repeated(app_t *app, sfEvent const *event)
{
    sfUint32 code = event->text.unicode;

    return app->key_repeat && code < 32 && code != 8;
}

/*
** returns 1 if the event is the repeat of a held key, to ignore
*/
int key_repeated(app_t *app, sfEvent const *event)
{
    sfKeyCode code = sfKeyUnknown;

    if (event->type == sfEvtLostFocus)
        memset(app->held, 0, sizeof(app->held));
    if (event->type == sfEvtTextEntered)
        return text_repeated(app, event);
    if (event->type != sfEvtKeyPressed && event->type != sfEvtKeyReleased)
        return 0;
    code = event->key.code;
    if (code < 0 || code >= sfKeyCount)
        return 0;
    if (event->type == sfEvtKeyReleased) {
        app->held[code] = 0;
        return 0;
    }
    app->key_repeat = app->held[code];
    app->held[code] = 1;
    return app->key_repeat && !repeatable(code);
}

/*
** Page Up / Down, Home and End scroll the list of the screen too, but not
** in a list of values or a window, nor Home and End in a field typed in;
** returns 1 if the key is one of them
*/
static int page_scroll(app_t *app, sfEvent *event, sfKeyCode code)
{
    int up = code == sfKeyPageUp || code == sfKeyHome;
    int end = code == sfKeyHome || code == sfKeyEnd;

    if (!up && !end && code != sfKeyPageDown)
        return 0;
    if (app->picker.open == PICK_LIST || app->focus.id != 0
        || (end && app->wg->caret.shown))
        return 1;
    memset(event, 0, sizeof(sfEvent));
    event->type = sfEvtMouseWheelScrolled;
    event->mouseWheelScroll.delta = up ? 1 : -1;
    app->arrow_key = 1;
    app->page_key = end ? PAGE_END : PAGE_STEP;
    return 1;
}

/*
** an up or down arrow becomes one notch of the wheel: every screen with
** a list already follows it (the fields only use left and right);
** app->arrow_key tells scroll_wheel to move one row at once; not while
** the arrows move the cursor of a bracket (tournament_navigate.c), of a
** list of values (widget_pick.c) or of a window (widget_focus.c)
*/
void arrow_scroll(app_t *app, sfEvent *event)
{
    sfKeyCode code = sfKeyUnknown;

    app->arrow_key = 0;
    app->page_key = PAGE_NO;
    if (event->type != sfEvtKeyPressed)
        return;
    code = event->key.code;
    if (page_scroll(app, event, code)
        || (code != sfKeyUp && code != sfKeyDown))
        return;
    if (app->picker.open == PICK_LIST || app->focus.id != 0)
        return;
    if (app->scene == TOURNAMENT && app->tourscene
        && app->tourscene->mode == TOUR_BRACKET && app->tourscene->navigate)
        return;
    if (app->scene == TOURNAMENT && app->tourscene
        && app->tourscene->mode == TOUR_BEDIT && app->tourscene->bedit.sel >= 0
        && app->tourscene->bedit.col_edit < 0)
        return;
    memset(event, 0, sizeof(sfEvent));
    event->type = sfEvtMouseWheelScrolled;
    event->mouseWheelScroll.delta = code == sfKeyUp ? 1 : -1;
    app->arrow_key = 1;
}
