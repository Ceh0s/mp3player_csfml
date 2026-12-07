/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** invitations by the VRS (or the mixed ranking, by which it is then
** sorted): with no region, its wanted first players;
** with regions (rankings or playlists), each one gets a quota of the
** places from its strength (the points of its wanted best members),
** never more than its members, then invites its best players not
** invited yet, the strongest region first (a player of two regions
** counts for the first one); places left go to the best ones left
*/

#include "mp3player.h"

static int by_int(void const *a, void const *b)
{
    return (*(int const *)a > *(int const *)b)
        - (*(int const *)a < *(int const *)b);
}

/*
** in[i] = 1 if the player i of the VRS is a member of the ranking;
** returns their number
*/
static int members(library_t *lib, vrs_invite_t const *inv, int board,
    char *in)
{
    arena_t arena = {inv->kind, board, CAT_ALL};
    pool_t pool = {NULL, 0};
    int *ids = NULL;
    int nb = 0;

    pool_build(lib, &arena, &pool);
    ids = malloc((pool.nb + 1) * sizeof(int));
    for (int i = 0; ids && i < pool.nb; i++)
        ids[i] = rank_id(&pool.items[i]);
    if (ids)
        qsort(ids, pool.nb, sizeof(int), &by_int);
    for (int i = 0; ids && i < inv->nb_vrs; i++) {
        in[i] = bsearch(&inv->vrs[i].id, ids, pool.nb, sizeof(int),
            &by_int) != NULL;
        nb += in[i];
    }
    free(ids);
    free(pool.items);
    return nb;
}

/*
** the points of the wanted best members (their mixed scores if the
** players are sorted by them)
*/
static double strength(vrs_invite_t const *inv, char const *in)
{
    double sum = 0;
    int nb = 0;

    for (int i = 0; i < inv->nb_vrs && nb < inv->wanted; i++)
        if (in[i]) {
            sum += inv->mixed ? inv->vrs[i].mixed : inv->vrs[i].points;
            nb++;
        }
    return sum;
}

/*
** one place after the other to the region furthest under its share
** (wanted * strength / all of them) that still has members left
*/
static void share_places(vrs_invite_t *inv, double const *power,
    int const *count)
{
    double all = 0;
    double share = 0;
    double best_gap = 0;
    int best = 0;

    for (int r = 0; r < inv->nb_regions; r++)
        all += power[r];
    for (int seat = 0; seat < inv->wanted; seat++) {
        best = -1;
        for (int r = 0; r < inv->nb_regions; r++) {
            share = all > 0 ? inv->wanted * power[r] / all
                : (double)inv->wanted / inv->nb_regions;
            if (inv->quotas[r] < count[r] && (best < 0
                || share - inv->quotas[r] > best_gap)) {
                best = r;
                best_gap = share - inv->quotas[r];
            }
        }
        if (best < 0)
            return;
        inv->quotas[best]++;
    }
}

/*
** the regions from the strongest one invite their best members
*/
static void invite_regions(vrs_invite_t *inv, char const *in,
    double const *power)
{
    char *done = calloc(inv->nb_regions + 1, 1);
    int r = 0;
    int taken = 0;

    for (int step = 0; done && step < inv->nb_regions; step++) {
        r = -1;
        for (int k = 0; k < inv->nb_regions; k++)
            if (!done[k] && (r < 0 || power[k] > power[r]))
                r = k;
        done[r] = 1;
        taken = 0;
        for (int i = 0; i < inv->nb_vrs && taken < inv->quotas[r]; i++)
            if (in[r * inv->nb_vrs + i] && !inv->invited[i]) {
                inv->invited[i] = 1;
                inv->region_of[i] = inv->regions[r];
                taken++;
            }
    }
    free(done);
}

static void fill_left(vrs_invite_t *inv)
{
    int nb = 0;

    for (int i = 0; i < inv->nb_vrs; i++)
        nb += inv->invited[i];
    for (int i = 0; i < inv->nb_vrs && nb < inv->wanted; i++)
        if (!inv->invited[i]) {
            inv->invited[i] = 1;
            nb++;
        }
}

int vrs_invite(library_t *lib, vrs_invite_t *inv)
{
    char *in = calloc((size_t)inv->nb_regions * inv->nb_vrs + 1, 1);
    double power[MAX_REGIONS];
    int count[MAX_REGIONS];

    if (!in)
        return 84;
    memset(inv->quotas, 0, sizeof(inv->quotas));
    for (int i = 0; i < inv->nb_vrs; i++) {
        inv->invited[i] = 0;
        inv->region_of[i] = REGION_NONE;
    }
    for (int r = 0; r < inv->nb_regions && r < MAX_REGIONS; r++) {
        count[r] = members(lib, inv, inv->regions[r], in + r * inv->nb_vrs);
        power[r] = strength(inv, in + r * inv->nb_vrs);
    }
    share_places(inv, power, count);
    invite_regions(inv, in, power);
    fill_left(inv);
    free(in);
    return 0;
}
