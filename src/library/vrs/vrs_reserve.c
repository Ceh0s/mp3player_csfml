/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** reserve of the VRS: the members of a playlist (its present songs, or
** their artists) that the VRS of today does not know come in it at
** VRS_LOW points, the start of a player without results, so that the
** tournaments drawn from the VRS can still invite them
*/

#include "mp3player.h"

/*
** a player of the reserve, without any result
*/
static vrs_t reserve_player(int id)
{
    vrs_t player = {0};

    player.id = id;
    player.seed = VRS_LOW;
    player.points = VRS_LOW;
    player.elo = -1;
    return player;
}

/*
** vrs : the VRS of today (nb players, sorted by points), made bigger;
** nothing without a VRS yet (no tournament of the kind finished);
** returns its new number of players, nb if nothing changed
*/
int vrs_reserve(library_t *lib, elo_kind_t kind, vrs_t **vrs, int nb)
{
    int id = lib->settings.vrs_reserve;
    arena_t arena = {kind, -id, CAT_ALL};
    pool_t pool = {NULL, 0};
    vrs_t *bigger = NULL;
    int total = nb;

    if (nb <= 0 || id <= 0 || !playlist_by_id(lib, id)
        || pool_build(lib, &arena, &pool) == 84)
        return nb;
    bigger = realloc(*vrs, (nb + pool.nb + 1) * sizeof(vrs_t));
    if (!bigger) {
        free(pool.items);
        return nb;
    }
    *vrs = bigger;
    for (int i = 0; i < pool.nb; i++)
        if (!vrs_find(bigger, nb, rank_id(&pool.items[i]))) {
            bigger[total] = reserve_player(rank_id(&pool.items[i]));
            total++;
        }
    free(pool.items);
    vrs_sort_places(bigger, total);
    return total;
}
