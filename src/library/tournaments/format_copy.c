/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the matches of a free bracket are allocated: a format that keeps them
** (in the list of formats, a phase, a phase of a template, the formats
** of the screen) has its own copy, given by format_copy / format_set and
** freed by format_clear; a stage and the preview of the editor only
** borrow them while they are built
*/

#include "mp3player.h"

/*
** dst (not holding any matches) becomes a copy of src with its own
** matches; returns 84 if the memory is missing (dst has no match then)
*/
int format_copy(format_t *dst, format_t const *src)
{
    *dst = *src;
    dst->next = NULL;
    dst->matches = NULL;
    if (src->nb_matches <= 0 || !src->matches) {
        dst->nb_matches = 0;
        return 0;
    }
    dst->matches = malloc(src->nb_matches * sizeof(bmatch_t));
    if (!dst->matches) {
        dst->nb_matches = 0;
        return 84;
    }
    memcpy(dst->matches, src->matches, src->nb_matches * sizeof(bmatch_t));
    return 0;
}

/*
** its matches freed, the bracket left empty
*/
void format_clear(format_t *fmt)
{
    free(fmt->matches);
    fmt->matches = NULL;
    fmt->nb_matches = 0;
}

/*
** dst (holding its own matches) takes a copy of src; dst is left as it
** was if the memory is missing (84)
*/
int format_set(format_t *dst, format_t const *src)
{
    format_t copy;

    if (dst == src)
        return 0;
    if (format_copy(&copy, src) == 84)
        return 84;
    format_clear(dst);
    *dst = copy;
    return 0;
}

/*
** room for nb matches (nb_matches does not change); returns 84 if the
** memory is missing (the matches are kept)
*/
int bracket_resize(format_t *fmt, int nb)
{
    bmatch_t *matches = realloc(fmt->matches, (nb + 1) * sizeof(bmatch_t));

    if (!matches)
        return 84;
    fmt->matches = matches;
    return 0;
}
