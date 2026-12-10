/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** from the results of a phase to the seeds of the next one: each player
** has an origin ("A2" : second of the group or of the part A, "3e" when
** the phase is not cut, "Entrant 1" : comes in at this phase); they are
** put in the order of the seeds by the standings, by group (A1 B1 C1 A2
** B2...) or by a list made by hand; done with the real results, or with
** those expected from the format before the phase is played
*/

#include "mp3player.h"

/*
** the list made by hand becomes a copy of list; returns 84 if the memory
** is missing (the old one is kept)
*/
int placement_set(plan_phase_t *ph, origin_t const *list, int nb)
{
    origin_t *copy = NULL;

    if (nb > 0) {
        copy = malloc(nb * sizeof(origin_t));
        if (!copy)
            return 84;
        memcpy(copy, list, nb * sizeof(origin_t));
    }
    free(ph->hand);
    ph->hand = copy;
    ph->nb_hand = nb;
    return 0;
}

/*
** "A2", "27-2" after the Z, "3e" from a phase that is not cut,
** "Entrant 1", "" if it is not known (buf : 32 bytes)
*/
void origin_text(origin_t const *origin, int blocks, char *buf)
{
    buf[0] = '\0';
    if (origin->from == ORIGIN_ENTRANT)
        snprintf(buf, 32, "Entrant %d", origin->pos);
    else if (origin->from >= 0 && blocks <= 1)
        snprintf(buf, 32, "%d%s", origin->pos, origin->pos == 1 ? "er" : "e");
    else if (origin->from >= 26)
        snprintf(buf, 32, "%d-%d", origin->from + 1, origin->pos);
    else if (origin->from >= 0)
        snprintf(buf, 32, "%c%d", 'A' + origin->from, origin->pos);
}

/*
** groups of a phase of nb players, or parts it is cut into (1 if none)
*/
int phase_blocks(format_t const *fmt, int nb)
{
    format_t copy = *fmt;

    if (fmt->type != FMT_GROUPS)
        return split_count(fmt, nb);
    format_resolve(&copy, nb);
    return copy.nb_groups;
}

/*
** block[seed] and line[seed] of every player, in the order of the
** standings of its block
*/
static void read_blocks(stage_t const *st, int *block, int *line)
{
    tgroup_t const *group = NULL;
    stage_t const *part = NULL;
    int seed = 0;

    for (int i = 0; i < st->nb_players; i++) {
        block[st->rank[i].seed] = 0;
        line[st->rank[i].seed] = i;
    }
    for (int g = 0; g < st->nb_groups; g++) {
        group = &st->groups[g];
        for (int k = 0; k < group->nb; k++) {
            block[st->places[group->first + k]] = g;
            line[st->places[group->first + k]] = k;
        }
    }
    for (int p = 0; p < st->nb_parts; p++) {
        part = &st->parts[p];
        for (int i = 0; i < part->nb_players; i++) {
            seed = st->places[part->first_seed + part->rank[i].seed];
            block[seed] = p;
            line[seed] = i;
        }
    }
}

/*
** by group, then by line (the qualified ones first); id : the index in the
** standings
*/
static int by_line(void const *a, void const *b)
{
    origin_t const *left = a;
    origin_t const *right = b;

    if (left->from != right->from)
        return left->from - right->from;
    return left->pos - right->pos;
}

/*
** list[i] = origin of the player st->rank[i] (room for nb_players) once
** the phase is played; returns 84 if the memory is missing
*/
int stage_origins(stage_t const *st, origin_t *list)
{
    int nb = st->nb_players;
    int *block = malloc((2 * nb + 1) * sizeof(int));
    origin_t *sorted = malloc((nb + 1) * sizeof(origin_t));
    int pos = 0;

    if (!block || !sorted) {
        free(block);
        free(sorted);
        return 84;
    }
    read_blocks(st, block, block + nb);
    for (int i = 0; i < nb; i++)
        sorted[i] = (origin_t){block[st->rank[i].seed], block[nb
            + st->rank[i].seed] + (st->rank[i].out == 2 ? 0 : nb), i};
    qsort(sorted, nb, sizeof(origin_t), &by_line);
    for (int i = 0; i < nb; i++) {
        pos = i > 0 && sorted[i].from == sorted[i - 1].from ? pos + 1 : 1;
        list[sorted[i].id] = (origin_t){sorted[i].from, pos,
            st->rank[sorted[i].id].id};
    }
    free(block);
    free(sorted);
    return 0;
}

/*
** those who come in, then the first of each group, the second ones...
*/
static int by_group(void const *a, void const *b)
{
    origin_t const *left = a;
    origin_t const *right = b;

    if ((left->from == ORIGIN_ENTRANT) != (right->from == ORIGIN_ENTRANT))
        return left->from == ORIGIN_ENTRANT ? -1 : 1;
    if (left->pos != right->pos)
        return left->pos - right->pos;
    return left->from - right->from;
}

