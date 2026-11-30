/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** suggestions that credit an artist: "(X Remix)" gives the remixer,
** and a featuring written without brackets ("Title feat. X", "Title
** ft X", "Title featuring X") gives the featured artist; the title is left as it is. A name
** read in "X feat. Y - Title" is cut before the featuring (sug_main_len)
*/

#include "mp3player.h"
#include <strings.h>

/*
** group = {'(' , ')'}; name holds the text in the brackets, the remixer
** is its len first bytes; nothing if it is a style ("Dubstep Remix")
*/
void sug_remix(suggest_ctx_t *ctx, int const *group, char const *name,
    int len)
{
    char remixer[NAME_LEN];
    int where[2] = {group[0], group[1] - group[0] + 1};

    snprintf(remixer, NAME_LEN, "%.*s", len, name);
    if (len <= 0 || sug_style_name(remixer))
        return;
    sug_credit(ctx, where, remixer, ROLE_REMIX);
}

/*
** where the name of the featured artist ends: before brackets, before
** " - ", or at the end of the title
*/
static int name_end(char const *name)
{
    int len = 0;

    while (name[len] && name[len] != '(' && name[len] != '['
        && strncmp(name + len, " - ", 3) != 0)
        len++;
    while (len > 0 && name[len - 1] == ' ')
        len--;
    return len;
}

/*
** where a mark of featuring or a bracket starts in the len first bytes
** of name, -1 if none
*/
static int feat_start(char const *name, int len)
{
    char const *const marks[] = {" feat. ", " feat ", " ft. ", " ft ",
        " featuring ", " (", " [", NULL};
    int mark = 0;

    for (int i = 0; i < len; i++)
        for (int m = 0; marks[m]; m++) {
            mark = strlen(marks[m]);
            if (i + mark <= len && strncasecmp(name + i, marks[m], mark) == 0)
                return i;
        }
    return -1;
}

/*
** the main artist of "X feat. Y", "X ft Y" or "X (feat. Y)": the len
** first bytes of name, cut before the featuring (spaces at the end
** removed); len if there is none
*/
int sug_main_len(char const *name, int len)
{
    int cut = feat_start(name, len);

    if (cut <= 0)
        return len;
    while (cut > 0 && name[cut - 1] == ' ')
        cut--;
    return cut > 0 ? cut : len;
}

void sug_bare_feat(suggest_ctx_t *ctx)
{
    char const *title = ctx->title;
    char const *const marks[] = {" feat. ", " ft. ", " Feat. ", " Ft. ",
        " feat ", " ft ", " Feat ", " Ft ", " featuring ", " Featuring ",
        NULL};
    char const *found = NULL;
    char const *name = NULL;
    char artist[NAME_LEN];
    int where[2] = {0, 0};
    int len = 0;

    for (int i = 0; marks[i] && !found; i++)
        found = strstr(title, marks[i]);
    if (!found)
        return;
    name = strchr(found + 1, ' ') + 1;
    len = name_end(name);
    if (len <= 0 || len >= NAME_LEN)
        return;
    where[0] = found - title;
    where[1] = name + len - found;
    snprintf(artist, NAME_LEN, "%.*s", len, name);
    sug_credit(ctx, where, artist, ROLE_FEAT);
}
