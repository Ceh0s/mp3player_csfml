/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** list of the songs or artists of the arena, best first: every one of
** the ranking, even without a battle (1500). Same Elo (rounded as it
** is shown) : the best % of victories first, then the most victories,
** then the order chosen by the user (ranking_order.c)
*/

#include "mp3player.h"
#include <math.h>

/*
** the best % of victories first (0 % without any battle)
*/
static int compare_ratio(rank_t const *first, rank_t const *second)
{
    double a = first->battles ? (double)first->wins / first->battles : 0;
    double b = second->battles ? (double)second->wins / second->battles : 0;

    return (a < b) - (a > b);
}

static int compare_ranks(void const *a, void const *b)
{
    ranked_t const *first = a;
    ranked_t const *second = b;
    long one = lround(first->rank.rating);
    long two = lround(second->rank.rating);
    int ratio = compare_ratio(&first->rank, &second->rank);

    if (one != two)
        return (one < two) - (one > two);
    if (ratio != 0)
        return ratio;
    if (first->rank.wins != second->rank.wins)
        return (first->rank.wins < second->rank.wins)
            - (first->rank.wins > second->rank.wins);
    return (first->tie > second->tie) - (first->tie < second->tie);
}

static void ranking_clear(ranking_t *ranking)
{
    free(ranking->ranks);
    free(ranking->order);
    free(ranking->tiers);
    ranking->ranks = NULL;
    ranking->order = NULL;
    ranking->tiers = NULL;
    ranking->nb = 0;
}

/*
** order : the songs in the order between ex aequo, ranks : best first
*/
static void fill(ranking_t *ranking, ranked_t *items, int nb)
{
    ranking->ranks = malloc(sizeof(rank_t) * (nb + 1));
    ranking->order = malloc(sizeof(rank_t) * (nb + 1));
    ranking->tiers = malloc(sizeof(int) * (nb + 1));
    if (!ranking->ranks || !ranking->order || !ranking->tiers) {
        ranking_clear(ranking);
        return;
    }
    for (int i = 0; i < nb; i++)
        ranking->order[i] = items[i].rank;
    qsort(items, nb, sizeof(ranked_t), &compare_ranks);
    for (int i = 0; i < nb; i++)
        ranking->ranks[i] = items[i].rank;
    ranking->nb = nb;
    ranking_assign_tiers(ranking);
}

/*
** scored : 1 if the pool already holds the scores (elo_mean.c)
*/
static void score_pool(app_t *app, pool_t const *pool, int scored)
{
    ranked_t *items = malloc(sizeof(ranked_t) * (pool->nb + 1));

    if (!items)
        return;
    for (int i = 0; i < pool->nb; i++) {
        items[i].rank = pool->items[i];
        if (!scored)
            elo_score(app->lib, &app->arena, &items[i].rank);
    }
    ranking_tie_keys(app, items, pool->nb);
    fill(app->ranking, items, pool->nb);
    free(items);
}

/*
** 1 if the artists are shown by the mean of their songs: no battle of
** their own, so neither history nor reset
*/
int ranking_mean(app_t const *app)
{
    return app->ranking_mean && app->arena.kind == KIND_ARTIST;
}

static int build_pool(app_t *app, pool_t *pool)
{
    if (ranking_mean(app))
        return elo_mean_pool(app->lib, &app->arena, pool);
    return pool_build(app->lib, &app->arena, pool);
}

void ranking_build(app_t *app)
{
    pool_t pool = {NULL, 0};

    ranking_clear(app->ranking);
    app->ranking->history_dirty = 1;
    app->ranking->undo_ask = 0;
    if (!board_by_id(app->lib, app->arena.board))
        app->arena.board = BOARD_GENERAL;
    if (ranking_mean(app) && app->ranking->tab == TAB_HISTORY)
        app->ranking->tab = TAB_BOARD;
    if (build_pool(app, &pool) == 84)
        return;
    score_pool(app, &pool, ranking_mean(app));
    free(pool.items);
}
