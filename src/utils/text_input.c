/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** typing in a text buffer (utf-8) of NAME_LEN bytes, or of a given
** size, at the cursor (text_caret.c): characters, backspace, Ctrl+A
** (select all), Ctrl+C (copy), Ctrl+X (cut) and Ctrl+V (paste), shared by
** every screen with a field
*/

#include "mp3player.h"

/*
** the selected text goes to the clipboard of the system; returns 1 if
** there was one
*/
static int copy(app_t *app, char *buf)
{
    caret_t *caret = caret_of(app, buf);
    size_t from = 0;
    size_t to = 0;
    char *part = NULL;
    sfUint32 *text = NULL;

    caret_selection(caret, &from, &to);
    if (from == to)
        return 0;
    part = strndup(buf + from, to - from);
    text = part ? utf8_to_utf32(part) : NULL;
    if (text)
        sfClipboard_setUnicodeString(text);
    free(text);
    free(part);
    return 1;
}

static void select_whole(app_t *app, char *buf)
{
    caret_t *caret = caret_of(app, buf);

    caret->anchor = 0;
    caret->pos = strlen(buf);
}

/*
** the pasted text stops at the first line break or tab, and is cut
** before a character that would not fit
*/
static void paste(app_t *app, char *buf, size_t size)
{
    sfUint32 const *text = sfClipboard_getUnicodeString();

    for (int i = 0; text && text[i] >= 32 && text[i] != 127; i++)
        caret_insert(app, buf, size, text[i]);
}

/*
** 8 = backspace, 1 / 3 / 24 / 22 = Ctrl+A / C / X / V, other codes under
** 32 are control keys (ignored, Delete is a key of its own: caret_key);
** returns 1 if the buffer (of _size_ bytes) changed
*/
int text_input_n(app_t *app, char *buf, size_t size, sfUint32 code)
{
    if (code == 8)
        return caret_erase(app, buf, 0);
    if (code == 1)
        select_whole(app, buf);
    if (code == 3)
        copy(app, buf);
    if (code == 24)
        return copy(app, buf) && caret_erase_selection(app, buf);
    if (code == 22) {
        paste(app, buf, size);
        return 1;
    }
    if (code < 32 || code == 127)
        return 0;
    return caret_insert(app, buf, size, code);
}

int text_input(app_t *app, char *buf, sfUint32 code)
{
    return text_input_n(app, buf, NAME_LEN, code);
}
