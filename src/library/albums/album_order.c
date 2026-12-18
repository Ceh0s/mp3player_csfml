/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the songs of an album put in the order of its tracks on YouTube Music
** (album_fetch.c). A song is its track when one of its files came from
** the video of the track (or from a video YouTube Music plays in its
** place, video_aliases.tsv), else when its title (without brackets and
** featurings) is the title of the track: the video of an album can
** differ from the one downloaded. A track given a song by hand
** (album_links.c) gets it first. The songs that are not on the page
** leave the album (a VIP tagged with it by YouTube Music), unless no
** track was found at all (the page is then likely wrong: all are kept)
*/

#include "mp3player.h"

/*
** a file that came from a video: id of the video, the one played in
** its place ("" if none), its song (raw id)
*/
typedef struct album_video_s {
    char id[VIDEO_ID];
    char played[VIDEO_ID];
    int song_id;
} album_video_t;

static album_video_t *videos_of_files(library_t *lib, int *nb)
{
    int size = 0;
    album_video_t *all = NULL;
    video_alias_t *alias = NULL;

    for (fprint_t *fp = lib->fprints; fp; fp = fp->next)
        size++;
    all = malloc(sizeof(album_video_t) * (size + 1));
    *nb = 0;
    for (fprint_t *fp = lib->fprints; all && fp; fp = fp->next) {
        if (!fprint_video_id(fp, all[*nb].id))
            continue;
        alias = video_alias_find(lib, all[*nb].id);
        snprintf(all[*nb].played, VIDEO_ID, "%s", alias ? alias->to : "");
        all[*nb].song_id = fp->song_id;
        (*nb)++;
    }
    return all;
}

/*
** the free track of this video (-1 if none)
*/
static int track_of(album_t const *album, char const *id)
{
    if (id[0] == '\0')
        return -1;
    for (int t = 0; t < album->info->nb; t++)
        if (!album->tracks[t] && strcmp(album->info->tracks[t].video, id) == 0)
            return t;
    return -1;
}

static int in_album(album_t const *album, song_t const *song)
{
    for (int i = 0; i < album->list.nb; i++)
        if (album->list.songs[i] == song->id)
            return 1;
    return 0;
}

static int placed(album_t const *album, song_t const *song)
{
    for (int t = 0; t < album->info->nb; t++)
        if (album->tracks[t] == song)
            return 1;
    return 0;
}

static void by_videos(library_t *lib, album_t *album,
    album_video_t const *videos, int nb)
{
    song_t *song = NULL;
    int t = 0;

    for (int i = 0; i < nb; i++) {
        t = track_of(album, videos[i].id);
        if (t < 0)
            t = track_of(album, videos[i].played);
        if (t < 0)
            continue;
        song = song_resolve(lib, song_by_id(lib, videos[i].song_id));
        if (song && in_album(album, song) && !placed(album, song))
            album->tracks[t] = song;
    }
}

static void by_titles(library_t *lib, album_t *album)
{
    song_t *song = NULL;
    char core[NAME_LEN];
    char prefix[NAME_LEN];

    for (int i = 0; i < album->list.nb; i++) {
        song = song_by_id(lib, album->list.songs[i]);
        if (!song || placed(album, song))
            continue;
        dup_core(song_title(song), core, prefix);
        for (int t = 0; t < album->info->nb && core[0] != '\0'; t++)
            if (!album->tracks[t]
                && strcmp(album->info->tracks[t].core, core) == 0) {
                album->tracks[t] = song;
                break;
            }
    }
}

static int has_id(int const *ids, int nb, int id)
{
    for (int i = 0; i < nb; i++)
        if (ids[i] == id)
            return 1;
    return 0;
}

/*
** the songs of the tracks only; if none was found, all the songs, in
** their order
*/
static void reorder(album_t *album)
{
    int *songs = malloc(sizeof(int) * (album->list.nb + 1));
    int nb = 0;

    if (!songs)
        return;
    for (int t = 0; t < album->info->nb; t++)
        if (album->tracks[t]) {
            songs[nb] = album->tracks[t]->id;
            nb++;
        }
    album->found = nb;
    if (nb > 0) {
        free(album->list.songs);
        album->list.songs = songs;
        album->list.nb = nb;
        return;
    }
    for (int i = 0; i < album->list.nb; i++)
        if (!has_id(songs, nb, album->list.songs[i])) {
            songs[nb] = album->list.songs[i];
            nb++;
        }
    free(album->list.songs);
    album->list.songs = songs;
}

/*
** each album of the list that was found on YouTube Music
*/
void album_order(library_t *lib, album_t *list)
{
    int nb = 0;
    album_video_t *videos = videos_of_files(lib, &nb);

    for (album_t *album = list; videos && album; album = album->next) {
        album->info = album_info_find(lib, album->core, album->artist);
        if (!album->info || album->info->nb == 0) {
            album->info = NULL;
            continue;
        }
        album->tracks = calloc(album->info->nb, sizeof(song_t *));
        if (!album->tracks) {
            album->info = NULL;
            continue;
        }
        album_by_hand(lib, album);
        by_videos(lib, album, videos, nb);
        by_titles(lib, album);
        reorder(album);
    }
    free(videos);
}
