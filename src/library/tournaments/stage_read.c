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
    return m->ids[0] >= 0 && m->ids[1] >= 0 && m->winner < 0 && !m->skip;
}

/*
** a match of an elimination against a bye (or two) is not drawn: the
** player it lets through is shown in the next round, as on the sites of
** the competitions; a bye stays drawn in swiss (it is a win)
*/
int stage_hidden(stage_t const *st, int index)
{
    tmatch_t const *m = &st->m[index];

    if (m->skip)
        return 1;
    if (st->fmt.type == FMT_SWISS || st->fmt.type == FMT_GROUPS)
        return 0;
    return m->ids[0] == TOURNEY_BYE || m->ids[1] == TOURNEY_BYE;
}

/*
** the playable match in the column most on the left, the highest one
*/
static int next_by_column(stage_t const *st)
{
    int best = -1;
    tmatch_t const *m = NULL;

    for (int i = 0; i < st->nb; i++) {
        if (!stage_playable(st, i))
            continue;
        m = &st->m[i];
        if (best < 0 || m->col < st->m[best].col
            || (m->col == st->m[best].col && m->y < st->m[best].y))
            best = i;
    }
    return best;
}

/*
** the first match to play, round after round (the third place before
** the final; elsewhere column after column); -1 if none
*/
int stage_next(stage_t const *st)
{
    int last = st->nb_rounds > 0 ? st->base[st->nb_rounds - 1] : 0;

    if (st->nb_parts > 0)
        return split_next(st);
    if (st->fmt.type != FMT_SINGLE)
        return next_by_column(st);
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
    if (st->nb_parts > 0) {
        split_round_name(st, index, buf);
        return;
    }
    if (st->fmt.type == FMT_SINGLE)
        single_round_name(st, m->round, m->match, buf);
    if (st->fmt.type == FMT_DOUBLE)
        double_round_name(st, m->round, buf);
    if (st->fmt.type == FMT_GROUPS)
        groups_round_name(st, index, buf);
    if (st->fmt.type == FMT_SWISS)
        swiss_round_name(st, index, buf);
    if (st->fmt.type == FMT_CUSTOM)
        custom_round_name(&st->fmt, m->col, st->fmt.matches[index].lower,
            buf);
}

/*
** name written over a match: its record in swiss ("2-1"), else the name
** of its round (buf : 64 bytes)
*/
void stage_tag_name(stage_t const *st, int index, char *buf)
{
    tmatch_t const *m = &st->m[index];

    if (st->nb_parts > 0) {
        stage_tag_name(&st->parts[m->part], index - st->parts[m->part].offset,
            buf);
        return;
    }
    if (st->fmt.type == FMT_SWISS)
        snprintf(buf, 64, "%d-%d", m->record[0], m->record[1]);
    else
        stage_round_name(st, index, buf);
}

/*
** the bracket drawn at the height y: 0 for the upper one, else the number
** of the lower one
*/
int stage_block_at(stage_t const *st, float y)
{
    int block = 0;

    for (int k = 1; k <= LOWER_MAX; k++)
        if (st->lower_y[k] > 0 && y >= st->lower_y[k])
            block = k;
    return block;
}

/*
** name of a column of the view, over its upper part (lower = 0) or over a
** lower bracket (buf : 64 bytes); cut into parts: the first name
** found in them
*/
void stage_column_name(stage_t const *st, int col, int lower, char *buf)
{
    snprintf(buf, 64, " ");
    for (int p = 0; p < st->nb_parts && strcmp(buf, " ") == 0; p++)
        if (col < st->parts[p].cols)
            stage_column_name(&st->parts[p], col, lower, buf);
    if (st->nb_parts > 0)
        return;
    if (st->fmt.type == FMT_GROUPS) {
        if (col >= 2 && !lower)
            snprintf(buf, 64, "Journée %d", col - 1);
        return;
    }
    if (st->fmt.type == FMT_SWISS) {
        if (col == 0 && !lower)
            snprintf(buf, 64, "Classement");
        if (col >= 2 && !lower)
            snprintf(buf, 64, "Ronde %d", col - 1);
        return;
    }
    for (int i = 0; i < st->nb; i++) {
        if (st->m[i].col == col && !st->m[i].tag && !stage_hidden(st, i)
            && stage_block_at(st, st->m[i].y) == lower) {
            stage_round_name(st, i, buf);
            return;
        }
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
