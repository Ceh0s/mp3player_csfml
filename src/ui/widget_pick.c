/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the value between "<" and ">" (or "-" and "+") can be clicked: a list
** of all the values opens under it, or the number is typed (selected at
** first, so that typing replaces it; Enter or a
** click elsewhere keeps it, Escape gives up); the list and the field are
** drawn over the screen and take its events first (picker_event,
** picker_draw, called by the loop); the widget that opened them is known
** by its place, and gets the value chosen at its next call; in the list
** the up and down arrows, Home and End move a frame, Enter takes its row
*/

#include "mp3player.h"

#define PICK_ROW 46
#define PICK_SHOWN 14

static const sfColor back = {30, 30, 30, 245};
static const sfColor hover = {70, 70, 70, 255};
static const sfColor framed = {220, 220, 220, 255};
static const sfColor chosen = {60, 70, 140, 255};

static int is_mine(app_t *app, float const *rect)
{
    picker_t const *p = &app->picker;

    return p->at[0] == rect[0] && p->at[1] == rect[1];
}

void picker_close(app_t *app)
{
    free(app->picker.names);
    memset(&app->picker, 0, sizeof(picker_t));
}

/*
** the value chosen for the widget at rect, -1 if none waits
*/
static int take(app_t *app, float const *rect)
{
    int value = app->picker.chosen;

    if (!app->picker.done || !is_mine(app, rect))
        return -1;
    picker_close(app);
    return value;
}

static void open_list(app_t *app, float const *rect, pick_t const *pick)
{
    picker_t *p = &app->picker;

    picker_close(app);
    p->names = malloc(pick->nb * sizeof(*p->names));
    if (!p->names || pick->nb <= 0)
        return;
    for (int i = 0; i < pick->nb; i++)
        pick->name(app, i, p->names[i]);
    memcpy(p->at, rect, sizeof(p->at));
    p->nb = pick->nb;
    p->current = pick->current;
    p->cursor = pick->current < pick->nb ? pick->current : 0;
    p->first = pick->current - PICK_SHOWN / 2;
    if (p->first > p->nb - PICK_SHOWN)
        p->first = p->nb - PICK_SHOWN;
    if (p->first < 0)
        p->first = 0;
    p->open = PICK_LIST;
}

/*
** shown : the value written in rect; returns the index chosen in the
** list, -1 if none
*/
int widget_pick_list(app_t *app, float const *rect, char const *shown,
    pick_t const *pick)
{
    int value = take(app, rect);

    if (app->wg->mode == WG_DRAW)
        focus_note(app, rect);
    if (value >= 0)
        return value;
    if (app->wg->mode == WG_CLICK && mouse_in_rect(app, rect)) {
        open_list(app, rect, pick);
        app->wg->mode = WG_IDLE;
        return -1;
    }
    if (app->wg->mode != WG_DRAW)
        return -1;
    if (mouse_in_rect(app, rect))
        widget_box(app, rect, 0);
    widget_fit(app, shown, (float [4]){rect[0] + 8, rect[1] + (rect[3] - 26)
        / 2, 24, rect[2] - 16}, &sfWhite);
    return -1;
}

/*
** the number written in rect; returns the number typed (within min and
** max), -1 if none
*/
int widget_pick_number(app_t *app, float const *rect, int value, int min,
    int max)
{
    picker_t *p = &app->picker;
    int typed = take(app, rect);
    char text[16];

    if (app->wg->mode == WG_DRAW)
        focus_note(app, rect);
    if (typed >= 0)
        return typed < min ? min : typed > max ? max : typed;
    if (app->wg->mode == WG_CLICK && mouse_in_rect(app, rect)) {
        picker_close(app);
        memcpy(p->at, rect, sizeof(p->at));
        snprintf(p->text, sizeof(p->text), "%d", value);
        p->open = PICK_NUMBER;
        caret_of(app, p->text)->anchor = 0;
        app->wg->caret.pos = strlen(p->text);
        app->wg->mode = WG_IDLE;
        return -1;
    }
    if (app->wg->mode != WG_DRAW || (p->open && is_mine(app, rect)))
        return -1;
    if (mouse_in_rect(app, rect))
        widget_box(app, rect, 0);
    snprintf(text, sizeof(text), "%d", value);
    widget_text(app, text, (float [3]){rect[0] + (rect[2]
        - widget_text_width(app, text, 24)) / 2, rect[1] + (rect[3] - 26)
        / 2, 24}, &sfWhite);
    return -1;
}

/*
** the list under the widget, over it when there is no room under it
*/
static void list_rect(app_t *app, float *rect)
{
    picker_t const *p = &app->picker;
    int shown = p->nb < PICK_SHOWN ? p->nb : PICK_SHOWN;

    rect[0] = p->at[0];
    rect[2] = p->at[2] < 420 ? 420 : p->at[2];
    rect[3] = shown * PICK_ROW + 8;
    rect[1] = p->at[1] + p->at[3] + 4;
    if (rect[1] + rect[3] > CONTENT_BOTTOM + app->extra_h)
        rect[1] = p->at[1] - rect[3] - 4;
    if (rect[1] < 10)
        rect[1] = 10;
    if (rect[0] + rect[2] > VIEW_W - 20)
        rect[0] = VIEW_W - 20 - rect[2];
}

static int row_at(app_t *app, float const *list)
{
    picker_t const *p = &app->picker;
    int row = 0;

    if (!mouse_in_rect(app, list))
        return -1;
    row = p->first + (int)((app->mouse.y - list[1] - 4) / PICK_ROW);
    return row >= 0 && row < p->nb ? row : -1;
}

