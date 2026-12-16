/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a format of phase in a line (tournament_formats.tsv for those of the
** author, tournament_phases.tsv for the copy kept by a phase): name,
** type, bo, bo_final, third, reset, group_size, nb_groups, advance,
** wins, losses, modulable, tie-breakers (by name, separated by ','),
** free bracket ("-" for the other types, absent from the old lines),
** names of its columns, swiss pairing (1 by record; absent: 0),
** players qualified by an elimination (absent: 0):
** "columns/match;match..." , a match = "col,bo,side,side,place,place,
** condition,height,block,loser" with a side "s3" (seed 3), "w5" / "l5" (winner
** / loser of the match 5, from 0) or "-"
*/

#include "mp3player.h"

static void parse_ties(format_t *fmt, char const *field)
{
    char copy[128];
    char *name = NULL;
    char *rest = NULL;
    int nb = 0;

    for (int i = 0; i < FORMAT_TIES; i++)
        fmt->ties[i] = TIE_NONE;
    snprintf(copy, sizeof(copy), "%s", field);
    name = strtok_r(copy, ",", &rest);
    while (name && nb < FORMAT_TIES) {
        fmt->ties[nb] = tiebreak_find(name);
        nb += fmt->ties[nb] != TIE_NONE;
        name = strtok_r(NULL, ",", &rest);
    }
}

static void parse_side(bmatch_t *m, int side, char const *text)
{
    char const keys[4] = {'-', 's', 'w', 'l'};

    m->kind[side] = SRC_NONE;
    m->value[side] = 0;
    for (int k = 1; k < 4; k++)
        if (text[0] == keys[k]) {
            m->kind[side] = k;
            m->value[side] = atoi(text + 1);
        }
}

/*
** "b" = 1, "b2" = 2..., 0 for the upper bracket
*/
static int parse_lower(char const *text)
{
    int lower = text[0] == 'b' ? 1 : 0;

    if (lower && atoi(text + 1) > 1)
        lower = atoi(text + 1);
    return lower > LOWER_MAX ? LOWER_MAX : lower;
}

/*
** one match "col,bo,side,side,place,place,condition,height,block,loser"
** (condition
** "c5" or "-", absent of the lines of before: always played; height
** "y120" placed by hand or "-", absent of the lines of before: given by
** its sources; block "b" in the lower bracket ("b2", "b3"... in the
** next ones) or "-", absent of the lines
** of before: upper; loser "q" qualified or "-", absent of the lines of
** before: out); returns 1 if it is read
*/
static int parse_match(bmatch_t *m, char *text)
{
    char *parts[10] = {NULL};
    char *rest = NULL;
    int nb = 0;

    memset(m, 0, sizeof(bmatch_t));
    m->cond = -1;
    parts[0] = strtok_r(text, ",", &rest);
    while (parts[nb] && nb < 9) {
        nb++;
        parts[nb] = strtok_r(NULL, ",", &rest);
    }
    if (nb < 5 || !parts[5])
        return 0;
    m->col = atoi(parts[0]);
    m->bo = atoi(parts[1]);
    parse_side(m, 0, parts[2]);
    parse_side(m, 1, parts[3]);
    m->place[0] = atoi(parts[4]);
    m->place[1] = atoi(parts[5]);
    if (parts[6] && parts[6][0] == 'c')
        m->cond = atoi(parts[6] + 1);
    if (parts[6] && parts[7] && parts[7][0] == 'y' && atoi(parts[7] + 1) > 0)
        m->y = atoi(parts[7] + 1);
    m->lower = parts[8] ? parse_lower(parts[8]) : 0;
    m->pass = parts[8] && parts[9] && parts[9][0] == 'q';
    return 1;
}

static void parse_bracket(format_t *fmt, char const *field)
{
    char *copy = strdup(field);
    char *slash = copy ? strchr(copy, '/') : NULL;
    char *text = NULL;
    char *rest = NULL;
    int most = 0;

    if (!slash) {
        free(copy);
        return;
    }
    fmt->nb_cols = atoi(copy);
    for (char const *c = slash; *c; c++)
        most += *c == ';';
    if (bracket_resize(fmt, most + 1) == 84) {
        free(copy);
        return;
    }
    text = strtok_r(slash + 1, ";", &rest);
    while (text && fmt->nb_matches <= most) {
        fmt->nb_matches += parse_match(&fmt->matches[fmt->nb_matches], text);
        text = strtok_r(NULL, ";", &rest);
    }
    free(copy);
}

/*
** names of the columns separated by "|" (empty ones kept), then those of
** their lower brackets one after the other; "-" if none
*/
static void parse_names(format_t *fmt, char const *field)
{
    char name[COLUMN_NAME];
    int col = 0;
    int len = 0;

    if (strcmp(field, "-") == 0)
        return;
    for (int i = 0; ; i++) {
        if (field[i] != '|' && field[i] != '\0') {
            if (len < COLUMN_NAME - 1)
                name[len++] = field[i];
            continue;
        }
        name[len] = '\0';
        if (col < (LOWER_MAX + 1) * fmt->nb_cols)
            custom_name_column(fmt, col % fmt->nb_cols, col / fmt->nb_cols,
                name);
        col++;
        len = 0;
        if (field[i] == '\0')
            return;
    }
}

