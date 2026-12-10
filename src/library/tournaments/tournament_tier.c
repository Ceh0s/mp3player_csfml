/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** tier of a tournament (S, A, B, C, D) and who comes to it: each tier
** aims at as many ranks as players wanted, around the middle of its band
** of the ranking (parts of it, so it follows the size of the list); a
** player in the middle of them almost always comes, one time out of two
** at their edge, hardly ever further than a quarter of them outside
*/

#include <math.h>
#include "mp3player.h"

static const tour_tier_t tiers[NB_TOUR_TIERS + 1] = {
    {"", 0, 0.10},
    {"S", 0, 0.10},
    {"A", 0.05, 0.25},
    {"B", 0.15, 0.45},
    {"C", 0.35, 0.70},
    {"D", 0.60, 1.00}
};

    /* how blurred the edges are, in parts of the players wanted */
    #define TIER_BLUR 0.15

typedef struct tier_draw_s {
    double key;
    int rank;
} tier_draw_t;

/*
** "S", "A"..., "" without a tier
*/
char const *tier_name(int tier)
{
    return tier >= 1 && tier <= NB_TOUR_TIERS ? tiers[tier].name : "";
}

/*
** "Tier S   -   " before the line of a tournament, "" without a tier
*/
char const *tier_prefix(int tier)
{
    static char const *const prefixes[NB_TOUR_TIERS + 1] = {"",
        "Tier S   -   ", "Tier A   -   ", "Tier B   -   ", "Tier C   -   ",
        "Tier D   -   "};

    return tier >= 1 && tier <= NB_TOUR_TIERS ? prefixes[tier] : "";
}

/*
** the first rank aimed at: the best one for a band starting at the top
** (S), else wanted ranks around the middle of the band
** (wanted at most nb: they always fit in the list)
*/
static int first_rank(int tier, int nb, int wanted)
{
    tour_tier_t const *t = &tiers[tier >= 0 && tier <= NB_TOUR_TIERS
        ? tier : 0];
    int first = lround((t->low + t->high) / 2 * nb - wanted / 2.0);

    if (first > nb - wanted)
        first = nb - wanted;
    return first < 0 || t->low <= 0 ? 0 : first;
}

/*
** how far the rank i is out of the ranks aimed at (under 0 inside them);
** an edge at the top or the bottom of the list puts nobody out
*/
static double outside(int i, int first, int nb, int wanted)
{
    double above = first > 0 ? first - i - 0.5 : -wanted;
    double under = first + wanted < nb ? i + 0.5 - first - wanted : -wanted;

    return above > under ? above : under;
}

/*
** luck of a player (logistic): the chance to come falls smoothly around
** the edges
*/
double tier_luck(void)
{
    double r = (rand() + 0.5) / (RAND_MAX + 1.0);

    return log(r / (1 - r));
}

static int by_key(void const *a, void const *b)
{
    double left = ((tier_draw_t const *)a)->key;
    double right = ((tier_draw_t const *)b)->key;

    return (left > right) - (left < right);
}

/*
** out[i] = 1 for the players who come, out of size[0] sorted from the
** best: the size[1] least outside, with their luck; returns how many come
*/
int tier_pick(int tier, int const *size, double const *luck, char *out)
{
    int nb = size[0];
    int wanted = size[1];
    tier_draw_t *draws = malloc((nb + 1) * sizeof(tier_draw_t));
    int first = 0;

    memset(out, 0, nb);
    if (wanted > nb)
        wanted = nb;
    if (!draws || wanted <= 0) {
        free(draws);
        return 0;
    }
    first = first_rank(tier, nb, wanted);
    for (int i = 0; i < nb; i++) {
        draws[i].rank = i;
        draws[i].key = outside(i, first, nb, wanted)
            + luck[i] * TIER_BLUR * wanted;
    }
    qsort(draws, nb, sizeof(tier_draw_t), &by_key);
    for (int i = 0; i < wanted; i++)
        out[draws[i].rank] = 1;
    free(draws);
    return wanted;
}
