/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** reading a phase played again: its players and their standings, a
** match ready to be played, the next one, the name of its round, a
** place written as on the sites of the competitions ("5-8")
*/

#include "mp3player.h"

/*
** the standings start in the order of the seeds, nobody placed yet
*/
void stage_players(stage_t *st, phase_t const *ph)
{
    for (int i = 0; i < ph->nb_players; i++) {
        memset(&st->rank[i], 0, sizeof(tplace_t));
        st->rank[i].id = ph->players[i];
        st->rank[i].seed = i;
    }
}

/*
** those still playing first (by seed), then by place, then by seed
*/
static int by_place(void const *a, void const *b)
{
    tplace_t const *left = a;
    tplace_t const *right = b;

    if (left->place != right->place)
        return left->place - right->place;
    return left->seed - right->seed;
}

void stage_sort_rank(stage_t *st)
{
    qsort(st->rank, st->nb_players, sizeof(tplace_t), &by_place);
}

/*
** both players known and no winner yet
*/
int stage_playable(stage_t const *st, int index)
{
    tmatch_t const *m = NULL;

    if (index < 0 || index >= st->nb)
        return 0;
    m = &st->m[index];
    return m->ids[0] >= 0 && m->ids[1] >= 0 && m->winner < 0;
}

/*
** the first match to play, round after round (the third place before
** the final); -1 if none
*/
int stage_next(stage_t const *st)
{
    int last = st->nb_rounds > 0 ? st->base[st->nb_rounds - 1] : 0;

    if (st->fmt.type != FMT_SINGLE)
        last = st->nb;
    for (int i = 0; i < last; i++)
        if (stage_playable(st, i))
            return i;
    for (int i = st->nb - 1; i >= last; i--)
        if (stage_playable(st, i))
            return i;
    return -1;
}

/*
** name of the round of a match (buf : 64 bytes)
*/
void stage_round_name(stage_t const *st, int index, char *buf)
{
    tmatch_t const *m = NULL;

    snprintf(buf, 64, "-");
    if (index < 0 || index >= st->nb)
        return;
    m = &st->m[index];
    if (st->fmt.type == FMT_SINGLE)
        single_round_name(st, m->round, m->match, buf);
}

/*
** name of a column of the view (buf : 64 bytes)
*/
void stage_column_name(stage_t const *st, int col, char *buf)
{
    snprintf(buf, 64, " ");
    for (int i = 0; i < st->nb; i++)
        if (st->m[i].col == col && !st->m[i].tag) {
            stage_round_name(st, i, buf);
            return;
        }
}

/*
** "1", "5-8" or "-" while it is not known (buf : 16 bytes)
*/
void place_text(tplace_t const *p, char *buf)
{
    if (p->place <= 0)
        snprintf(buf, 16, "-");
    else if (p->last > p->place)
        snprintf(buf, 16, "%d-%d", p->place, p->last);
    else
        snprintf(buf, 16, "%d", p->place);
}
