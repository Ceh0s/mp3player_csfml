/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** name shown for the format of a phase: a phase keeps a copy of a format
** of the list, whose type and settings may be changed afterwards; the name
** then comes from its settings, so that it always tells how it is played
*/

#include "mp3player.h"

/*
** the format of the list with this name, NULL if none
*/
format_t const *format_named(library_t const *lib, char const *name)
{
    int nb = format_count(lib);

    for (int i = 0; i < nb; i++)
        if (strcmp(format_at(lib, i)->name, name) == 0)
            return format_at(lib, i);
    return NULL;
}

/*
** the format of the list fmt was copied from (same name), NULL if none or
** if its type was changed since
*/
format_t const *format_origin(library_t const *lib, format_t const *fmt)
{
    format_t const *from = format_named(lib, fmt->name);

    return from && from->type == fmt->type ? from : NULL;
}

static void groups_label(format_t const *fmt, char *buf)
{
    char const *many = fmt->advance > 1 ? "s" : "";

    if (fmt->modulable)
        snprintf(buf, TOURNEY_NAME, "Groupes de %d, %d qualifié%s",
            fmt->group_size, fmt->advance, many);
    else
        snprintf(buf, TOURNEY_NAME, "%d groupe%s, %d qualifié%s",
            fmt->nb_groups, fmt->nb_groups > 1 ? "s" : "", fmt->advance,
            many);
}

static void type_label(format_t const *fmt, char *buf)
{
    int len = snprintf(buf, TOURNEY_NAME, "%s%s", format_type_name(fmt->type),
        fmt->type == FMT_SINGLE && fmt->third && fmt->qualify < 2
        ? " + 3e place" : "");

    if (fmt->split > 0 && fmt->type != FMT_CUSTOM && len < TOURNEY_NAME)
        snprintf(buf + len, TOURNEY_NAME - len, ", %d max", fmt->split);
}

/*
** buf : TOURNEY_NAME bytes; returns buf. The name given by the author is
** kept, unless it is that of a format of another type
*/
char const *format_label(library_t const *lib, format_t const *fmt,
    char *buf)
{
    format_t const *from = format_named(lib, fmt->name);

    if (fmt->name[0] != '\0' && (!from || (from->id > 0
        && from->type == fmt->type)))
        snprintf(buf, TOURNEY_NAME, "%s", fmt->name);
    else if (fmt->type == FMT_GROUPS)
        groups_label(fmt, buf);
    else
        type_label(fmt, buf);
    return buf;
}
