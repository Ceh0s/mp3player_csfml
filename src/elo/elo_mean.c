/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** ranking of the artists made from their songs (rankings screen, "Moy.
** des titres"): the mean of the scores of their songs with at least one
** battle in the arena (ranking and category, TOTAL included), all roles;
** 1500 and no battle if none of them was voted.
** The mean is weighted so that one good song is not enough to be first:
** each song is brought nearer to the mean of the pool when it has few
** battles, and each artist starts with MEAN_PRIOR_SONGS songs at that mean
** (elo.h), which its own songs outweigh as they are more numerous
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
** mean : of the songs of the pool with a battle; battles : imagined
** battles of each song at that mean; seen : see artist_mean
*/
typedef struct mean_prior_s {
    double mean;
    double battles;
    int *seen;
} mean_prior_t;

static double pool_mean(pool_t const *songs)
{
    double sum = 0;
    int nb = 0;

    for (int i = 0; i < songs->nb; i++) {
        if (songs->items[i].battles == 0)
            continue;
        sum += songs->items[i].rating;
        nb++;
    }
    return nb > 0 ? sum / nb : ELO_START;
}

/*
** in TOTAL, the battles of a song are those of all the categories counted
*/
static double prior_battles(library_t *lib, arena_t const *arena)
{
    int nb = 0;

    if (arena->category != CAT_TOTAL)
        return MEAN_PRIOR_BATTLES;
    for (int i = 0; i < lib->nb_cats; i++)
        nb += category_rated(lib, i);
    return MEAN_PRIOR_BATTLES * (nb > 0 ? nb : 1);
}

/*
** score of a song brought nearer to the mean while it has few battles
*/
static double song_weighted(mean_prior_t const *prior, rank_t const *song)
{
    return (prior->battles * prior->mean + song->battles * song->rating)
        / (prior->battles + song->battles);
}

/*
** prior->seen : one per song of the pool, a song linked twice to the
** artist (two roles, or a merged song) counts once; out->songs : its songs
** of the ranking, out->voted : those with a battle, which make the mean
*/
static void artist_mean(library_t *lib, pool_t const *songs,
    mean_prior_t const *prior, rank_t *out)
{
    double sum = 0;
    int nb = 0;
    int i = 0;
    int *seen = prior->seen;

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
        sum += song_weighted(prior, &songs->items[i]);
        out->battles += songs->items[i].battles;
        out->wins += songs->items[i].wins;
        nb++;
    }
    out->rating = nb > 0 ? (MEAN_PRIOR_SONGS * prior->mean + sum)
        / (MEAN_PRIOR_SONGS + nb) : ELO_START;
}

static void score_artists(library_t *lib, arena_t const *arena,
    pool_t const *songs, pool_t *pool)
{
    mean_prior_t prior = {pool_mean(songs), prior_battles(lib, arena),
        malloc(sizeof(int) * (songs->nb + 1))};

    if (!prior.seen) {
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
        artist_mean(lib, songs, &prior, &pool->items[i]);
    }
    free(prior.seen);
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
        score_artists(lib, arena, &songs, pool);
    free(songs.items);
    return pool->items ? 0 : 84;
}
