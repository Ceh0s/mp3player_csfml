/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** what the pages of the albums on YouTube Music gave (album_fetch.c,
** album_tracks.tsv), found by the cleaned tag and the main artist of an
** album. Kept until the app closes: the albums point to them
*/

#include "mp3player.h"

album_info_t *album_info_find(library_t *lib, char const *core, int artist)
{
    for (album_info_t *info = lib->album_infos; info; info = info->next)
        if (info->artist == artist && strcmp(info->core, core) == 0)
            return info;
    return NULL;
}

/*
** the info of this album, made if there is none (NULL if the memory is
** full)
*/
album_info_t *album_info_add(library_t *lib, char const *core, int artist)
{
    album_info_t *info = album_info_find(lib, core, artist);

    if (info)
        return info;
    info = calloc(1, sizeof(album_info_t));
    if (!info)
        return NULL;
    info->core = strdup(core);
    if (!info->core) {
        free(info);
        return NULL;
    }
    info->artist = artist;
    snprintf(info->browse, ALBUM_BROWSE, "-");
    info->next = lib->album_infos;
    lib->album_infos = info;
    return info;
}

/*
** a track put after the others; returns 84 if the memory is full
*/
int album_track_add(album_info_t *info, char const *video, char const *title)
{
    album_track_t *tracks = realloc(info->tracks,
        sizeof(album_track_t) * (info->nb + 1));
    album_track_t *track = NULL;
    char prefix[NAME_LEN];

    if (!tracks)
        return 84;
    info->tracks = tracks;
    track = &tracks[info->nb];
    track->title = strdup(title);
    if (!track->title)
        return 84;
    snprintf(track->video, VIDEO_ID, "%s", video);
    dup_core(title, track->core, prefix);
    info->nb++;
    return 0;
}

void album_infos_free(library_t *lib)
{
    album_info_t *next = NULL;

    for (album_info_t *info = lib->album_infos; info; info = next) {
        next = info->next;
        for (int i = 0; i < info->nb; i++)
            free(info->tracks[i].title);
        free(info->tracks);
        free(info->core);
        free(info);
    }
    lib->album_infos = NULL;
}
