/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a phase with more players than its format takes (fmt.split, the places
** of a free bracket) is cut into parts played side by side: the players
** dealt in snake as in groups, each part built by the engine of its type
** (st->parts), then all of them put together in st, one under the other;
** the rounds of a part follow those of the part before, so a game is found
** by its round and its match as in any phase
*/

#include "mp3player.h"

/*
** parts of a phase of nb players: 1 if it is not cut
*/
int split_count(format_t const *fmt, int nb)
{
    int size = fmt->type == FMT_CUSTOM ? custom_seeds(fmt) : fmt->split;

    if (fmt->type == FMT_GROUPS || size < 2 || nb <= size)
        return 1;
    return (nb + size - 1) / size;
}

/*
** the settings of every part of a phase of nb players: a swiss takes the
** wins of its biggest part, an elimination the qualified ones its smallest
** part can give, so that all the parts are played the same way
*/
void split_resolve(format_t *fmt, int nb)
{
    int count = split_count(fmt, nb);

    if (fmt->type == FMT_SWISS) {
        format_resolve(fmt, (nb + count - 1) / count);
        fmt->modulable = fmt->modulable && count == 1;
    } else
        format_resolve(fmt, nb / count);
}

/*
** "2 x 16 joueurs", "2 x 8-9 joueurs" (buf : 48 bytes), "" if it is not cut
*/
void split_text(format_t const *fmt, int nb, char *buf)
{
    int count = split_count(fmt, nb);

    buf[0] = '\0';
    if (count > 1 && nb % count == 0)
        snprintf(buf, 48, "%d × %d joueurs", count, nb / count);
    else if (count > 1)
        snprintf(buf, 48, "%d × %d-%d joueurs", count, nb / count,
            nb / count + 1);
}

/*
** A to Z, then numbers (buf : 16 bytes)
*/
static void letter(int part, char *buf)
{
    if (part < 26)
        snprintf(buf, 16, "%c", 'A' + part);
    else
        snprintf(buf, 16, "%d", part + 1);
}

/*
** "Ronde suisse A", "Bracket B" (buf : 64 bytes)
*/
void split_name(stage_t const *st, int part, char *buf)
{
    char name[16];

    letter(part, name);
    snprintf(buf, 64, "%s %s", st->fmt.type == FMT_SWISS ? "Ronde suisse"
        : "Bracket", name);
}

/*
** "B - Demi-finales" for the match m[index] (buf : 64 bytes)
*/
void split_round_name(stage_t const *st, int index, char *buf)
{
    stage_t const *part = &st->parts[st->m[index].part];
    char name[64];
    char key[16];

    letter(st->m[index].part, key);
    stage_round_name(part, index - part->offset, name);
    snprintf(buf, 64, "%s - %.46s", key, name);
}

/*
** the next match: in the part least advanced (its column), each part in
** its own order; -1 if none
*/
int split_next(stage_t const *st)
{
    int best = -1;
    int next = 0;

    for (int p = 0; p < st->nb_parts; p++) {
        next = stage_next(&st->parts[p]);
        if (next < 0)
            continue;
        next += st->parts[p].offset;
        if (best < 0 || st->m[next].col < st->m[best].col)
            best = next;
    }
    return best;
}

static int parts_room(stage_t *st, int count)
{
    int old = st->cap_parts;

    if (count <= old)
        return 0;
    if (stage_grow((void **)&st->parts, &st->cap_parts, count,
            sizeof(stage_t)) == 84)
        return 84;
    memset(st->parts + old, 0, (count - old) * sizeof(stage_t));
    return 0;
}

/*
** the part p among count: its players, their seeds in the phase kept in
** st->places from st->parts[p].first_seed
*/
static int build_part(tournament_t const *tour, phase_t const *ph,
    stage_t *st, int p)
{
    stage_t *part = &st->parts[p];
    phase_t own = {st->fmt, malloc((ph->nb_players + 1) * sizeof(int)), 0};
    int ret = 84;

    for (int i = 0; own.players && i < ph->nb_players; i++)
        if (snake_group(i, st->nb_parts) == p) {
            st->places[part->first_seed + own.nb_players] = i;
            own.players[own.nb_players] = ph->players[i];
            own.nb_players++;
        }
    part->phase = st->phase;
    part->follows = st->follows;
    if (own.players)
        ret = stage_play(tour, &own, part);
    free(own.players);
    return ret;
}

