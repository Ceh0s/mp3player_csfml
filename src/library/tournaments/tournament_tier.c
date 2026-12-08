/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** tier of a tournament (S, A, B, C) and who comes to it: each tier aims
** at a part of the ranking (S its top, C its middle); the players from
** there accept most of the time, the better ones above it less and less
** the further they are (a tournament of a lower tier, as on CS); the
** tier is not used by the VRS
*/

#include <math.h>
#include "mp3player.h"

static const tour_tier_t tiers[NB_TOUR_TIERS + 1] = {
    {"", 0},
    {"S", 0},
    {"A", 0.10},
    {"B", 0.25},
    {"C", 0.50}
};

    #define TIER_ACCEPT 0.85
    #define TIER_FALL 4.0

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
        "Tier S   -   ", "Tier A   -   ", "Tier B   -   ", "Tier C   -   "};

    return tier >= 1 && tier <= NB_TOUR_TIERS ? prefixes[tier] : "";
}

/*
** chance that the player at the rank i comes: a player above the rank
** aimed at by the tier refuses more often the more tournaments of this
** size (wanted) it is above it
*/
static double accept(int i, int aim, int wanted)
{
    double above = (double)(aim - i) / wanted;

    if (i >= aim)
        return TIER_ACCEPT;
    return TIER_ACCEPT * exp(-TIER_FALL * above);
}

/*
** out[i] = 1 for the players who come, out of nb sorted from the best;
** the ones missing are taken after the rank aimed at, then above it;
** returns how many come
*/
int tier_pick(int tier, int nb, int wanted, char *out)
{
    int aim = tier >= 1 && tier <= NB_TOUR_TIERS ? tiers[tier].aim * nb : 0;
    int got = 0;

    if (wanted > nb)
        wanted = nb;
    if (aim > nb - wanted)
        aim = nb - wanted;
    for (int i = 0; i < nb; i++) {
        out[i] = got < wanted
            && rand() / (RAND_MAX + 1.0) < accept(i, aim, wanted);
        got += out[i];
    }
    for (int i = aim; i < nb && got < wanted; i++)
        if (!out[i]) {
            out[i] = 1;
            got++;
        }
    for (int i = aim - 1; i >= 0 && got < wanted; i--)
        if (!out[i]) {
            out[i] = 1;
            got++;
        }
    return got;
}
