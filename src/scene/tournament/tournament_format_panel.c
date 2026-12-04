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

    #define PANEL_ROW 64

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

void tour_format_settings(app_t *app, format_t *fmt, float y)
{
    type_row(app, fmt, y);
    y += PANEL_ROW;
    bo_row(app, "Matchs", &fmt->bo, y);
    y += PANEL_ROW;
    if (fmt->type == FMT_SINGLE || fmt->type == FMT_DOUBLE) {
        bo_row(app, fmt->type == FMT_DOUBLE ? "Grande finale" : "Finale",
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
    if (format_can_modulate(fmt->type))
        switch_row(app, "Modulable", &fmt->modulable, y);
}
