/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** settings of a format of phase (the phase being added, or a format of
** the author being changed): its type, the games of its matches and
** what its type adds; a row per setting, from y down
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

    #define PANEL_ROW 60

static void label(app_t *app, char const *text, float y)
{
    widget_text(app, text, (float [3]){130, y + 12, 24}, &gray);
}

/*
** the next type done so far after (step 1) or before (-1) this one
*/
static format_type_t next_type(format_type_t type, int step)
{
    int nb = NB_FORMAT_TYPES;
    int next = type;

    for (int i = 0; i < nb; i++) {
        next = (next + step + nb) % nb;
        if (format_type_ready(next))
            return next;
    }
    return type;
}

static void type_row(app_t *app, format_t *fmt, float y)
{
    label(app, "Type", y);
    if (widget_button(app, (float [4]){330, y, 52, 52}, "<"))
        fmt->type = next_type(fmt->type, -1);
    widget_fit(app, format_type_name(fmt->type), (float [4]){400, y + 10, 26,
        420}, &sfWhite);
    if (widget_button(app, (float [4]){838, y, 52, 52}, ">"))
        fmt->type = next_type(fmt->type, 1);
}

/*
** BO1, BO3 or BO5
*/
static void bo_row(app_t *app, char const *text, int *bo, float y)
{
    int values[3] = {1, 3, 5};
    char name[8];

    label(app, text, y);
    for (int i = 0; i < 3; i++) {
        snprintf(name, sizeof(name), "BO%d", values[i]);
        if (tour_choice(app, (float [4]){330 + i * 190, y, 170, 52}, name,
                *bo == values[i]))
            *bo = values[i];
    }
}

static void switch_row(app_t *app, char const *text, int *value, float y)
{
    char line[96];

    snprintf(line, sizeof(line), "%s : %s", text, *value ? "oui" : "non");
    if (widget_button(app, (float [4]){130, y, 560, 52}, line))
        *value = !*value;
}

/*
** a number changed by - and +, from low to high
*/
static void stepper(app_t *app, char const *text, int *value,
    float const *at)
{
    char line[64];

    if (widget_button(app, (float [4]){at[0], at[1], 52, 52}, "-")
        && *value > at[2])
        (*value)--;
    snprintf(line, sizeof(line), text, *value);
    widget_text(app, line, (float [3]){at[0] + 66, at[1] + 12, 24},
        &sfWhite);
    if (widget_button(app, (float [4]){at[0] + 300, at[1], 52, 52}, "+")
        && *value < at[3])
        (*value)++;
}

/*
** each box goes to the next tie-breaker on a click
*/
static void ties_rows(app_t *app, format_t *fmt, float y)
{
    char line[64];
    float x = 0;

    label(app, "Départages", y);
    for (int i = 0; i < FORMAT_TIES; i++) {
        x = 330 + i % 2 * 290;
        snprintf(line, sizeof(line), "%d. %s", i + 1,
            tiebreak_name(fmt->ties[i]));
        if (widget_button(app, (float [4]){x, y + i / 2 * PANEL_ROW, 280,
                52}, line))
            fmt->ties[i] = (fmt->ties[i] + 1) % NB_TIEBREAKS;
    }
}

/*
** the size of the groups when it is modulable, else their number; the
** qualified ones of each group
*/
static void groups_rows(app_t *app, format_t *fmt, float y)
{
    if (fmt->modulable)
        stepper(app, "Groupes de %d", &fmt->group_size,
            (float [4]){130, y, 2, GROUP_MAX});
    else
        stepper(app, "%d groupes", &fmt->nb_groups, (float [4]){130, y, 1,
            64});
    stepper(app, "Qualifiés : %d", &fmt->advance, (float [4]){520, y, 1,
        GROUP_MAX});
}

/*
** wins to be qualified and losses to be out, unless it is modulable
*/
static void swiss_rows(app_t *app, format_t *fmt, float y)
{
    stepper(app, "Victoires : %d", &fmt->wins, (float [4]){130, y, 1, 10});
    stepper(app, "Défaites : %d", &fmt->losses, (float [4]){520, y, 1, 10});
}

void tour_format_settings(app_t *app, format_t *fmt, float y)
{
    type_row(app, fmt, y);
    y += PANEL_ROW;
    bo_row(app, "Matchs", &fmt->bo, y);
    y += PANEL_ROW;
    if (fmt->type != FMT_GROUPS) {
        bo_row(app, fmt->type == FMT_SWISS ? "Matchs décisifs"
            : fmt->type == FMT_DOUBLE ? "Grande finale" : "Finale",
            &fmt->bo_final, y);
        y += PANEL_ROW;
    }
    if (fmt->type == FMT_DOUBLE) {
        switch_row(app, "Reset de la grande finale", &fmt->reset, y);
        y += PANEL_ROW;
    }
    if (fmt->type == FMT_SINGLE) {
        switch_row(app, "Match pour la 3e place", &fmt->third, y);
        y += PANEL_ROW;
    }
    if (fmt->type == FMT_GROUPS) {
        groups_rows(app, fmt, y);
        y += PANEL_ROW;
    }
    if (fmt->type == FMT_SWISS && !fmt->modulable) {
        swiss_rows(app, fmt, y);
        y += PANEL_ROW;
    }
    if (format_can_modulate(fmt->type)) {
        switch_row(app, "Modulable", &fmt->modulable, y);
        y += PANEL_ROW;
    }
    if (fmt->type == FMT_GROUPS || fmt->type == FMT_SWISS)
        ties_rows(app, fmt, y);
}
