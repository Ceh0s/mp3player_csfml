/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** selection of the text of a field with the mouse: dragging from the
** press to the release selects (seen while dragging in the field that
** has the focus), a double click selects the word; the selection is
** drawn behind the text (the keys: text_caret.c, text_input.c)
*/

#include "mp3player.h"

    #define DOUBLE_CLICK_MS 400

static const sfColor shade = {70, 130, 230, 130};

static int point_in(float const *rect, sfVector2f point)
{
    return point.x >= rect[0] && point.x < rect[0] + rect[2]
        && point.y >= rect[1] && point.y < rect[1] + rect[3];
}

/*
** the byte of the character nearest x (the middle of each character
** shown from the byte first is compared to it)
*/
static size_t char_at(app_t *app, float const *rect, char const *value,
    float x)
{
    caret_t const *caret = &app->wg->caret;
    sfText *text = app->wg->text;
    size_t pos = caret->first;
    float middle = 0;

    widget_place(app, rect);
    field_part_x(app, value, caret->first, 0);
    for (int i = 0; value[pos] != '\0' && pos - caret->first < FIELD_SHOWN;
        i++) {
        middle = (text_char_x(app, text, i)
            + text_char_x(app, text, i + 1)) / 2;
        if (middle >= x)
            break;
        pos = utf8_next(value, pos);
    }
    return pos;
}

/*
** a second click at the same place soon after the first one selects
** the word under it
*/
static void double_click(caret_t *caret, char const *value)
{
    long now = caret_now_ms();
    size_t start = caret->pos;
    size_t end = caret->pos;

    if (caret->anchor != caret->pos || caret->click_pos != caret->pos
        || now - caret->click_ms >= DOUBLE_CLICK_MS) {
        caret->click_ms = now;
        caret->click_pos = caret->pos;
        return;
    }
    while (start > 0 && value[utf8_prev(value, start)] != ' ')
        start = utf8_prev(value, start);
    while (value[end] != '\0' && value[end] != ' ')
        end = utf8_next(value, end);
    caret->anchor = start;
    caret->pos = end;
    caret->click_ms = 0;
}

/*
** the release of the left button on the field: the cursor goes under
** the mouse, the selection starts where the button was pressed (or where
** the drag started)
*/
void field_select_click(app_t *app, float const *rect, char *value,
    int focused)
{
    caret_t *caret = caret_of(app, value);

    if (!focused)
        caret->first = 0;
    caret->pos = char_at(app, rect, value, app->mouse.x);
    if (!caret->drag)
        caret->anchor = point_in(rect, app->wg->press)
            ? char_at(app, rect, value, app->wg->press.x) : caret->pos;
    caret->drag = 0;
    double_click(caret, value);
}

/*
** while the button pressed in the field with the focus is held, the
** selection follows the mouse
*/
void field_select_drag(app_t *app, float const *rect, char *value)
{
    caret_t *caret = caret_of(app, value);

    if (!sfMouse_isButtonPressed(sfMouseLeft)
        || !point_in(rect, app->wg->press)) {
        caret->drag = 0;
        return;
    }
    if (!caret->drag) {
        caret->anchor = char_at(app, rect, value, app->wg->press.x);
        caret->drag = 1;
    }
    caret->pos = char_at(app, rect, value, app->mouse.x);
}

/*
** the part of the selection shown (the text from the byte first), up to
** the right of the box
*/
void field_select_draw(app_t *app, float const *rect, char const *value,
    size_t first)
{
    caret_t const *caret = &app->wg->caret;
    float right = rect[0] + rect[2] - 14;
    size_t from = 0;
    size_t to = 0;
    float x[2] = {0, 0};

    caret_selection(caret, &from, &to);
    if (from < first)
        from = first;
    if (to <= from)
        return;
    x[0] = field_part_x(app, value, first, utf8_count(value + first,
        from - first));
    x[1] = field_part_x(app, value, first, utf8_count(value + first,
        to - first));
    if (x[1] > right)
        x[1] = right;
    if (x[1] > x[0])
        widget_rect(app, (float [4]){x[0], rect[1] + rect[3] * 0.18,
            x[1] - x[0], rect[3] * 0.64}, &shade);
}
