/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** what the albums are made from: each present song with its album tag
** (or the tag of a song merged into it), the tag cleaned, its main
** artists, and whether its title is the name of the album (a single)
*/

#include "mp3player.h"

static char const *own_name(song_t const *song)
{
    if (!song->album || song->album[0] == '\0')
        return NULL;
    return song->album;
}

static int present_index(library_t *lib, song_t const *song)
{
    for (int i = 0; i < lib->nb; i++)
        if (lib->present[i] == song)
            return i;
    return -1;
}

/*
** a clip merged into its version of YouTube Music gives it its tag
*/
static void alias_names(library_t *lib, album_song_t *all)
{
    song_t *to = NULL;
    int i = 0;

    for (song_t *song = lib->songs; song; song = song->next) {
        if (song->merged_into == 0 || !own_name(song))
            continue;
        to = song_resolve(lib, song);
        i = to && to->present ? present_index(lib, to) : -1;
        if (i >= 0 && !all[i].name)
            all[i].name = own_name(song);
    }
}

/*
** the cleaned tag, and whether the title (without its brackets and
** featurings) says the same: "All I Need (Extended Mix)" on the album
** "All I Need" is a single
*/
static void clean_names(album_song_t *as)
{
    char title[NAME_LEN];
    char prefix[NAME_LEN];

    dup_clean(as->name, as->core, NAME_LEN);
    if (as->core[0] == '\0') {
        as->name = NULL;
        return;
    }
    dup_core(song_title(as->song), title, prefix);
    as->single = strcmp(title, as->core) == 0;
}

/*
** the song of this id among those sorted by id (NULL if none)
*/
static album_song_t *by_id(album_song_t **sorted, int nb, int id)
{
    int low = 0;
    int high = nb - 1;
    int mid = 0;

    while (low <= high) {
        mid = (low + high) / 2;
        if (sorted[mid]->song->id == id)
            return sorted[mid];
        if (sorted[mid]->song->id < id)
            low = mid + 1;
        else
            high = mid - 1;
    }
    return NULL;
}

static int compare_ids(void const *a, void const *b)
{
    album_song_t const *first = *(album_song_t *const *)a;
    album_song_t const *second = *(album_song_t *const *)b;

    return (first->song->id > second->song->id)
        - (first->song->id < second->song->id);
}

static void main_artists(library_t *lib, album_song_t *all)
{
    album_song_t **sorted = malloc(sizeof(album_song_t *) * (lib->nb + 1));
    album_song_t *as = NULL;

    if (!sorted)
        return;
    for (int i = 0; i < lib->nb; i++)
        sorted[i] = &all[i];
    qsort(sorted, lib->nb, sizeof(album_song_t *), &compare_ids);
    for (link_t *link = lib->links; link; link = link->next) {
        if (link->role != ROLE_MAIN)
            continue;
        as = by_id(sorted, lib->nb, link->song_id);
        if (as && as->nb_artists < ALBUM_ARTISTS) {
            as->artists[as->nb_artists] = link->artist_id;
            as->nb_artists++;
        }
    }
    free(sorted);
}

/*
** one per present song, in the order of lib->present (NULL if the
** memory is full)
*/
album_song_t *album_songs(library_t *lib)
{
    album_song_t *all = calloc(lib->nb + 1, sizeof(album_song_t));

    if (!all)
        return NULL;
    for (int i = 0; i < lib->nb; i++) {
        all[i].song = lib->present[i];
        all[i].name = own_name(lib->present[i]);
        all[i].order = i;
    }
    alias_names(lib, all);
    for (int i = 0; i < lib->nb; i++)
        if (all[i].name)
            clean_names(&all[i]);
    main_artists(lib, all);
    return all;
}
