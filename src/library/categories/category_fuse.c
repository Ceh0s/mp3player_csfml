/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** battles of a category given to another one (window of a category):
** copied (the source keeps them) or moved (the source starts again from
** zero), then the Elo are replayed; and the categories of the table
** removed by the author, taken out when categories.tsv is read
*/

#include "mp3player.h"

/*
** called once categories.tsv is read, before the board flaws, the stats
** set by hand and the Elo: nothing to write or replay
*/
void category_drop_gone(library_t *lib)
{
    for (int i = lib->nb_cats - 1; i > CAT_ALL; i--)
        if (lib->cats[i].def >= 0 && lib->cats[i].def < NB_BUILTIN
            && lib->builtin_gone[lib->cats[i].def])
            category_shift(lib, i);
}

/*
** src and dest : two different battle categories
*/
void category_merge_battles(library_t *lib, int src, int dest, int move)
{
    if (src == dest || src < 0 || dest < 0 || src >= lib->nb_cats
        || dest >= lib->nb_cats)
        return;
    if (move)
        db_category_rename(lib->cats[src].name, lib->cats[dest].name);
    else
        db_category_copy(lib->cats[src].name, lib->cats[dest].name);
    db_load_elo(lib);
}
