/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the matches of an elimination (or of a free bracket) whose winner goes
** to the next phase: each one gets the column of the box that shows this
** winner alone (out_col), right after the bracket, with that of its loser
** under it when both are qualified (out_both); none for a champion
** (one winner and no phase after), groups and swiss have their tables
*/

#include "mp3player.h"

#include <math.h>

/*
** the last round of the upper bracket (the only one of a single
** elimination) and that of the lower one; without fmt.qualify, the final
** of a double elimination, or its reset once it has to be played
*/
static int elimination_out(stage_t const *st, int i)
{
    tmatch_t const *m = &st->m[i];
    int up = elim_last_round(st);

    if (m->skip)
        return 0;
    if (st->fmt.type == FMT_SINGLE)
        return m->round == up && !m->tag;
    if (st->fmt.qualify >= 2)
        return m->round == up || m->round == st->rounds + 2 * up - 1
            - double_both(st);
    return m->round >= 3 * st->rounds - 2 && (i == st->nb - 1
        || st->m[i + 1].skip);
}

/*
** height of the box of m[i], or of its two ones
*/
static float out_height(tmatch_t const *m)
{
    return m->out_both == 1 ? 2 * QUALIFIED_H + QUALIFIED_GAP : QUALIFIED_H;
}

/*
** 1 if the box of m[i] can be drawn in the column col: no match there at
** its height, nor the box of an earlier match
*/
static int is_free(stage_t const *st, int i, int col)
{
    float mine = out_height(&st->m[i]);
    float gap = 0;

    for (int k = 0; k < st->nb; k++) {
        gap = fabsf(st->m[k].y - st->m[i].y);
        if (st->m[k].col == col && gap < (TOUR_BOX_H + mine) / 2 + 4)
            return 0;
        if (k < i && st->m[k].out_col == col
            && gap < (out_height(&st->m[k]) + mine) / 2 + 4)
            return 0;
    }
    return 1;
}

/*
** the same ones as its standings; a loser qualified alone has its box
** too (out_both 2)
*/
static void custom_out(stage_t *st)
{
    int *place = custom_places_new(&st->fmt);
    int first = 0;
    int col = 0;
    int win = 0;
    int lose = 0;

    if (!place)
        return;
    first = custom_qualified_places(&st->fmt, place);
    for (int i = 0; i < st->nb; i++) {
        win = custom_qualifies(&st->fmt, place, 2 * i, first);
        lose = custom_qualifies(&st->fmt, place, 2 * i + 1, first);
        if (!win && !lose)
            continue;
        st->m[i].out_both = lose ? 2 - win : 0;
        col = st->m[i].col + 1;
        while (!is_free(st, i, col))
            col++;
        st->m[i].out_col = col;
    }
    free(place);
}

/*
** the only winner of a phase with none after it is the champion
*/
static void no_champion(stage_t *st)
{
    int nb = 0;

    for (int i = 0; i < st->nb; i++)
        nb += st->m[i].out_col > 0 ? 1 + (st->m[i].out_both == 1) : 0;
    for (int i = 0; i < st->nb && nb == 1 && !st->follows; i++)
        st->m[i].out_col = 0;
}

/*
** st is built; cut into parts, its matches already have the columns given
** in their part
*/
void stage_qualified(stage_t *st)
{
    int elimination = st->fmt.type == FMT_SINGLE || st->fmt.type == FMT_DOUBLE;

    if (st->nb_parts == 0 && st->fmt.type == FMT_CUSTOM)
        custom_out(st);
    for (int i = 0; i < st->nb && st->nb_parts == 0 && elimination; i++)
        if (elimination_out(st, i)) {
            st->m[i].out_col = st->m[i].col + 1;
            st->m[i].out_both = double_both(st) && st->m[i].round
                < st->rounds;
        }
    if (st->nb_parts == 0)
        no_champion(st);
    st->view_cols = st->cols;
    for (int i = 0; i < st->nb; i++)
        if (st->m[i].out_col >= st->view_cols)
            st->view_cols = st->m[i].out_col + 1;
}