/*
** fields : the nb fields of the format (FORMAT_FIELDS at least)
*/
void db_format_parse(format_t *fmt, char **fields, int nb)
{
    memset(fmt, 0, sizeof(format_t));
    snprintf(fmt->name, TOURNEY_NAME, "%s", fields[0]);
    fmt->type = format_type_find(fields[1]);
    fmt->bo = atoi(fields[2]);
    fmt->bo_final = atoi(fields[3]);
    fmt->third = atoi(fields[4]) == 1;
    fmt->reset = atoi(fields[5]) == 1;
    fmt->group_size = atoi(fields[6]);
    fmt->nb_groups = atoi(fields[7]);
    fmt->advance = atoi(fields[8]);
    fmt->wins = atoi(fields[9]);
    fmt->losses = atoi(fields[10]);
    fmt->modulable = atoi(fields[11]) == 1;
    parse_ties(fmt, fields[12]);
    if (nb > FORMAT_FIELDS && fmt->type == FMT_CUSTOM)
        parse_bracket(fmt, fields[13]);
    if (nb > FORMAT_FIELDS + 1 && fmt->type == FMT_CUSTOM)
        parse_names(fmt, fields[14]);
    if (nb > FORMAT_FIELDS + 2)
        fmt->pairing = atoi(fields[15]) == 1;
    if (nb > FORMAT_FIELDS + 3)
        fmt->qualify = atoi(fields[16]);
    format_resolve(fmt, 0);
}

/*
** players at most in a part of the phase, in the last field (at, absent
** from the lines written before: no limit)
*/
void db_format_split(format_t *fmt, char **fields, int nb, int at)
{
    fmt->split = nb > at ? atoi(fields[at]) : 0;
    format_resolve(fmt, 0);
}

static void write_side(FILE *file, bmatch_t const *m, int side)
{
    char const keys[4] = {'-', 's', 'w', 'l'};

    if (m->kind[side] == SRC_NONE)
        fprintf(file, "-");
    else
        fprintf(file, "%c%d", keys[m->kind[side]], m->value[side]);
}

static void write_bracket(FILE *file, format_t const *fmt)
{
    bmatch_t const *m = NULL;

    if (fmt->type != FMT_CUSTOM) {
        fprintf(file, "-");
        return;
    }
    fprintf(file, "%d/", fmt->nb_cols);
    for (int i = 0; i < fmt->nb_matches; i++) {
        m = &fmt->matches[i];
        fprintf(file, "%s%d,%d,", i > 0 ? ";" : "", m->col, m->bo);
        write_side(file, m, 0);
        fprintf(file, ",");
        write_side(file, m, 1);
        fprintf(file, ",%d,%d,", m->place[0], m->place[1]);
        if (m->cond >= 0)
            fprintf(file, "c%d", m->cond);
        else
            fprintf(file, "-");
        if (m->y > 0)
            fprintf(file, ",y%d", m->y);
        else
            fprintf(file, ",-");
        if (m->lower > 1)
            fprintf(file, ",b%d", m->lower);
        else
            fprintf(file, m->lower ? ",b" : ",-");
        fprintf(file, m->pass ? ",q" : ",-");
    }
}

/*
** names of its columns ("-" if it has none)
*/
static void write_names(FILE *file, format_t const *fmt)
{
    int nb = fmt->nb_cols;
    int last = -1;

    for (int c = 0; c < (LOWER_MAX + 1) * nb && fmt->type == FMT_CUSTOM; c++)
        if (custom_column_name(fmt, c % nb, c / nb)[0] != '\0')
            last = c;
    if (last < 0) {
        fprintf(file, "-");
        return;
    }
    for (int c = 0; c <= last; c++)
        fprintf(file, "%s%s", c > 0 ? "|" : "",
            custom_column_name(fmt, c % nb, c / nb));
}

/*
** the fields of the format then the end of the line
*/
void db_format_write(FILE *file, format_t const *fmt)
{
    int nb = 0;

    fprintf(file, "%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t",
        fmt->name, format_type_key(fmt->type), fmt->bo, fmt->bo_final,
        fmt->third, fmt->reset, fmt->group_size, fmt->nb_groups,
        fmt->advance, fmt->wins, fmt->losses, fmt->modulable);
    for (int i = 0; i < FORMAT_TIES; i++)
        if (fmt->ties[i] != TIE_NONE) {
            fprintf(file, "%s%s", nb > 0 ? "," : "", tiebreak_key(fmt->ties[i]));
            nb++;
        }
    fprintf(file, "%s\t", nb == 0 ? "none" : "");
    write_bracket(file, fmt);
    fprintf(file, "\t");
    write_names(file, fmt);
    fprintf(file, "\t%d\t%d", fmt->pairing, fmt->qualify);
}

/*
** fields: id, then the format
*/
void db_parse_format(library_t *lib, char **fields, int nb)
{
    format_t fmt;

    if (nb < 1 + FORMAT_FIELDS || atoi(fields[0]) <= 0)
        return;
    db_format_parse(&fmt, fields + 1, nb - 1);
    db_format_split(&fmt, fields, nb, 1 + FORMAT_ALL_FIELDS);
    fmt.id = atoi(fields[0]);
    format_add(lib, &fmt);
    format_clear(&fmt);
}

int db_save_formats(library_t *lib)
{
    FILE *file = tsv_create(FORMATS_DB, FORMATS_COLUMNS);

    if (!file)
        return 84;
    for (format_t const *fmt = lib->formats; fmt; fmt = fmt->next) {
        fprintf(file, "%d\t", fmt->id);
        db_format_write(file, fmt);
        fprintf(file, "\t%d\n", fmt->split);
    }
    return tsv_commit(file, FORMATS_DB);
}
