/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** album_links.tsv: tracks of an album given a song by hand (album
** page): cleaned tag and main artist of the album (as in
** album_tracks.tsv), video of the track ("-" if none), its title
** cleaned, raw id of the song
*/

#include "mp3player.h"

void db_parse_album_link(library_t *lib, char **fields, int nb)
{
    album_link_t *link = NULL;

    if (nb != 5)
        return;
    link = album_link_add(lib, fields[0], atoi(fields[1]));
    if (!link)
        return;
    snprintf(link->video, VIDEO_ID, "%s",
        strcmp(fields[2], "-") == 0 ? "" : fields[2]);
    snprintf(link->title, NAME_LEN, "%s", fields[3]);
    link->song = atoi(fields[4]);
}

/*
** written each time a link changes
*/
int db_save_album_links(library_t *lib)
{
    FILE *file = tsv_create(ALBUM_LINKS_DB, ALBUM_LINKS_COLUMNS);

    if (!file)
        return 84;
    for (album_link_t const *link = lib->album_links; link;
        link = link->next)
        fprintf(file, "%s\t%d\t%s\t%s\t%d\n", link->core, link->artist,
            link->video[0] ? link->video : "-", link->title, link->song);
    return tsv_commit(file, ALBUM_LINKS_DB);
}
