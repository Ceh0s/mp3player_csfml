/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** formats of the phases of a tournament: the built-in ones (this table,
** ids 0, -1, -2...) then those of the author (lib->formats, ids > 0,
** tournament_formats.tsv); a modulable one is fitted to the number of
** players of its phase
*/

#include "mp3player.h"

static const format_t builtins[] = {
    {0, "Élimination directe", FMT_SINGLE, 1, 1, 0, 0, 4, 2, 2, 3, 3, 0,
        {TIE_NONE, TIE_NONE, TIE_NONE, TIE_NONE}, NULL, 0, 0, NULL, NULL, 0, 0, 0, 0},
    {-1, "Élimination directe + 3e place", FMT_SINGLE, 1, 1, 1, 0, 4, 2, 2,
        3, 3, 0, {TIE_NONE, TIE_NONE, TIE_NONE, TIE_NONE}, NULL, 0, 0, NULL, NULL, 0, 0, 0, 0},
    {-2, "Double élimination", FMT_DOUBLE, 1, 1, 0, 1, 4, 2, 2, 3, 3, 0,
        {TIE_NONE, TIE_NONE, TIE_NONE, TIE_NONE}, NULL, 0, 0, NULL, NULL, 0, 0, 0, 0},
    {-3, "Groupes de 4, 2 qualifiés", FMT_GROUPS, 1, 1, 0, 0, 4, 2, 2, 3, 3,
        1, {TIE_WINS, TIE_H2H, TIE_GAMES, TIE_SEED}, NULL, 0, 0, NULL, NULL, 0, 0, 0, 0},
    {-4, "Ronde suisse", FMT_SWISS, 1, 3, 0, 0, 4, 2, 2, 3, 3, 1,
        {TIE_BUCHHOLZ, TIE_H2H, TIE_GAMES, TIE_SEED}, NULL, 0, 0, NULL, NULL, 0, 0, 0, 0}
};

static char const *const type_names[NB_FORMAT_TYPES] = {
    "Élimination directe",
    "Double élimination",
    "Groupes",
    "Ronde suisse",
    "Bracket libre"
};

static char const *const type_keys[NB_FORMAT_TYPES] = {
    "single", "double", "groups", "swiss", "custom"
};

static char const *const tie_names[NB_TIEBREAKS] = {
    "-", "Victoires", "Confrontation directe", "Buchholz",
    "Différence de manches", "Tête de série"
};

static char const *const tie_keys[NB_TIEBREAKS] = {
    "none", "wins", "h2h", "buchholz", "games", "seed"
};

int format_builtin_count(void)
{
    return sizeof(builtins) / sizeof(builtins[0]);
}

format_t const *format_builtin(int i)
{
    if (i < 0 || i >= format_builtin_count())
        return NULL;
    return &builtins[i];
}

/*
** the types done so far, in the order of the list
*/
int format_type_ready(format_type_t type)
{
    return type < NB_FORMAT_TYPES;
}

char const *format_type_name(format_type_t type)
{
    return type < NB_FORMAT_TYPES ? type_names[type] : "?";
}

char const *format_type_key(format_type_t type)
{
    return type < NB_FORMAT_TYPES ? type_keys[type] : "single";
}

format_type_t format_type_find(char const *key)
{
    for (int i = 0; i < NB_FORMAT_TYPES; i++)
        if (strcmp(key, type_keys[i]) == 0)
            return i;
    return FMT_SINGLE;
}

char const *tiebreak_name(int tie)
{
    return tie >= 0 && tie < NB_TIEBREAKS ? tie_names[tie] : "-";
}

char const *tiebreak_key(int tie)
{
    return tie >= 0 && tie < NB_TIEBREAKS ? tie_keys[tie] : "none";
}

int tiebreak_find(char const *key)
{
    for (int i = 0; i < NB_TIEBREAKS; i++)
        if (strcmp(key, tie_keys[i]) == 0)
            return i;
    return TIE_NONE;
}

