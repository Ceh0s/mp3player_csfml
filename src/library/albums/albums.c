/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the albums of the library, found in the tags after each change of the
** songs (album_songs.c, album_find.c), sorted by name; an album keeps
** its id while it is found again (same name, same artist), so the
** player still plays it
*/

#include "mp3player.h"
#include <strings.h>

album_t *album_by_id(library_t *lib, int id)
{
    for (album_t *album = lib->albums; album; album = album->next)
        if (album->list.id == id)
            return album;
    return NULL;
}

/*
** the songs played by the player: a playlist or an album
*/
playlist_t *playlist_or_album(library_t *lib, int id)
{
    playlist_t *pl = playlist_by_id(lib, id);
    album_t *album = pl ? NULL : album_by_id(lib, id);

    return album ? &album->list : pl;
}

void albums_free(album_t *album)
{
    album_t *next = NULL;

    while (album) {
        next = album->next;
        free(album->list.name);
        free(album->list.songs);
        free(album->tracks);
        free(album->core);
        free(album);
        album = next;
    }
}

static int album_id(library_t *lib, char const *core, int artist)
{
    for (album_t *old = lib->albums; old; old = old->next)
        if (old->artist == artist && strcmp(old->core, core) == 0)
            return old->list.id;
    if (lib->next_album < ALBUM_FIRST)
        lib->next_album = ALBUM_FIRST;
    lib->next_album++;
    return lib->next_album - 1;
}

static void insert_sorted(album_t **list, album_t *album)
{
    while (*list && strcasecmp((*list)->list.name, album->list.name) <= 0)
        list = &(*list)->next;
    album->next = *list;
    *list = album;
}

/*
** an album of these songs (in this order) put in the list; returns 84 if
** the memory is full
*/
int album_add(library_t *lib, album_t **list, album_song_t **songs, int nb,
    int artist)
{
    album_t *album = calloc(1, sizeof(album_t));

    if (!album)
        return 84;
    album->list.songs = malloc(sizeof(int) * nb);
    album->list.name = strdup(songs[0]->name);
    album->core = strdup(songs[0]->core);
    if (!album->list.songs || !album->list.name || !album->core) {
        albums_free(album);
        return 84;
    }
    for (int i = 0; i < nb; i++)
        album->list.songs[i] = songs[i]->song->id;
    album->list.nb = nb;
    album->list.id = album_id(lib, album->core, artist);
    album->artist = artist;
    insert_sorted(list, album);
    return 0;
}

/*
** by tag, then in the order of lib->present (titles)
*/
static int compare_tags(void const *a, void const *b)
{
    album_song_t const *first = *(album_song_t *const *)a;
    album_song_t const *second = *(album_song_t *const *)b;
    int diff = strcmp(first->core, second->core);

    if (diff != 0)
        return diff;
    return first->order - second->order;
}

/*
** the songs with a tag, grouped by tag (nb of them)
*/
static album_song_t **tagged(library_t *lib, album_song_t *all, int *nb)
{
    album_song_t **run = malloc(sizeof(album_song_t *) * (lib->nb + 1));

    *nb = 0;
    if (!run)
        return NULL;
    for (int i = 0; i < lib->nb; i++)
        if (all[i].name) {
            run[*nb] = &all[i];
            (*nb)++;
        }
    qsort(run, *nb, sizeof(album_song_t *), &compare_tags);
    return run;
}

/*
** to call after any change of the songs (library_refresh); the old
** albums are kept if the memory is full
*/
void albums_build(library_t *lib)
{
    album_song_t *all = album_songs(lib);
    album_song_t **run = NULL;
    album_t *list = NULL;
    int nb = 0;
    int len = 0;
    int status = 0;

    run = all ? tagged(lib, all, &nb) : NULL;
    for (int i = 0; run && i < nb && status == 0; i += len) {
        len = 1;
        while (i + len < nb && strcmp(run[i]->core, run[i + len]->core) == 0)
            len++;
        status = album_find(lib, &list, run + i, len);
    }
    if (run && status == 0) {
        album_order(lib, list);
        albums_free(lib->albums);
        lib->albums = list;
    } else
        albums_free(list);
    free(run);
    free(all);
}
