/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** ranking of the artists made from their songs (rankings screen, "Moy.
** des titres"): the mean of the scores of their songs with at least one
** battle in the arena (ranking and category, TOTAL included), all roles;
** 1500 and no battle if none of them was voted
*/

#include "mp3player.h"

/*
** index of the song in the pool of the songs, -1 if not in it
*/
static int song_index(pool_t const *songs, song_t const *song)
{
    for (int i = 0; i < songs->nb; i++)
        if (songs->items[i].song == song)
            return i;
    return -1;
}

/*
** seen : one per song of the pool, a song linked twice to the artist
** (two roles, or a merged song) counts once; out->songs : its songs
** of the ranking, out->voted : those with a battle, which make the mean
*/
static void artist_mean(library_t *lib, pool_t const *songs, int *seen,
    rank_t *out)
{
    double sum = 0;
    int nb = 0;
    int i = 0;

    memset(seen, 0, sizeof(int) * (songs->nb + 1));
    for (link_t *link = lib->links; link; link = link->next) {
        if (link->artist_id != out->artist->id)
            continue;
        i = song_index(songs, song_resolve(lib,
            song_by_id(lib, link->song_id)));
        if (i < 0 || seen[i])
            continue;
        seen[i] = 1;
        out->songs++;
        if (songs->items[i].battles == 0)
            continue;
        out->voted++;
        sum += songs->items[i].rating;
        out->battles += songs->items[i].battles;
        out->wins += songs->items[i].wins;
        nb++;
    }
    out->rating = nb > 0 ? sum / nb : ELO_START;
}

static void score_artists(library_t *lib, pool_t const *songs, pool_t *pool)
{
    int *seen = malloc(sizeof(int) * (songs->nb + 1));

    if (!seen) {
        free(pool->items);
        pool->items = NULL;
        pool->nb = 0;
        return;
    }
    for (int i = 0; i < pool->nb; i++) {
        pool->items[i].rating = 0;
        pool->items[i].battles = 0;
        pool->items[i].wins = 0;
        pool->items[i].voted = 0;
        pool->items[i].songs = 0;
        artist_mean(lib, songs, seen, &pool->items[i]);
    }
    free(seen);
}

/*
** fills pool with the artists of the ranking and their scores (items to
** free), returns 84 on error
*/
int elo_mean_pool(library_t *lib, arena_t const *arena, pool_t *pool)
{
    arena_t song_arena = {KIND_SONG, arena->board, arena->category};
    arena_t artist_arena = {KIND_ARTIST, arena->board, arena->category};
    pool_t songs = {NULL, 0};

    pool->items = NULL;
    pool->nb = 0;
    if (pool_build(lib, &song_arena, &songs) == 84)
        return 84;
    for (int i = 0; i < songs.nb; i++)
        elo_score(lib, &song_arena, &songs.items[i]);
    if (pool_build(lib, &artist_arena, pool) != 84)
        score_artists(lib, &songs, pool);
    free(songs.items);
    return pool->items ? 0 : 84;
}
