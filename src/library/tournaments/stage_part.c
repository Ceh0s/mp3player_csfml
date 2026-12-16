/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** parts of a phase that may be simulated on their own: the upper or the
** lower bracket of a double elimination (its finals in neither), a
** group, a record of a swiss round (the ones playable now), the brackets
** of a free one that has lower ones, a whole part of a phase cut into
** several ones (stage_split.c); none in a single elimination
*/

#include "mp3player.h"

/*
** the part of the match m[index]: PART_UPPER / PART_LOWER, the group + 1,
** the record (wins * 64 + losses + 1) in swiss; 0 if none
*/
int stage_part(stage_t const *st, int index)
{
    tmatch_t const *m = &st->m[index];

    if (st->nb_parts > 0)
        return m->part + 1;
    if (st->fmt.type == FMT_DOUBLE) {
        if (m->round < st->rounds)
            return PART_UPPER;
        return m->round < 3 * st->rounds - 2 ? PART_LOWER : 0;
    }
    if (st->fmt.type == FMT_CUSTOM && st->lower_y[1] > 0)
        return PART_UPPER + st->fmt.matches[index].lower;
    if (st->fmt.type == FMT_GROUPS)
        return m->round + 1;
    if (st->fmt.type == FMT_SWISS)
        return m->record[0] * 64 + m->record[1] + 1;
    return 0;
}

/*
** swiss: by round (wins + losses), then the most wins first
*/
static int part_before(stage_t const *st, int a, int b)
{
    int wins[2] = {(a - 1) / 64, (b - 1) / 64};
    int losses[2] = {(a - 1) % 64, (b - 1) % 64};

    if (st->fmt.type != FMT_SWISS || st->nb_parts > 0)
        return a < b;
    if (wins[0] + losses[0] != wins[1] + losses[1])
        return wins[0] + losses[0] < wins[1] + losses[1];
    return wins[0] > wins[1];
}

static int known(int const *parts, int nb, int part)
{
    for (int i = 0; i < nb; i++)
        if (parts[i] == part)
            return 1;
    return 0;
}

/*
** parts offered (out : room for st->nb + 2): both brackets of a double
** elimination, else the groups or records with a match to play, in
** their order; returns their number
*/
int stage_parts(stage_t const *st, int *out)
{
    int nb = 0;
    int part = 0;
    int at = 0;

    if (st->fmt.type == FMT_DOUBLE && st->nb_parts == 0) {
        out[0] = PART_UPPER;
        out[1] = PART_LOWER;
        return st->rounds > 1 ? 2 : 0;
    }
    for (int i = 0; i < st->nb; i++) {
        part = stage_playable(st, i) ? stage_part(st, i) : 0;
        if (part == 0 || known(out, nb, part))
            continue;
        at = nb;
        while (at > 0 && part_before(st, part, out[at - 1])) {
            out[at] = out[at - 1];
            at--;
        }
        out[at] = part;
        nb++;
    }
    return nb;
}

/*
** "Haut", "Bas", "Bas 2", "Groupe A", "Ronde 3 : 2-0" (buf : 64 bytes)
*/
void stage_part_name(stage_t const *st, int part, char *buf)
{
    char group[32];
    int wins = (part - 1) / 64;
    int losses = (part - 1) % 64;

    snprintf(buf, 64, "Tout");
    if (part <= 0)
        return;
    if (st->nb_parts > 0) {
        split_name(st, part - 1, buf);
        return;
    }
    if (st->fmt.type == FMT_DOUBLE || st->fmt.type == FMT_CUSTOM)
        snprintf(buf, 64, "%s", part == PART_UPPER ? "Haut" : "Bas");
    if (st->fmt.type == FMT_CUSTOM && part > PART_LOWER)
        snprintf(buf, 64, "Bas %d", part - PART_UPPER);
    if (st->fmt.type == FMT_GROUPS) {
        group_name(part - 1, group);
        snprintf(buf, 64, "%s", group);
    }
    if (st->fmt.type == FMT_SWISS)
        snprintf(buf, 64, "Ronde %d : %d-%d", wins + losses + 1, wins,
            losses);
}

/*
** the next match of the part (column, then height), as stage_next for
** PART_ALL; -1 if none
*/
int stage_next_part(stage_t const *st, int part)
{
    int best = -1;
    tmatch_t const *m = NULL;

    if (part == PART_ALL)
        return stage_next(st);
    for (int i = 0; i < st->nb; i++) {
        if (!stage_playable(st, i) || stage_part(st, i) != part)
            continue;
        m = &st->m[i];
        if (best < 0 || m->col < st->m[best].col
            || (m->col == st->m[best].col && m->y < st->m[best].y))
            best = i;
    }
    return best;
}

/*
** the part itself while it has a match to play, else the next one that
** has one (the first one after the last), PART_ALL if none
*/
int stage_part_follow(stage_t const *st, int part)
{
    int *parts = NULL;
    int nb = 0;
    int first = PART_ALL;
    int after = PART_ALL;

    if (part == PART_ALL || stage_next_part(st, part) >= 0)
        return part;
    parts = malloc((st->nb + 2) * sizeof(int));
    if (!parts)
        return PART_ALL;
    nb = stage_parts(st, parts);
    for (int i = 0; i < nb; i++) {
        if (stage_next_part(st, parts[i]) < 0)
            continue;
        if (first == PART_ALL)
            first = parts[i];
        if (after == PART_ALL && part_before(st, part, parts[i]))
            after = parts[i];
    }
    free(parts);
    return after != PART_ALL ? after : first;
}
