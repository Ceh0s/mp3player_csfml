/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** changes of a free bracket (its editor): matches added at the bottom of
** a column, removed, moved up / down or to the next column, the source
** of a side; the matches stay sorted by column and a source is always an
** earlier match, the references to the matches follow them when they
** move; the first problem that keeps it from being played
*/

#include "mp3player.h"

/*
** new_index[i] : where the match i goes; the sources follow; moved :
** room for the matches
*/
static void reorder(format_t *fmt, int const *new_index, bmatch_t *moved)
{
    bmatch_t *m = NULL;

    for (int i = 0; i < fmt->nb_matches; i++)
        moved[new_index[i]] = fmt->matches[i];
    for (int i = 0; i < fmt->nb_matches; i++) {
        m = &moved[i];
        for (int s = 0; s < 2; s++)
            if ((m->kind[s] == SRC_WIN || m->kind[s] == SRC_LOSE)
                && m->value[s] >= 0 && m->value[s] < fmt->nb_matches)
                m->value[s] = new_index[m->value[s]];
        if (m->cond >= 0 && m->cond < fmt->nb_matches)
            m->cond = new_index[m->cond];
    }
    memcpy(fmt->matches, moved, fmt->nb_matches * sizeof(bmatch_t));
}

/*
** the match from goes to the place to, those between move by one;
** returns 84 if the memory is missing (nothing moved)
*/
static int move(format_t *fmt, int from, int to)
{
    int *new_index = malloc(fmt->nb_matches * sizeof(int));
    bmatch_t *moved = malloc(fmt->nb_matches * sizeof(bmatch_t));

    if (!new_index || !moved) {
        free(new_index);
        free(moved);
        return 84;
    }
    for (int i = 0; i < fmt->nb_matches; i++) {
        new_index[i] = i;
        if (from < to && i > from && i <= to)
            new_index[i] = i - 1;
        if (from > to && i >= to && i < from)
            new_index[i] = i + 1;
    }
    new_index[from] = to;
    reorder(fmt, new_index, moved);
    free(new_index);
    free(moved);
    return 0;
}

/*
** 1 if the matches are sorted by column and every source (and condition)
** is earlier
*/
static int custom_order_ok(format_t const *fmt)
{
    bmatch_t const *m = NULL;

    for (int i = 0; i < fmt->nb_matches; i++) {
        m = &fmt->matches[i];
        if ((i > 0 && fmt->matches[i - 1].col > m->col) || m->cond >= i)
            return 0;
        for (int s = 0; s < 2; s++)
            if ((m->kind[s] == SRC_WIN || m->kind[s] == SRC_LOSE)
                && m->value[s] >= i)
                return 0;
    }
    return 1;
}

/*
** index after the last match of the column col
*/
static int column_end(format_t const *fmt, int col)
{
    int end = 0;

    while (end < fmt->nb_matches && fmt->matches[end].col <= col)
        end++;
    return end;
}

/*
** a match at the bottom of the column col (bo of the format, its sides
** empty); returns its index, -1 if the memory is missing
*/
int custom_add(format_t *fmt, int col)
{
    int at = column_end(fmt, col);
    bmatch_t *m = NULL;

    if (col < 0 || bracket_resize(fmt, fmt->nb_matches + 1) == 84)
        return -1;
    m = &fmt->matches[fmt->nb_matches];
    memset(m, 0, sizeof(bmatch_t));
    m->col = col;
    m->bo = fmt->bo;
    m->cond = -1;
    fmt->nb_matches++;
    if (col + 1 > fmt->nb_cols)
        fmt->nb_cols = col + 1;
    if (move(fmt, fmt->nb_matches - 1, at) == 84) {
        fmt->nb_matches--;
        return -1;
    }
    return at;
}

/*
** the sides it went to become empty, the matches played on its result
** are always played
*/
void custom_remove(format_t *fmt, int i)
{
    bmatch_t *m = NULL;

    if (i < 0 || i >= fmt->nb_matches
        || move(fmt, i, fmt->nb_matches - 1) == 84)
        return;
    i = fmt->nb_matches - 1;
    for (int k = 0; k < fmt->nb_matches; k++) {
        m = &fmt->matches[k];
        for (int s = 0; s < 2; s++)
            if ((m->kind[s] == SRC_WIN || m->kind[s] == SRC_LOSE)
                && m->value[s] == i)
                m->kind[s] = SRC_NONE;
        if (m->cond == i)
            m->cond = -1;
    }
    fmt->nb_matches--;
}