/*
** 1 if the option "modulable" means something for this type
*/
int format_can_modulate(format_type_t type)
{
    return type == FMT_GROUPS || type == FMT_SWISS;
}

static int log2_up(int nb)
{
    int log = 0;

    while ((1 << log) < nb)
        log++;
    return log;
}

/*
** the settings fitted to nb players, and kept in their bounds
*/
/*
** modulable: groups of group_size, as many as needed; else nb_groups
** groups as big as needed; at most GROUP_MAX players in a group, at
** least 2 when there are enough
*/
static void resolve_groups(format_t *fmt, int nb)
{
    int most = nb / 2 > 1 ? nb / 2 : 1;

    if (fmt->group_size > GROUP_MAX)
        fmt->group_size = GROUP_MAX;
    if (fmt->modulable)
        fmt->nb_groups = (nb + fmt->group_size - 1) / fmt->group_size;
    if (fmt->nb_groups > most)
        fmt->nb_groups = most;
    if (fmt->nb_groups < 1)
        fmt->nb_groups = 1;
    fmt->group_size = (nb + fmt->nb_groups - 1) / fmt->nb_groups;
    if (fmt->group_size > GROUP_MAX) {
        fmt->nb_groups = (nb + GROUP_MAX - 1) / GROUP_MAX;
        fmt->group_size = (nb + fmt->nb_groups - 1) / fmt->nb_groups;
    }
    if (fmt->advance > fmt->group_size)
        fmt->advance = fmt->group_size;
}

/*
** free bracket: games of each match, columns that hold all its matches
*/
static void resolve_bracket(format_t *fmt)
{
    if (fmt->type != FMT_CUSTOM)
        return;
    for (int i = 0; i < fmt->nb_matches; i++) {
        if (fmt->matches[i].bo != 3 && fmt->matches[i].bo != 5)
            fmt->matches[i].bo = 1;
        if (fmt->matches[i].col < 0)
            fmt->matches[i].col = 0;
        if (fmt->matches[i].col + 1 > fmt->nb_cols)
            fmt->nb_cols = fmt->matches[i].col + 1;
        if (fmt->matches[i].cond >= i)
            fmt->matches[i].cond = -1;
    }
}

/*
** the players an elimination can qualify, in their order: 0 (its winner),
** 2, 4, 8... and in a double elimination 2, 3, 4, 6, 8, 12...; the one
** after (step 1) or before (-1) this one
*/
int qualify_step(format_type_t type, int qualify, int step)
{
    int power = 2;

    while (2 * power <= qualify)
        power *= 2;
    if (qualify < 2)
        return step > 0 ? 2 : 0;
    if (step > 0 && type == FMT_DOUBLE && qualify == power)
        return power + power / 2;
    if (step > 0)
        return 2 * power <= BRACKET_GEN_MAX / 2 ? 2 * power : qualify;
    if (qualify > power)
        return power;
    if (type == FMT_DOUBLE && power > 2)
        return power / 2 + power / 4;
    return power > 2 ? power / 2 : 0;
}

/*
** single or double elimination: players qualified, a power of 2 at most
** half of the bracket of nb players (nb = 0 : not known yet), or in a
** double elimination 3, 6, 12... at most three quarters of it, with
** someone left out; 0 if it is played until its winner
*/
static void resolve_qualify(format_t *fmt, int nb)
{
    int most = 1;
    int q = 1;

    if (fmt->type != FMT_SINGLE && fmt->type != FMT_DOUBLE)
        return;
    while (2 * q <= fmt->qualify && q < BRACKET_GEN_MAX)
        q *= 2;
    while (nb > 0 && most < nb)
        most *= 2;
    if (fmt->type == FMT_DOUBLE && q >= 2 && fmt->qualify >= q + q / 2
        && (nb == 0 || (2 * q <= most && q + q / 2 < nb))) {
        fmt->qualify = q + q / 2;
        return;
    }
    if (nb > 0 && q > most / 2)
        q = most / 2;
    fmt->qualify = q >= 2 ? q : 0;
}

