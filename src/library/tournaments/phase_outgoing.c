/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** players a phase sends to the next one (its qualified ones), read in
** its format: an elimination its winner or fmt.qualify, groups their
** first ones, a swiss with as many wins as losses half of its players
** (only likely when they are not a power of 2), a free bracket its
** winners going nowhere placed in the first ones; and the players of
** each phase of a template: its entrants plus the qualified of the
** phase before
*/

#include "mp3player.h"

/*
** groups sized as the engine does (the first ones one more when they
** are not even): the first ones of each
*/
static int groups_outgoing(format_t const *fmt, int nb)
{
    int base = nb / fmt->nb_groups;
    int extra = nb % fmt->nb_groups;
    int size = 0;
    int out = 0;

    for (int g = 0; g < fmt->nb_groups; g++) {
        size = base + (g < extra);
        out += fmt->advance < size ? fmt->advance : size;
    }
    return out;
}

static int custom_outgoing(format_t const *fmt)
{
    int *place = custom_places_new(fmt);
    int winners = 0;
    int out = 0;

    if (!place)
        return -1;
    for (int i = 0; i < 2 * fmt->nb_matches; i += 2)
        winners += place[i] > 0;
    for (int i = 0; i < 2 * fmt->nb_matches; i += 2)
        out += place[i] > 0 && place[i] <= winners;
    free(place);
    return out;
}

/*
** a phase (or a part of it) that is not cut; exact : 1 if it is sure, 0 if only likely (may be NULL); -1 if it is
** not known (a swiss with more wins than losses or the other way)
*/
int one_outgoing(format_t const *fmt, int nb, int *exact)
{
    format_t copy = *fmt;

    if (exact)
        *exact = 1;
    if (nb < 2)
        return 0;
    if (fmt->type == FMT_CUSTOM)
        return custom_outgoing(fmt);
    copy.matches = NULL;
    copy.nb_matches = 0;
    format_resolve(&copy, nb);
    if (copy.type == FMT_SINGLE || copy.type == FMT_DOUBLE)
        return copy.qualify > 1 ? copy.qualify : 1;
    if (copy.type == FMT_GROUPS)
        return groups_outgoing(&copy, nb);
    if (copy.wins != copy.losses)
        return -1;
    if (exact)
        *exact = (nb & (nb - 1)) == 0;
    return nb / 2;
}

/*
** the same for the whole phase: the sum of its parts if it is cut into
** several ones (stage_split.c)
*/
int phase_outgoing(format_t const *fmt, int nb, int *exact)
{
    int count = split_count(fmt, nb);
    format_t copy = *fmt;
    int sure = 1;
    int part = 0;
    int out = 0;

    if (count <= 1)
        return one_outgoing(fmt, nb, exact);
    split_resolve(&copy, nb);
    if (exact)
        *exact = 1;
    for (int p = 0; p < count; p++) {
        part = one_outgoing(&copy, nb / count + (p < nb % count), &sure);
        if (part < 0)
            return -1;
        out += part;
        if (exact)
            *exact = *exact && sure;
    }
    return out;
}

/*
** players[k] : players of the phase k (-1 if not known), exact[k] : 1 if
** sure; returns the first phase with less than 2 players, -1 if none
*/
int plan_sizes(tplan_t const *plan, int *players, int *exact)
{
    int before = 0;
    int sure = 1;
    int short_at = -1;
    int one = 1;

    for (int k = 0; k < plan->nb_phases; k++) {
        players[k] = before < 0 ? -1 : plan->phases[k].entrants + before;
        exact[k] = sure;
        if (players[k] >= 0 && players[k] < 2 && short_at < 0)
            short_at = k;
        before = players[k] < 0 ? -1
            : phase_outgoing(&plan->phases[k].fmt, players[k], &one);
        sure = sure && one;
    }
    return short_at;
}