/*
** up (step -1) or down (1) in its column, or to the column before (-1)
** or after (1) when col is 1 (at the bottom of the column before, at the
** top of the one after); refused if a source would come after the match
** it goes to (the move is undone); returns the new index of the match
*/
int custom_move(format_t *fmt, int i, int step, int col)
{
    int c = fmt->matches[i].col;
    int nb_cols = fmt->nb_cols;
    int to = i + step;

    if (col && c + step < 0)
        return i;
    if (col)
        to = step > 0 ? column_end(fmt, c) - 1 : column_end(fmt, c - 1);
    else if (to < 0 || to >= fmt->nb_matches || fmt->matches[to].col != c)
        return i;
    if (col) {
        fmt->matches[i].col = c + step;
        if (c + step + 1 > fmt->nb_cols)
            fmt->nb_cols = c + step + 1;
    }
    if (move(fmt, i, to) == 0) {
        if (custom_order_ok(fmt))
            return to;
        move(fmt, to, i);
    }
    fmt->matches[i].col = c;
    fmt->nb_cols = nb_cols;
    return i;
}

/*
** the side s of the match i comes from (kind, value); the winner or
** loser of a match goes to one side only: the side that had it before
** becomes empty; refused from a match that is not earlier
*/
void custom_link(format_t *fmt, int i, int s, source_kind_t kind,
    int value)
{
    bmatch_t *m = NULL;

    if (i < 0 || i >= fmt->nb_matches
        || ((kind == SRC_WIN || kind == SRC_LOSE)
        && (value < 0 || value >= i)))
        return;
    for (int k = 0; kind != SRC_NONE && k < fmt->nb_matches; k++) {
        m = &fmt->matches[k];
        for (int side = 0; side < 2; side++)
            if (m->kind[side] == kind && m->value[side] == value)
                m->kind[side] = SRC_NONE;
    }
    fmt->matches[i].kind[s] = kind;
    fmt->matches[i].value[s] = value;
}

/*
** the column col is taken away (not the only one) with its matches and
** its name; those after it move back by one
*/
void custom_drop_column(format_t *fmt, int col)
{
    int start = col > 0 ? column_end(fmt, col - 1) : 0;
    int nb = fmt->nb_matches;

    if (col < 0 || col >= fmt->nb_cols || fmt->nb_cols < 2)
        return;
    while (column_end(fmt, col) > start) {
        custom_remove(fmt, start);
        if (fmt->nb_matches == nb)
            return;
        nb = fmt->nb_matches;
    }
    for (int i = 0; i < fmt->nb_matches; i++)
        if (fmt->matches[i].col > col)
            fmt->matches[i].col--;
    for (int c = col; c + 1 < fmt->nb_names; c++)
        fmt->names[c] = fmt->names[c + 1];
    if (col < fmt->nb_names)
        custom_name_column(fmt, fmt->nb_names - 1, "");
    fmt->nb_cols--;
}

/*
** the number of matches in the column col
*/
int custom_column_size(format_t const *fmt, int col)
{
    return column_end(fmt, col) - (col > 0 ? column_end(fmt, col - 1) : 0);
}

/*
** the first problem that keeps the bracket from being played (buf : 96
** bytes); returns 0 if there is none
*/
/*
** the first seed missing or placed twice
*/
static int seeds_problem(format_t const *fmt, int seeds, char *buf)
{
    int *count = calloc(seeds + 2, sizeof(int));
    bmatch_t const *m = NULL;
    int found = 0;

    if (!count)
        return snprintf(buf, 96, "Mémoire insuffisante.") > 0;
    for (int i = 0; i < fmt->nb_matches; i++) {
        m = &fmt->matches[i];
        for (int s = 0; s < 2; s++)
            if (m->kind[s] == SRC_SEED && m->value[s] >= 1)
                count[m->value[s]]++;
    }
    for (int seed = 1; seed <= seeds && !found; seed++) {
        if (count[seed] == 0)
            found = snprintf(buf, 96, "Tête de série %d absente.", seed) > 0;
        else if (count[seed] > 1)
            found = snprintf(buf, 96, "Tête de série %d placée deux fois.",
                seed) > 0;
    }
    free(count);
    return found;
}

int custom_problem(format_t const *fmt, char *buf)
{
    int seeds = custom_seeds(fmt);
    bmatch_t const *m = NULL;

    if (fmt->nb_matches == 0)
        return snprintf(buf, 96, "Aucun match.") > 0;
    if (seeds > 2 * fmt->nb_matches)
        return snprintf(buf, 96, "Trop de têtes de série.") > 0;
    for (int i = 0; i < fmt->nb_matches; i++) {
        m = &fmt->matches[i];
        for (int s = 0; s < 2; s++)
            if (m->kind[s] == SRC_NONE)
                return snprintf(buf, 96, "M%d : un côté est vide.", i + 1);
    }
    return seeds_problem(fmt, seeds, buf);
}