/*
** the origins of the list made by hand first (one that does not exist is
** passed over), then those it does not have, by group
*/
static void by_hand(plan_phase_t const *ph, origins_t *origins)
{
    origin_t *sorted = malloc((origins->nb + 1) * sizeof(origin_t));
    char *taken = calloc(origins->nb + 1, 1);
    origin_t const *found = NULL;
    int nb = 0;

    for (int i = 0; sorted && taken && i < ph->nb_hand; i++) {
        found = bsearch(&ph->hand[i], origins->list, origins->nb,
            sizeof(origin_t), &by_group);
        if (!found || taken[found - origins->list])
            continue;
        taken[found - origins->list] = 1;
        sorted[nb++] = *found;
    }
    for (int i = 0; sorted && taken && i < origins->nb; i++)
        if (!taken[i])
            sorted[nb++] = origins->list[i];
    if (nb > 0)
        memcpy(origins->list, sorted, nb * sizeof(origin_t));
    free(sorted);
    free(taken);
}

/*
** origins (those who come in, then the standings) put in the order of the
** seeds of the phase
*/
void placement_order(plan_phase_t const *ph, origins_t *origins)
{
    if (ph->placement == PLACE_RANK || origins->nb < 2)
        return;
    qsort(origins->list, origins->nb, sizeof(origin_t), &by_group);
    if (ph->placement == PLACE_HAND)
        by_hand(ph, origins);
}

/*
** the nb players who come in and those qualified by st (the phase before,
** played), in the order of the seeds of ph; out->list is to free; returns
** 84 if the memory is missing
*/
int placement_real(plan_phase_t const *ph, stage_t const *st,
    int const *entrants, int nb, origins_t *out)
{
    origin_t *all = malloc((st->nb_players + 1) * sizeof(origin_t));

    out->nb = 0;
    out->blocks = st->nb_groups > 0 ? st->nb_groups : st->nb_parts;
    out->list = malloc((nb + st->nb_players + 1) * sizeof(origin_t));
    if (!all || !out->list || stage_origins(st, all) == 84) {
        free(all);
        return 84;
    }
    for (int i = 0; i < nb; i++)
        out->list[out->nb++] = (origin_t){ORIGIN_ENTRANT, i + 1,
            entrants[i]};
    for (int i = 0; i < st->nb_players; i++)
        if (st->rank[i].out == 2)
            out->list[out->nb++] = all[i];
    free(all);
    placement_order(ph, out);
    return 0;
}

/*
** players qualified by the block b of a phase of nb players cut into
** blocks (the first ones have one player more when they are not even in
** a phase cut into parts, as in groups: the snake deals them by line)
*/
static int block_out(format_t const *fmt, int nb, int blocks, int b)
{
    int size = 0;

    for (int i = nb - nb % blocks; i < nb; i++)
        size += snake_group(i, blocks) == b;
    size += nb / blocks;
    if (fmt->type == FMT_GROUPS)
        return fmt->advance < size ? fmt->advance : size;
    return one_outgoing(fmt, size, NULL);
}

/*
** the same before the phase before (format, nb players) is played: the
** results its format should give; by the standings, what comes out of
** several blocks is not known (ORIGIN_ANY); before = NULL : no phase
** before; returns 84 if they cannot be known
*/
int placement_expected(plan_phase_t const *ph, format_t const *before,
    int nb, origins_t *out)
{
    int blocks = before && nb >= 2 ? phase_blocks(before, nb) : 0;
    format_t copy = {0};
    int any = ph->placement == PLACE_RANK && blocks > 1;
    int count = 0;

    out->nb = 0;
    out->blocks = blocks;
    out->list = malloc((ph->entrants + (nb > 0 ? nb : 0) + 1)
        * sizeof(origin_t));
    if (!out->list || nb < 0)
        return 84;
    for (int i = 0; i < ph->entrants; i++)
        out->list[out->nb++] = (origin_t){ORIGIN_ENTRANT, i + 1,
            TOURNEY_TBD};
    if (blocks > 0) {
        copy = *before;
        split_resolve(&copy, nb);
    }
    for (int b = 0; b < blocks; b++) {
        count = block_out(&copy, nb, blocks, b);
        if (count < 0)
            return 84;
        for (int k = 1; k <= count && out->nb < ph->entrants + nb; k++)
            out->list[out->nb++] = (origin_t){any ? ORIGIN_ANY : b, k,
                TOURNEY_TBD};
    }
    placement_order(ph, out);
    return 0;
}
