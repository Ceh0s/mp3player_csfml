/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the matches of a free bracket and the names of its columns are
** allocated: a format that keeps them (in the list of formats, a phase,
** a phase of a template, the formats of the screen) has its own copy,
** given by format_copy / format_set and freed by format_clear; a stage and the preview of the editor only
** borrow them while they are built
*/

#include "mp3player.h"

/*
** a copy of the n bytes of src (NULL if there are none); *failed = 1 if
** the memory is missing
*/
static void *copy_of(void const *src, size_t n, int *failed)
{
    void *copy = NULL;

    if (n == 0 || !src)
        return NULL;
    copy = malloc(n);
    if (!copy) {
        *failed = 1;
        return NULL;
    }
    memcpy(copy, src, n);
    return copy;
}

/*
** dst (not holding any matches) becomes a copy of src with its own
** matches and names; returns 84 if the memory is missing (dst has none
** then)
*/
int format_copy(format_t *dst, format_t const *src)
{
    int failed = 0;

    *dst = *src;
    dst->next = NULL;
    dst->matches = NULL;
    dst->names = NULL;
    if (src->nb_matches > 0)
        dst->matches = copy_of(src->matches, src->nb_matches
            * sizeof(bmatch_t), &failed);
    if (src->nb_names > 0)
        dst->names = copy_of(src->names, src->nb_names * sizeof(colname_t),
            &failed);
    if (!dst->matches)
        dst->nb_matches = 0;
    if (!dst->names)
        dst->nb_names = 0;
    if (!failed)
        return 0;
    format_clear(dst);
    return 84;
}

/*
** its matches and names freed, the bracket left empty
*/
void format_clear(format_t *fmt)
{
    free(fmt->matches);
    fmt->matches = NULL;
    fmt->nb_matches = 0;
    free(fmt->names);
    fmt->names = NULL;
    fmt->nb_names = 0;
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

static int same_match(bmatch_t const *a, bmatch_t const *b)
{
    for (int s = 0; s < 2; s++)
        if (a->kind[s] != b->kind[s] || a->place[s] != b->place[s]
            || (a->kind[s] != SRC_NONE && a->value[s] != b->value[s]))
            return 0;
    return a->col == b->col && a->bo == b->bo && a->cond == b->cond
        && a->y == b->y && a->lower == b->lower && a->pass == b->pass;
}

static int same_bracket(format_t const *a, format_t const *b)
{
    if (a->nb_cols != b->nb_cols || a->nb_matches != b->nb_matches)
        return 0;
    for (int i = 0; i < a->nb_matches; i++)
        if (!same_match(&a->matches[i], &b->matches[i]))
            return 0;
    for (int c = 0; c < (LOWER_MAX + 1) * a->nb_cols; c++)
        if (strcmp(custom_column_name(a, c / (LOWER_MAX + 1),
                    c % (LOWER_MAX + 1)),
                custom_column_name(b, c / (LOWER_MAX + 1),
                    c % (LOWER_MAX + 1))) != 0)
            return 0;
    return 1;
}

/*
** groups and swiss: the sizes given by the number of players (modulable)
** do not count
*/
static int same_rounds(format_t const *a, format_t const *b)
{
    if (a->modulable != b->modulable
        || memcmp(a->ties, b->ties, sizeof(a->ties)) != 0)
        return 0;
    if (a->type == FMT_SWISS)
        return a->pairing == b->pairing && (a->modulable
            || (a->wins == b->wins && a->losses == b->losses));
    return a->advance == b->advance && (a->modulable
        ? a->group_size == b->group_size : a->nb_groups == b->nb_groups);
}

/*
** 1 if both are played the same way (only the settings of their type
** count, not their names)
*/
int format_same(format_t const *a, format_t const *b)
{
    if (a->type != b->type || a->bo != b->bo)
        return 0;
    if (a->type == FMT_CUSTOM)
        return same_bracket(a, b);
    if (a->type == FMT_GROUPS)
        return same_rounds(a, b);
    if (a->bo_final != b->bo_final || a->split != b->split)
        return 0;
    if (a->type == FMT_SWISS)
        return same_rounds(a, b);
    if ((a->qualify > 1 || b->qualify > 1) && a->qualify != b->qualify)
        return 0;
    return a->type == FMT_SINGLE ? a->third == b->third
        : a->reset == b->reset;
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

/*
** the name given to the column col (over its lower bracket lower if it
** is not 0), "" if none
*/
char const *custom_column_name(format_t const *fmt, int col, int lower)
{
    if (col < 0 || col >= fmt->nb_names || !fmt->names)
        return "";
    return lower ? fmt->names[col].low[lower - 1] : fmt->names[col].text;
}

/*
** the column col is named (name "" = "Tour n"); returns 84 if the memory
** is missing
*/
int custom_name_column(format_t *fmt, int col, int lower, char const *name)
{
    colname_t *names = NULL;

    if (col < 0)
        return 84;
    if (col >= fmt->nb_names) {
        if (name[0] == '\0')
            return 0;
        names = realloc(fmt->names, (col + 1) * sizeof(colname_t));
        if (!names)
            return 84;
        memset(names + fmt->nb_names, 0, (col + 1 - fmt->nb_names)
            * sizeof(colname_t));
        fmt->names = names;
        fmt->nb_names = col + 1;
    }
    snprintf(lower ? fmt->names[col].low[lower - 1] : fmt->names[col].text,
        COLUMN_NAME, "%s", name);
    return 0;
}
