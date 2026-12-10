/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** phase in groups, played again from its seeds and its games: the
** players dealt in snake (1 in A, 2 in B... then back), each one meets
** all the others of its group (circle method, a day after the other),
** the group is ordered by the tie-breakers (stage_rank.c), its first
** ones are qualified once all its matches are played; the members of
** the group g are places[first .. first + nb), then places[nb_players +
** seed] = index of the seed in the sorted standings
*/

#include "mp3player.h"

/*
** group of the seed i: A B C D then D C B A...
*/
int snake_group(int i, int groups)
{
    if (i / groups % 2 == 0)
        return i % groups;
    return groups - 1 - i % groups;
}

static int deal(stage_t *st, phase_t const *ph)
{
    int groups = st->fmt.nb_groups;
    int first = 0;

    if (stage_grow((void **)&st->groups, &st->cap_groups, groups,
            sizeof(tgroup_t)) == 84)
        return 84;
    st->nb_groups = groups;
    memset(st->groups, 0, groups * sizeof(tgroup_t));
    for (int i = 0; i < ph->nb_players; i++)
        st->groups[snake_group(i, groups)].nb++;
    for (int g = 0; g < groups; g++) {
        st->groups[g].first = first;
        first += st->groups[g].nb;
        st->groups[g].nb = 0;
    }
    for (int i = 0; i < ph->nb_players; i++) {
        first = snake_group(i, groups);
        st->places[st->groups[first].first + st->groups[first].nb] = i;
        st->groups[first].nb++;
    }
    return 0;
}

/*
** place of the player i on the day r of the circle (the first one
** stays, the others turn)
*/
static int circle(int i, int day, int even)
{
    if (i == 0)
        return 0;
    return 1 + (i - 1 + day) % (even - 1);
}

static void add_match(stage_t *st, phase_t const *ph, int *index,
    int const *at)
{
    tmatch_t *m = &st->m[*index];
    tgroup_t const *group = &st->groups[at[0]];

    for (int s = 0; s < 2; s++) {
        m->seeds[s] = st->places[group->first + at[1 + s]];
        m->ids[s] = ph->players[m->seeds[s]];
    }
    m->round = at[0];
    m->match = *index - st->base[at[0]];
    m->col = 2 + at[3];
    m->y = group->top + 40 + at[4] * TOUR_UNIT + TOUR_UNIT / 2;
    m->need = st->fmt.bo / 2 + 1;
    (*index)++;
}

/*
** the matches of the group g day after day, under its title
*/
static void group_matches(stage_t *st, phase_t const *ph, int g, int *index)
{
    tgroup_t *group = &st->groups[g];
    int even = group->nb + group->nb % 2;
    int at[5] = {g, 0, 0, 0, 0};
    float table = 30 + group->nb * 36;
    float rows = even / 2 * TOUR_UNIT;

    st->base[g] = *index;
    for (int day = 0; group->nb > 1 && day < even - 1; day++) {
        at[3] = day;
        at[4] = 0;
        for (int k = 0; k < even / 2; k++) {
            at[1] = circle(k, day, even);
            at[2] = circle(even - 1 - k, day, even);
            if (at[1] >= group->nb || at[2] >= group->nb)
                continue;
            add_match(st, ph, index, at);
            at[4]++;
        }
        if (st->cols < 3 + day)
            st->cols = 3 + day;
    }
    group->height = 40 + (table > rows ? table : rows) + 40;
}

static int count_matches(stage_t const *st)
{
    int nb = 0;

    for (int g = 0; g < st->nb_groups; g++)
        nb += st->groups[g].nb * (st->groups[g].nb - 1) / 2;
    return nb;
}

/*
** the k-th of all the groups share the places after the (k - 1)-th:
** 1-4, 5-8...
*/
static void group_places(stage_t *st, int g)
{
    tgroup_t const *group = &st->groups[g];
    int place = 1;
    int count = 0;
    tplace_t *p = NULL;

    for (int k = 0; k < group->nb; k++) {
        count = 0;
        for (int other = 0; other < st->nb_groups; other++)
            count += st->groups[other].nb > k;
        p = &st->rank[st->places[group->first + k]];
        p->place = place;
        p->last = place + count - 1;
        p->out = k < st->fmt.advance ? 2 : 1;
        place += count;
    }
}

static int group_done(stage_t const *st, int g)
{
    for (int i = st->base[g]; i < st->base[g + 1]; i++)
        if (st->m[i].winner < 0)
            return 0;
    return 1;
}

static void standings(stage_t *st)
{
    tgroup_t *group = NULL;
    int range[2] = {0, 0};

    stage_tally(st, 0, st->nb);
    st->done = 1;
    for (int g = 0; g < st->nb_groups; g++) {
        group = &st->groups[g];
        range[0] = st->base[g];
        range[1] = st->base[g + 1];
        stage_rank_block(st, st->places + group->first, group->nb, range);
        for (int k = 0; k < group->nb; k++)
            st->rank[st->places[group->first + k]].group = g;
        if (group_done(st, g))
            group_places(st, g);
        else
            st->done = 0;
    }
}

int groups_build(tournament_t const *tour, phase_t const *ph, stage_t *st)
{
    int index = 0;
    float top = 0;

    if (deal(st, ph) == 84
        || stage_room(st, count_matches(st), st->nb_groups) == 84)
        return 84;
    st->cols = 2;
    for (int g = 0; g < st->nb_groups; g++) {
        st->groups[g].top = top;
        group_matches(st, ph, g, &index);
        top += st->groups[g].height;
    }
    st->base[st->nb_groups] = index;
    st->height = top;
    stage_sort_games(tour, st);
    for (int i = 0; i < st->nb; i++)
        stage_settle(tour, st, i);
    stage_players(st, ph);
    standings(st);
    stage_sort_rank(st);
    for (int i = 0; i < st->nb_players; i++)
        st->places[st->nb_players + st->rank[i].seed] = i;
    return 0;
}

/*
** A to Z, then "Groupe 27" (buf : 32 bytes)
*/
void group_name(int group, char *buf)
{
    if (group < 26)
        snprintf(buf, 32, "Groupe %c", 'A' + group);
    else
        snprintf(buf, 32, "Groupe %d", group + 1);
}

void groups_round_name(stage_t const *st, int index, char *buf)
{
    char name[32];

    group_name(st->m[index].round, name);
    snprintf(buf, 64, "%s : Journée %d", name, st->m[index].col - 1);
}