/*
** the matches of the part copied in st, under the parts before it
*/
static void join(stage_t *st, int p)
{
    stage_t const *part = &st->parts[p];
    tmatch_t *m = NULL;

    for (int r = 0; r <= part->nb_rounds; r++)
        st->base[part->round0 + r] = part->offset + part->base[r];
    for (int i = 0; i < part->nb; i++) {
        m = &st->m[part->offset + i];
        *m = part->m[i];
        m->part = p;
        m->round += part->round0;
        m->y += part->top + SPLIT_HEAD;
        for (int s = 0; s < 2; s++) {
            if (m->seeds[s] >= 0)
                m->seeds[s] = st->places[part->first_seed + m->seeds[s]];
            if (m->from[s] >= 0)
                m->from[s] += part->offset;
        }
    }
    if (part->cols > st->cols)
        st->cols = part->cols;
    st->done = st->done && part->done;
}

/*
** qualified ones first, then by place in their part, then by line in its
** standings (group : this line, until it is sorted), then by seed
*/
static int by_result(void const *a, void const *b)
{
    tplace_t const *left = a;
    tplace_t const *right = b;

    if ((left->out == 2) != (right->out == 2))
        return (right->out == 2) - (left->out == 2);
    if (left->place != right->place)
        return left->place - right->place;
    if (left->group != right->group)
        return left->group - right->group;
    return left->seed - right->seed;
}

/*
** the players at the same place of their parts share the places after
** those above them (two winners: 1-2); no place before the end
*/
static void standings(stage_t *st)
{
    stage_t const *part = NULL;
    int nb = 0;
    int start = 0;
    tplace_t *rank = st->rank;

    for (int p = 0; p < st->nb_parts; p++) {
        part = &st->parts[p];
        for (int i = 0; i < part->nb_players; i++) {
            rank[nb] = part->rank[i];
            rank[nb].seed = st->places[part->first_seed + rank[nb].seed];
            rank[nb].group = st->done ? i : 0;
            rank[nb].place = st->done ? rank[nb].place : 0;
            rank[nb].last = 0;
            nb++;
        }
    }
    if (!st->done) {
        stage_sort_rank(st);
        return;
    }
    qsort(rank, nb, sizeof(tplace_t), &by_result);
    for (int i = 1; i <= nb; i++) {
        if (i < nb && rank[i].place == rank[start].place
            && (rank[i].out == 2) == (rank[start].out == 2))
            continue;
        for (int k = start; k < i; k++) {
            rank[k].group = 0;
            rank[k].last = i;
        }
        start = i;
    }
    for (int i = 0; i < nb; i++)
        rank[i].place = i > 0 && rank[i].last == rank[i - 1].last
            ? rank[i - 1].place : i + 1;
}

int split_build(tournament_t const *tour, phase_t const *ph, stage_t *st)
{
    int total[3] = {0, 0, 0};
    stage_t *part = NULL;

    st->nb_parts = split_count(&st->fmt, ph->nb_players);
    if (parts_room(st, st->nb_parts) == 84) {
        st->nb_parts = 0;
        return 84;
    }
    for (int p = 0; p < st->nb_parts; p++) {
        part = &st->parts[p];
        part->offset = total[0];
        part->round0 = total[1];
        part->first_seed = total[2];
        part->top = st->height;
        if (build_part(tour, ph, st, p) == 84)
            return 84;
        total[0] += part->nb;
        total[1] += part->nb_rounds;
        total[2] += part->nb_players;
        st->height += SPLIT_HEAD + part->height + SPLIT_GAP;
    }
    if (stage_room(st, total[0], total[1]) == 84)
        return 84;
    st->done = 1;
    for (int p = 0; p < st->nb_parts; p++)
        join(st, p);
    stage_sort_games(tour, st);
    standings(st);
    return 0;
}
