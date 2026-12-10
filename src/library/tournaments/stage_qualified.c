/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the matches of an elimination (or of a free bracket) whose winner goes
** to the next phase: each one gets the column of the box that shows this
** winner alone (out_col), right after the bracket; none for a champion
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
        return m->round == up || m->round == st->rounds + 2 * up - 1;
    return m->round >= 3 * st->rounds - 2 && (i == st->nb - 1
        || st->m[i + 1].skip);
}

/*
** 1 if the box of m[i] can be drawn in the column col: no match there at
** its height, nor the box of an earlier match
*/
static int is_free(stage_t const *st, int i, int col)
{
    float gap = 0;

    for (int k = 0; k < st->nb; k++) {
        gap = fabsf(st->m[k].y - st->m[i].y);
        if (st->m[k].col == col && gap < (TOUR_BOX_H + QUALIFIED_H) / 2 + 4)
            return 0;
        if (k < i && st->m[k].out_col == col && gap < QUALIFIED_H + 4)
            return 0;
    }
    return 1;
}

/*
** the winners going nowhere placed among the first ones, as many as there
** are such winners (the same ones as its standings)
*/
static void custom_out(stage_t *st)
{
    int *place = custom_places_new(&st->fmt);
    int winners = 0;
    int col = 0;

    if (!place)
        return;
    for (int i = 0; i < st->nb; i++)
        winners += place[2 * i] > 0;
    for (int i = 0; i < st->nb; i++) {
        if (place[2 * i] <= 0 || place[2 * i] > winners)
            continue;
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
        nb += st->m[i].out_col > 0;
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
        if (elimination_out(st, i))
            st->m[i].out_col = st->m[i].col + 1;
    if (st->nb_parts == 0)
        no_champion(st);
    st->view_cols = st->cols;
    for (int i = 0; i < st->nb; i++)
        if (st->m[i].out_col >= st->view_cols)
            st->view_cols = st->m[i].out_col + 1;
}
