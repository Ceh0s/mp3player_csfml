/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** cursor of the field receiving the keys (app->wg->caret): typing and
** erasing happen where it is (and replace the selection); the arrows,
** Home and End move it (with Shift: the selection grows, with Ctrl: a
** word at a time), Delete erases the character after it
*/

#include "mp3player.h"
#include <time.h>

/*
** milliseconds of a clock that never goes back (double click)
*/
long caret_now_ms(void)
{
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

/*
** a byte of buf moved back on the start of its character
*/
static size_t on_char(char const *buf, size_t at)
{
    size_t len = strlen(buf);

    if (at > len)
        at = len;
    if (buf[at] != '\0')
        at = utf8_prev(buf, utf8_next(buf, at));
    return at;
}

/*
** the cursor of buf: at the end for a field that did not have it, and
** kept inside the text (which may have been changed or emptied since)
*/
caret_t *caret_of(app_t *app, char *buf)
{
    caret_t *caret = &app->wg->caret;
    size_t len = strlen(buf);

    if (caret->buf != buf) {
        caret->buf = buf;
        caret->pos = len;
        caret->anchor = len;
        caret->first = 0;
        caret->drag = 0;
    }
    caret->pos = on_char(buf, caret->pos);
    caret->anchor = on_char(buf, caret->anchor);
    if (caret->first > caret->pos)
        caret->first = caret->pos;
    return caret;
}

/*
** the selected bytes: from *from to *to (excluded), equal if none
*/
void caret_selection(caret_t const *caret, size_t *from, size_t *to)
{
    *from = caret->pos < caret->anchor ? caret->pos : caret->anchor;
    *to = caret->pos < caret->anchor ? caret->anchor : caret->pos;
}

/*
** returns 1 if a selected text was erased
*/
int caret_erase_selection(app_t *app, char *buf)
{
    caret_t *caret = caret_of(app, buf);
    size_t from = 0;
    size_t to = 0;

    caret_selection(caret, &from, &to);
    if (from == to)
        return 0;
    memmove(buf + from, buf + to, strlen(buf + to) + 1);
    caret->pos = from;
    caret->anchor = from;
    return 1;
}

/*
** the character replaces the selection; returns 1 if it fits in the
** size bytes of buf
*/
int caret_insert(app_t *app, char *buf, size_t size, sfUint32 code)
{
    caret_t *caret = caret_of(app, buf);
    char utf8[5] = {0};
    size_t len = utf8_encode(utf8, code);
    size_t total = 0;

    caret_erase_selection(app, buf);
    total = strlen(buf);
    if (total + len >= size)
        return 0;
    memmove(buf + caret->pos + len, buf + caret->pos,
        total - caret->pos + 1);
    memcpy(buf + caret->pos, utf8, len);
    caret->pos += len;
    caret->anchor = caret->pos;
    return 1;
}

/*
** the selection, else forward = 0 : the character before the cursor
** (backspace), 1 : the one after it (Delete); returns 1 if one was erased
*/
int caret_erase(app_t *app, char *buf, int forward)
{
    caret_t *caret = caret_of(app, buf);
    size_t from = forward ? caret->pos : utf8_prev(buf, caret->pos);
    size_t to = forward ? utf8_next(buf, caret->pos) : caret->pos;

    if (caret_erase_selection(app, buf))
        return 1;
    if (from == to)
        return 0;
    memmove(buf + from, buf + to, strlen(buf + to) + 1);
    caret->pos = from;
    caret->anchor = from;
    return 1;
}

/*
** the start of the word before pos (step -1) or the end of the one after
** it (step 1); the spaces between words are skipped first
*/
size_t caret_word(char const *buf, size_t pos, int step)
{
    if (step < 0) {
        while (pos > 0 && buf[utf8_prev(buf, pos)] == ' ')
            pos = utf8_prev(buf, pos);
        while (pos > 0 && buf[utf8_prev(buf, pos)] != ' ')
            pos = utf8_prev(buf, pos);
        return pos;
    }
    while (buf[pos] == ' ')
        pos = utf8_next(buf, pos);
    while (buf[pos] != '\0' && buf[pos] != ' ')
        pos = utf8_next(buf, pos);
    return pos;
}

static int caret_code(sfKeyCode code)
{
    return code == sfKeyLeft || code == sfKeyRight || code == sfKeyHome
        || code == sfKeyEnd || code == sfKeyDelete;
}

/*
** where Left / Right put the cursor: a word at a time with Ctrl; without
** Shift, on the side of the selection if there is one
*/
static size_t arrow(caret_t const *caret, sfKeyEvent const *key)
{
    int step = key->code == sfKeyLeft ? -1 : 1;
    size_t from = 0;
    size_t to = 0;

    caret_selection(caret, &from, &to);
    if (!key->shift && from != to)
        return step < 0 ? from : to;
    if (key->control)
        return caret_word(caret->buf, caret->pos, step);
    if (step < 0)
        return utf8_prev(caret->buf, caret->pos);
    return utf8_next(caret->buf, caret->pos);
}

/*
** returns 1 if the key was for the field drawn with the focus; with
** Shift, the moves make the selection grow
*/
int caret_key(app_t *app, sfEvent const *event)
{
    caret_t *caret = &app->wg->caret;
    sfKeyCode code = event->key.code;

    if (event->type != sfEvtKeyPressed || !caret->buf || !caret->shown
        || !caret_code(code))
        return 0;
    caret_of(app, caret->buf);
    if (code == sfKeyDelete) {
        caret_erase(app, caret->buf, 1);
        return 1;
    }
    if (code == sfKeyLeft || code == sfKeyRight)
        caret->pos = arrow(caret, &event->key);
    if (code == sfKeyHome)
        caret->pos = 0;
    if (code == sfKeyEnd)
        caret->pos = strlen(caret->buf);
    if (!event->key.shift)
        caret->anchor = caret->pos;
    return 1;
}
