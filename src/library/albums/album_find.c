/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the albums among the songs of a same tag: those sharing a main artist
** are grouped; a group of two songs or more is an album, unless every
** title is the name of the album (a single and its versions); the
** songs left alone whose title is not that name, if they are two or
** more, are a compilation (several artists)
*/

#include "mp3player.h"

static int root(album_song_t **run, int i)
{
    while (run[i]->group != i)
        i = run[i]->group;
    return i;
}

static int share_artist(album_song_t const *a, album_song_t const *b)
{
    for (int i = 0; i < a->nb_artists; i++)
        for (int j = 0; j < b->nb_artists; j++)
            if (a->artists[i] == b->artists[j])
                return 1;
    return 0;
}

static void group_songs(album_song_t **run, int nb)
{
    int first = 0;
    int second = 0;

    for (int i = 0; i < nb; i++)
        run[i]->group = i;
    for (int i = 0; i < nb; i++)
        for (int j = i + 1; j < nb; j++) {
            if (!share_artist(run[i], run[j]))
                continue;
            first = root(run, i);
            second = root(run, j);
            if (first != second)
                run[second > first ? second : first]->group =
                    second > first ? first : second;
        }
}

/*
** the songs of the group of run[head], in the order of the run
*/
static int members_of(album_song_t **run, int nb, int head,
    album_song_t **out)
{
    int count = 0;

    for (int i = 0; i < nb; i++)
        if (root(run, i) == head) {
            out[count] = run[i];
            count++;
        }
    return count;
}

static int has_artist(album_song_t const *song, int artist)
{
    for (int i = 0; i < song->nb_artists; i++)
        if (song->artists[i] == artist)
            return 1;
    return 0;
}

/*
** the main artist found on most of the songs
*/
static int main_artist(album_song_t **songs, int nb)
{
    int best = 0;
    int best_count = 0;
    int count = 0;

    for (int i = 0; i < nb; i++)
        for (int a = 0; a < songs[i]->nb_artists; a++) {
            count = 0;
            for (int j = 0; j < nb; j++)
                count += has_artist(songs[j], songs[i]->artists[a]);
            if (count > best_count) {
                best = songs[i]->artists[a];
                best_count = count;
            }
        }
    return best;
}

static int all_singles(album_song_t **songs, int nb)
{
    for (int i = 0; i < nb; i++)
        if (!songs[i]->single)
            return 0;
    return 1;
}

/*
** the songs alone in their group and not named like the album
*/
static int loners(album_song_t **run, int nb, album_song_t **out,
    album_song_t **tmp)
{
    int count = 0;

    for (int i = 0; i < nb; i++)
        if (!run[i]->single && members_of(run, nb, root(run, i), tmp) == 1) {
            out[count] = run[i];
            count++;
        }
    return count;
}

/*
** run : the songs of one tag (nb of them); returns 84 if the memory is
** full
*/
int album_find(library_t *lib, album_t **list, album_song_t **run, int nb)
{
    album_song_t **songs = malloc(sizeof(album_song_t *) * nb * 2);
    int count = 0;
    int status = 0;

    if (!songs)
        return 84;
    group_songs(run, nb);
    for (int i = 0; i < nb && status == 0; i++) {
        if (root(run, i) != i)
            continue;
        count = members_of(run, nb, i, songs);
        if (count >= 2 && !all_singles(songs, count))
            status = album_add(lib, list, songs, count,
                main_artist(songs, count));
    }
    count = loners(run, nb, songs, songs + nb);
    if (count >= 2 && status == 0)
        status = album_add(lib, list, songs, count, 0);
    free(songs);
    return status;
}
