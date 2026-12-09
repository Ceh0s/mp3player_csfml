/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** tier of a tournament (S, A, B, C, D) and who comes to it: each tier
** invites a band of the ranking (parts of it, so it follows the size of
** the list; D = the rest of it), widened around its middle when it is
** too narrow for the players wanted; the players are drawn at random,
** most of them in the band, a few just above it (a big name who comes
** anyway) or just under it, less and less the further they are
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

    /* the band holds at least TIER_ROOM times the players wanted */
    #define TIER_ROOM 1.25
    /* weight out of the band: e^(-TIER_FALL * distance / players wanted) */
    #define TIER_FALL 5.0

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
** band[0] .. band[1] - 1 : the ranks invited by the tier, out of nb,
** widened around its middle to hold TIER_ROOM times wanted
*/
static void band_of(int tier, int nb, int wanted, int *band)
{
    tour_tier_t const *t = &tiers[tier >= 0 && tier <= NB_TOUR_TIERS
        ? tier : 0];
    double low = t->low * nb;
    double high = t->high * nb;
    double middle = (low + high) / 2;
    double room = TIER_ROOM * wanted;

    if (high - low < room) {
        low = middle - room / 2;
        high = middle + room / 2;
    }
    if (high > nb) {
        low -= high - nb;
        high = nb;
    }
    if (low < 0) {
        high -= low;
        low = 0;
    }
    band[0] = lround(low);
    band[1] = high > nb ? nb : lround(high);
}

static double weight(int i, int const *band, int wanted)
{
    if (i < band[0])
        return exp(-TIER_FALL * (band[0] - i) / wanted);
    if (i >= band[1])
        return exp(-TIER_FALL * (i - band[1] + 1) / wanted);
    return 1.0;
}

/*
** one player drawn among those not taken yet, by their weights
*/
static int draw_one(double const *weights, char const *out, int nb)
{
    double total = 0;
    double r = 0;
    int last = -1;

    for (int i = 0; i < nb; i++)
        total += out[i] ? 0 : weights[i];
    r = rand() / (RAND_MAX + 1.0) * total;
    for (int i = 0; i < nb; i++) {
        if (out[i])
            continue;
        last = i;
        r -= weights[i];
        if (r < 0)
            return i;
    }
    return last;
}

/*
** out[i] = 1 for the players who come, out of nb sorted from the best;
** returns how many come
*/
int tier_pick(int tier, int nb, int wanted, char *out)
{
    double *weights = malloc((nb + 1) * sizeof(double));
    int band[2];
    int got = 0;
    int i = 0;

    memset(out, 0, nb);
    if (wanted > nb)
        wanted = nb;
    if (!weights || wanted <= 0) {
        free(weights);
        return 0;
    }
    band_of(tier, nb, wanted, band);
    for (i = 0; i < nb; i++)
        weights[i] = weight(i, band, wanted);
    for (; got < wanted; got++) {
        i = draw_one(weights, out, nb);
        if (i < 0)
            break;
        out[i] = 1;
    }
    free(weights);
    return got;
}