static void pick_list_draw(app_t *app)
{
    picker_t const *p = &app->picker;
    float list[4];
    float row[4];

    list_rect(app, list);
    widget_rect(app, list, &back);
    for (int i = p->first; i < p->nb && i < p->first + PICK_SHOWN; i++) {
        row[0] = list[0] + 4;
        row[1] = list[1] + 4 + (i - p->first) * PICK_ROW;
        row[2] = list[2] - 8;
        row[3] = PICK_ROW - 4;
        if (i == p->current || i == p->cursor)
            widget_rect(app, row, i == p->current ? &chosen : &hover);
        if (i == p->cursor)
            widget_frame(app, row, 0, &framed);
        widget_fit(app, p->names[i], (float [4]){row[0] + 12, row[1] + 8, 22,
            row[2] - 24}, &sfWhite);
    }
    if (p->first > 0)
        widget_text(app, "▲", (float [3]){list[0] + list[2] - 30,
            list[1] + 4, 18}, &sfWhite);
    if (p->first + PICK_SHOWN < p->nb)
        widget_text(app, "▼", (float [3]){list[0] + list[2] - 30,
            list[1] + list[3] - 26, 18}, &sfWhite);
}

void picker_draw(app_t *app)
{
    picker_t *p = &app->picker;

    if (!p->open)
        return;
    app->wg->mode = WG_DRAW;
    if (p->open == PICK_LIST)
        pick_list_draw(app);
    else
        widget_field(app, p->at, p->text, 1);
}

static void commit(app_t *app)
{
    picker_t *p = &app->picker;

    p->open = 0;
    if (p->text[0] == '\0')
        return;
    p->chosen = atoi(p->text);
    p->done = 1;
}

/*
** the row framed moves and stays shown, Enter takes it
*/
static void list_key(picker_t *p, sfKeyCode code)
{
    if (code == sfKeyUp)
        p->cursor--;
    if (code == sfKeyDown)
        p->cursor++;
    if (code == sfKeyPageUp)
        p->cursor -= PICK_SHOWN - 1;
    if (code == sfKeyPageDown)
        p->cursor += PICK_SHOWN - 1;
    if (code == sfKeyHome || p->cursor < 0)
        p->cursor = 0;
    if (code == sfKeyEnd || p->cursor >= p->nb)
        p->cursor = p->nb - 1;
    if (p->cursor < p->first)
        p->first = p->cursor;
    if (p->cursor >= p->first + PICK_SHOWN)
        p->first = p->cursor - PICK_SHOWN + 1;
    if (code == sfKeyEscape || code == sfKeyEnter)
        p->open = 0;
    if (code == sfKeyEnter) {
        p->chosen = p->cursor;
        p->done = 1;
    }
}

static int list_event(app_t *app, sfEvent const *event)
{
    picker_t *p = &app->picker;
    float list[4];
    int row = 0;

    list_rect(app, list);
    if (event->type == sfEvtMouseWheelScrolled) {
        p->first -= event->mouseWheelScroll.delta > 0 ? 1 : -1;
        if (p->first > p->nb - PICK_SHOWN)
            p->first = p->nb - PICK_SHOWN;
        if (p->first < 0)
            p->first = 0;
    }
    row = row_at(app, list);
    if (row >= 0 && (event->type == sfEvtMouseMoved
            || event->type == sfEvtMouseWheelScrolled))
        p->cursor = row;
    if (event->type == sfEvtMouseButtonReleased) {
        p->open = 0;
        p->chosen = row;
        p->done = row >= 0;
    }
    if (event->type == sfEvtKeyPressed)
        list_key(p, event->key.code);
    return 1;
}

/*
** digits only, Enter keeps the number, Escape gives up
*/
static int number_event(app_t *app, sfEvent const *event)
{
    picker_t *p = &app->picker;
    sfUint32 code = event->text.unicode;

    if (event->type == sfEvtTextEntered && (code < 32
        || (code >= '0' && code <= '9')) && code != '\r' && code != 27)
        text_input_n(app, p->text, 10, code);
    if (event->type == sfEvtKeyPressed && event->key.code == sfKeyEnter)
        commit(app);
    else if (event->type == sfEvtKeyPressed
        && event->key.code == sfKeyEscape)
        p->open = 0;
    else if (event->type == sfEvtKeyPressed)
        caret_key(app, event);
    if (event->type == sfEvtMouseButtonReleased && !mouse_in_rect(app, p->at))
        commit(app);
    return 1;
}

/*
** returns 1 if the event is taken by the list or the field open
*/
int picker_event(app_t *app, sfEvent const *event)
{
    if (event->type == sfEvtMouseButtonReleased
        && event->mouseButton.button != sfMouseLeft && app->picker.open) {
        app->picker.open = 0;
        return 1;
    }
    if (event->type == sfEvtMouseButtonPressed && app->picker.open)
        return !(app->picker.open == PICK_NUMBER
            && mouse_in_rect(app, app->picker.at));
    if (app->picker.open == PICK_LIST)
        return list_event(app, event);
    if (app->picker.open == PICK_NUMBER) {
        if (event->type == sfEvtMouseButtonReleased
            && mouse_in_rect(app, app->picker.at)) {
            app->wg->mode = WG_CLICK;
            widget_field(app, app->picker.at, app->picker.text, 1);
            app->wg->mode = WG_DRAW;
            return 1;
        }
        return number_event(app, event);
    }
    return 0;
}
