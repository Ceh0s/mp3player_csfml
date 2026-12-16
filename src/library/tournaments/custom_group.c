/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** matches of a free bracket grouped in its editor (a zone drawn with the
** mouse): they are moved or removed together; bmatch_t.grouped follows
** each match when the matches are reordered, it is never saved
*/

#include "mp3player.h"

int custom_group_count(format_t const *fmt)
{
    int nb = 0;

    for (int i = 0; i < fmt->nb_matches; i++)
        nb += fmt->matches[i].grouped != 0;
    return nb;
}

void custom_group_clear(format_t *fmt)
{
    for (int i = 0; i < fmt->nb_matches; i++)
        fmt->matches[i].grouped = 0;
}

/*
** the grouped matches are taken away, the last one first (the others
** keep their index)
*/
void custom_group_remove(format_t *fmt)
{
    for (int i = fmt->nb_matches - 1; i >= 0; i--)
        if (fmt->matches[i].grouped)
            custom_remove(fmt, i);
}

/*
** the grouped match not moved yet (grouped 1) to move next: the last one
** to the right (each one goes to the top of the column after it, those
** after it in its column already there), the first one to the left;
** -1 when all of them moved (grouped 2)
*/
static int next_to_move(format_t const *fmt, int step)
{
    int found = -1;

    for (int i = 0; i < fmt->nb_matches; i++)
        if (fmt->matches[i].grouped == 1) {
            found = i;
            if (step < 0)
                return i;
        }
    return found;
}

/*
** every match moved one column to the left (step -1) or the right (1);
** grouped back to 1 at the end
*/
static int shift_all(format_t *fmt, int step)
{
    int i = next_to_move(fmt, step);
    int col = 0;

    while (i >= 0) {
        col = fmt->matches[i].col;
        i = custom_move(fmt, i, step, 1);
        if (fmt->matches[i].col == col)
            return 84;
        fmt->matches[i].grouped = 2;
        i = next_to_move(fmt, step);
    }
    for (int k = 0; k < fmt->nb_matches; k++)
        if (fmt->matches[k].grouped == 2)
            fmt->matches[k].grouped = 1;
    return 0;
}

/*
** the grouped matches, all in one bracket, go to another one (lower : 0 for
** the upper one), all of them or none; returns 84 if refused
*/
int custom_group_lower(format_t *fmt, int lower)
{
    int nb = fmt->nb_matches;
    bmatch_t *before = malloc((nb + 1) * sizeof(bmatch_t));
    int refused = 0;
    int down = 0;
    int i = 0;

    if (!before)
        return 84;
    memcpy(before, fmt->matches, nb * sizeof(bmatch_t));
    for (int k = 0; k < nb; k++)
        down |= fmt->matches[k].grouped && fmt->matches[k].lower < lower;
    for (int k = 0; k < nb && !refused; k++) {
        i = down ? nb - 1 - k : k;
        if (!fmt->matches[i].grouped || fmt->matches[i].lower == lower)
            continue;
        i = custom_set_lower(fmt, i, lower);
        refused = fmt->matches[i].lower != lower;
    }
    if (refused)
        memcpy(fmt->matches, before, nb * sizeof(bmatch_t));
    free(before);
    return refused ? 84 : 0;
}

/*
** the grouped matches go one column to the left (step -1) or to the
** right (1), all of them or none (a source would come after its match,
** or the first column is passed); returns 84 if refused
*/
int custom_group_shift(format_t *fmt, int step)
{
    bmatch_t *before = malloc((fmt->nb_matches + 1) * sizeof(bmatch_t));
    int nb_cols = fmt->nb_cols;
    int refused = 0;

    if (!before)
        return 84;
    memcpy(before, fmt->matches, fmt->nb_matches * sizeof(bmatch_t));
    refused = shift_all(fmt, step);
    if (refused) {
        memcpy(fmt->matches, before, fmt->nb_matches * sizeof(bmatch_t));
        fmt->nb_cols = nb_cols;
    }
    free(before);
    return refused;
}