void format_resolve(format_t *fmt, int nb)
{
    int fit = log2_up(nb) - 1;

    if (fmt->bo != 3 && fmt->bo != 5)
        fmt->bo = 1;
    if (fmt->bo_final != 3 && fmt->bo_final != 5)
        fmt->bo_final = 1;
    if (fmt->group_size < 2)
        fmt->group_size = 2;
    if (fmt->nb_groups < 1)
        fmt->nb_groups = 1;
    if (fmt->group_size > GROUP_MAX)
        fmt->group_size = GROUP_MAX;
    if (fmt->type == FMT_GROUPS && nb > 0)
        resolve_groups(fmt, nb);
    if (fmt->modulable && fmt->type == FMT_SWISS && nb > 0) {
        fmt->wins = fit < 1 ? 1 : fit;
        fmt->losses = fmt->wins;
    }
    if (fmt->wins < 1)
        fmt->wins = 1;
    if (fmt->losses < 1)
        fmt->losses = 1;
    if (fmt->wins > SWISS_MAX)
        fmt->wins = SWISS_MAX;
    if (fmt->losses > SWISS_MAX)
        fmt->losses = SWISS_MAX;
    if (fmt->advance < 1)
        fmt->advance = 1;
    if (fmt->split < SPLIT_MIN)
        fmt->split = 0;
    resolve_qualify(fmt, nb);
    resolve_bracket(fmt);
}

/*
** 1 if a phase of nb players can be played with this format; else why
** (96 bytes): a free bracket with a problem, or with one place only
** (with more players than places it is played several times)
*/
int format_playable(format_t const *fmt, int nb, char *why)
{
    int seeds = 0;

    if (fmt->type != FMT_CUSTOM)
        return 1;
    if (custom_problem(fmt, why))
        return 0;
    seeds = custom_seeds(fmt);
    if (nb <= seeds || seeds > 1)
        return 1;
    snprintf(why, 96, "Ce bracket a %d places.", seeds);
    return 0;
}

/*
** a format of the list by its id (a built-in one or one of the author)
*/
format_t const *format_by_id(library_t const *lib, int id)
{
    for (int i = 0; i < format_builtin_count(); i++)
        if (builtins[i].id == id)
            return &builtins[i];
    for (format_t const *fmt = lib->formats; fmt; fmt = fmt->next)
        if (fmt->id == id)
            return fmt;
    return NULL;
}

/*
** a format of the author added at the end of the list (a copy of fmt,
** given a new id when its id is not > 0)
*/
format_t *format_add(library_t *lib, format_t const *fmt)
{
    format_t *copy = malloc(sizeof(format_t));
    format_t **last = &lib->formats;

    if (!copy)
        return NULL;
    if (format_copy(copy, fmt) == 84) {
        free(copy);
        return NULL;
    }
    if (copy->id <= 0)
        copy->id = lib->next_format > 0 ? lib->next_format : 1;
    if (copy->id >= lib->next_format)
        lib->next_format = copy->id + 1;
    while (*last)
        last = &(*last)->next;
    *last = copy;
    return copy;
}

/*
** fmt = NULL removes all of them (when the app closes)
*/
void format_remove(library_t *lib, format_t const *fmt)
{
    format_t **link = &lib->formats;
    format_t *next = NULL;

    while (*link) {
        next = (*link)->next;
        if (!fmt || *link == fmt) {
            format_clear(*link);
            free(*link);
            *link = next;
        } else
            link = &(*link)->next;
    }
}

/*
** formats of the list: the built-in ones, then those of the author
*/
int format_count(library_t const *lib)
{
    int nb = format_builtin_count();

    for (format_t const *fmt = lib->formats; fmt; fmt = fmt->next)
        nb++;
    return nb;
}

/*
** the format at this place in the list, NULL past its end
*/
format_t const *format_at(library_t const *lib, int index)
{
    format_t const *fmt = lib->formats;

    if (index < format_builtin_count())
        return format_builtin(index);
    index -= format_builtin_count();
    while (fmt && index > 0) {
        fmt = fmt->next;
        index--;
    }
    return fmt;
}
