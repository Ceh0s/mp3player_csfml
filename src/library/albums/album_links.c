/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** tracks of an album given a song by hand (album page, album_links.tsv):
** the song chosen takes the track before the songs found by their video
** or title (album_order.c), even without the tag of the album (a song
** only uploaded as a video). A link to a song gone or to a track no
** longer on the page is kept but does nothing
*/

#include "mp3player.h"

static int same_track(album_link_t const *link, album_track_t const *track)
{
    if (link->video[0] != '\0' || track->video[0] != '\0')
        return strcmp(link->video, track->video) == 0;
    return strcmp(link->title, track->core) == 0;
}

static int same_album(album_link_t const *link, char const *core, int artist)
{
    return link->artist == artist && strcmp(link->core, core) == 0;
}

album_link_t *album_link_find(library_t *lib, album_t const *album,
    album_track_t const *track)
{
    for (album_link_t *link = lib->album_links; link; link = link->next)
        if (same_album(link, album->core, album->artist)
            && same_track(link, track))
            return link;
    return NULL;
}

/*
** a link put at the end of the list (NULL if the memory is full)
*/
album_link_t *album_link_add(library_t *lib, char const *core, int artist)
{
    album_link_t *link = calloc(1, sizeof(album_link_t));
    album_link_t **end = &lib->album_links;

    if (!link)
        return NULL;
    link->core = strdup(core);
    if (!link->core) {
        free(link);
        return NULL;
    }
    link->artist = artist;
    while (*end)
        end = &(*end)->next;
    *end = link;
    return link;
}

/*
** returns 84 if the memory is full
*/
int album_link_set(library_t *lib, album_t const *album,
    album_track_t const *track, int song)
{
    album_link_t *link = album_link_find(lib, album, track);

    if (!link)
        link = album_link_add(lib, album->core, album->artist);
    if (!link)
        return 84;
    snprintf(link->video, VIDEO_ID, "%s", track->video);
    snprintf(link->title, NAME_LEN, "%s", track->core);
    link->song = song;
    return 0;
}

void album_link_remove(library_t *lib, album_t const *album,
    album_track_t const *track)
{
    album_link_t *link = album_link_find(lib, album, track);
    album_link_t **prev = &lib->album_links;

    if (!link)
        return;
    while (*prev != link)
        prev = &(*prev)->next;
    *prev = link->next;
    free(link->core);
    free(link);
}

/*
** the song put in the songs of the album if it is not there yet
*/
static int add_to_list(album_t *album, int id)
{
    int *songs = NULL;

    for (int i = 0; i < album->list.nb; i++)
        if (album->list.songs[i] == id)
            return 0;
    songs = realloc(album->list.songs, sizeof(int) * (album->list.nb + 1));
    if (!songs)
        return 84;
    album->list.songs = songs;
    songs[album->list.nb] = id;
    album->list.nb++;
    return 0;
}

static int placed(album_t const *album, song_t const *song)
{
    for (int t = 0; t < album->info->nb; t++)
        if (album->tracks[t] == song)
            return 1;
    return 0;
}

/*
** each track of this album linked by hand to a present song gets it
** (album->info and album->tracks are set)
*/
void album_by_hand(library_t *lib, album_t *album)
{
    album_link_t *link = NULL;
    song_t *song = NULL;

    for (int t = 0; t < album->info->nb; t++) {
        link = album_link_find(lib, album, &album->info->tracks[t]);
        song = link ? song_resolve(lib, song_by_id(lib, link->song)) : NULL;
        if (!song || !song->present || placed(album, song))
            continue;
        if (add_to_list(album, song->id) == 0)
            album->tracks[t] = song;
    }
}

void album_links_free(library_t *lib)
{
    album_link_t *next = NULL;

    for (album_link_t *link = lib->album_links; link; link = next) {
        next = link->next;
        free(link->core);
        free(link);
    }
    lib->album_links = NULL;
}
