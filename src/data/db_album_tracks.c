/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** album_tracks.tsv: what the pages of the albums on YouTube Music gave
** (album_fetch.c). One line "album" per album searched (cleaned tag,
** main artist, id of its page or "-" if not found, year or 0, date of
** the search), then one line "track" per track in its order (cleaned
** tag, main artist, video played or "-", title)
*/

#include "mp3player.h"

static void parse_album(library_t *lib, char **fields)
{
    album_info_t *info = album_info_add(lib, fields[1], atoi(fields[2]));

    if (!info)
        return;
    snprintf(info->browse, ALBUM_BROWSE, "%s", fields[3]);
    info->year = atoi(fields[4]);
    info->tried = atol(fields[5]);
}

void db_parse_album_track(library_t *lib, char **fields, int nb)
{
    album_info_t *info = NULL;

    if (nb == 6 && strcmp(fields[0], "album") == 0)
        parse_album(lib, fields);
    if (nb != 5 || strcmp(fields[0], "track") != 0)
        return;
    info = album_info_find(lib, fields[1], atoi(fields[2]));
    if (info)
        album_track_add(info, strcmp(fields[3], "-") == 0 ? ""
            : fields[3], fields[4]);
}

static void save_album(FILE *file, album_info_t const *info)
{
    fprintf(file, "album\t%s\t%d\t%s\t%d\t%ld\n", info->core, info->artist,
        info->browse, info->year, info->tried);
    for (int i = 0; i < info->nb; i++)
        fprintf(file, "track\t%s\t%d\t%s\t%s\n", info->core, info->artist,
            info->tracks[i].video[0] ? info->tracks[i].video : "-",
            info->tracks[i].title);
}

/*
** only written when an album was searched
*/
int db_save_album_tracks(library_t *lib)
{
    FILE *file = NULL;

    if (!lib->albums_changed)
        return 0;
    file = tsv_create(ALBUM_TRACKS_DB, ALBUM_TRACKS_COLUMNS);
    if (!file)
        return 84;
    for (album_info_t const *info = lib->album_infos; info;
        info = info->next)
        save_album(file, info);
    lib->albums_changed = 0;
    return tsv_commit(file, ALBUM_TRACKS_DB);
}
