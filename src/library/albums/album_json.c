/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** reading of the answers of YouTube Music about an album (written by
** curl in ALBUM_PAGE_FILE, album_fetch.c), as text: the page of a song
** names the page of its album ("MPREb_..."); the page of the album has
** a header (name, then "Album • 2005") and one item per track, in their
** order (title, then the video played: "videoId" in "playlistItemData")
*/

#include "mp3player.h"
#include <ctype.h>

    #define HEADER_KEY "\"musicResponsiveHeaderRenderer\""
    #define TITLE_KEY "\"title\":{\"runs\":[{\"text\":\""
    #define SUBTITLE_KEY "\"subtitle\":{\"runs\":["
    #define TEXT_KEY "\"text\":\""
    #define ITEM_KEY "\"musicResponsiveListItemRenderer\""
    #define COLUMN_KEY "\"musicResponsiveListItemFlexColumnRenderer\""
    #define RUNS_KEY "\"runs\":[{\"text\":\""
    #define DATA_KEY "\"playlistItemData\":{"
    #define VIDEO_KEY "\"videoId\":\""
    #define PAGE_KEY "MPREb_"

static int hex_digit(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

/*
** "\u00e9" written in UTF-8 in out (room for 3 bytes); returns the
** number of bytes written (0 for half of an emoji, left out), -1 if the
** 4 digits are not there
*/
static int unicode(char const *hex, char *out)
{
    int code = 0;

    for (int i = 0; i < 4; i++) {
        if (hex_digit(hex[i]) < 0)
            return -1;
        code = code * 16 + hex_digit(hex[i]);
    }
    if (code < 0x80) {
        out[0] = code;
        return 1;
    }
    if (code < 0x800) {
        out[0] = 0xC0 | (code >> 6);
        out[1] = 0x80 | (code & 0x3F);
        return 2;
    }
    if (code >= 0xD800 && code < 0xE000)
        return 0;
    out[0] = 0xE0 | (code >> 12);
    out[1] = 0x80 | ((code >> 6) & 0x3F);
    out[2] = 0x80 | (code & 0x3F);
    return 3;
}

/*
** a string of the page, up to its closing quote, its escapes read;
** tabs and new lines become spaces (the save files are made of lines)
*/
static void json_string(char const *src, char *dest, size_t size)
{
    size_t len = 0;
    char c = 0;
    int bytes = 0;

    while (*src && *src != '"' && len + 4 < size) {
        bytes = src[0] == '\\' && src[1] == 'u' ? unicode(src + 2,
            dest + len) : -1;
        if (bytes >= 0) {
            len += bytes;
            src += 6;
            continue;
        }
        c = *src;
        if (c == '\\' && src[1] != '\0') {
            src++;
            c = (*src == 'n' || *src == 't' || *src == 'r') ? ' ' : *src;
        }
        dest[len] = (c == '\t' || c == '\n') ? ' ' : c;
        len++;
        src++;
    }
    dest[len] = '\0';
}

/*
** the id of the page of the album named by the page of a song; returns
** 0 if it names none
*/
int album_next_read(char *browse, size_t size)
{
    char *buf = file_read(ALBUM_PAGE_FILE);
    char *page = buf ? strstr(buf, PAGE_KEY) : NULL;
    size_t len = 0;

    while (page && len < size - 1 && (isalnum((unsigned char)page[len])
        || page[len] == '_' || page[len] == '-')) {
        browse[len] = page[len];
        len++;
    }
    browse[len] = '\0';
    free(buf);
    return len > 0;
}

/*
** the year is the last text of the header's subtitle made of 4 digits
*/
static void header(char const *buf, char *name, size_t size, int *year)
{
    char const *head = strstr(buf, HEADER_KEY);
    char const *title = head ? strstr(head, TITLE_KEY) : NULL;
    char const *sub = head ? strstr(head, SUBTITLE_KEY) : NULL;
    char const *end = sub ? strchr(sub, ']') : NULL;
    char text[NAME_LEN];

    name[0] = '\0';
    if (title)
        json_string(title + strlen(TITLE_KEY), name, size);
    for (char const *at = sub ? strstr(sub, TEXT_KEY) : NULL; at && at < end;
        at = strstr(at + 1, TEXT_KEY)) {
        json_string(at + strlen(TEXT_KEY), text, sizeof(text));
        if (strlen(text) == 4 && isdigit((unsigned char)text[0]))
            *year = atoi(text);
    }
}

/*
** one track; returns where the next one starts (NULL after the last)
*/
static char const *track(album_info_t *info, char const *item, int *status)
{
    char const *next = strstr(item + 1, ITEM_KEY);
    char const *column = strstr(item, COLUMN_KEY);
    char const *title = column ? strstr(column, RUNS_KEY) : NULL;
    char const *data = strstr(item, DATA_KEY);
    char const *video = data ? strstr(data, VIDEO_KEY) : NULL;
    char name[NAME_LEN];
    char id[VIDEO_ID];

    if (!title || (next && title > next))
        return next;
    json_string(title + strlen(RUNS_KEY), name, sizeof(name));
    id[0] = '\0';
    if (video && (!next || video < next))
        json_string(video + strlen(VIDEO_KEY), id, sizeof(id));
    if (name[0] != '\0' && album_track_add(info, id, name) == 84)
        *status = 84;
    return next;
}

/*
** the name, year and tracks of the page of an album; returns 84 if the
** page has no track (the answer is not what was expected)
*/
int album_page_read(album_info_t *info, char *name, size_t size)
{
    char *buf = file_read(ALBUM_PAGE_FILE);
    char const *item = buf ? strstr(buf, ITEM_KEY) : NULL;
    int status = 0;

    if (!buf)
        return 84;
    header(buf, name, size, &info->year);
    while (item && status == 0)
        item = track(info, item, &status);
    free(buf);
    return info->nb > 0 && status == 0 ? 0 : 84;
}
