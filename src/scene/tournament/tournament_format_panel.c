/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** settings of a format of phase (the phase being added, or a format of
** the author being changed): its type, the games of its matches and
** what its type adds; a row per setting, from (x, y) down (x : left of
** the labels, the settings take 760 pixels)
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

    #define PANEL_ROW 60

static const int split_sizes[] = {0, 4, 6, 8, 10, 12, 16, 20, 24, 32, 48, 64,
    96, 128, 256};

static void label(app_t *app, char const *text, float x, float y)
{
    widget_text(app, text, (float [3]){x, y + 12, 24}, &gray);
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

/*
** the types that can be chosen, in their order
*/
static int type_at(int index)
{
    int type = -1;

    for (int i = 0; i <= index; i++)
        type = next_type(type < 0 ? NB_FORMAT_TYPES - 1 : type, 1);
    return type;
}

static void type_name(app_t *app, int index, char *buf)
{
    (void)app;
    snprintf(buf, PICK_NAME, "%s", format_type_name(type_at(index)));
}

/*
** another type takes its own tie-breakers (those of the built-in format):
** an elimination has none, groups would then be ordered by seed
*/
static void set_type(format_t *fmt, int type)
{
    format_t const *model = NULL;

    if ((int)fmt->type == type)
        return;
    fmt->type = type;
    for (int i = 0; i < format_builtin_count(); i++) {
        model = format_builtin(i);
        if ((int)model->type == type)
            memcpy(fmt->ties, model->ties, sizeof(fmt->ties));
    }
}

static void split_label(app_t *app, int index, char *buf)
{
    (void)app;
    if (index == 0)
        snprintf(buf, PICK_NAME, "Sans limite");
    else
        snprintf(buf, PICK_NAME, "%d", split_sizes[index]);
}

/*
** the players at most of a swiss or an elimination, right of its type
*/
static void split_pick(app_t *app, format_t *fmt, float x, float y)
{
    float rect[4] = {x + 552, y, 208, 52};
    pick_t pick = {sizeof(split_sizes) / sizeof(split_sizes[0]), 0,
        &split_label};
    char text[32] = "Taille max : -";
    int chosen = 0;

    for (int i = 0; i < pick.nb; i++)
        if (split_sizes[i] <= fmt->split)
            pick.current = i;
    if (fmt->split > 0)
        snprintf(text, sizeof(text), "Taille max : %d", fmt->split);
    if (app->wg->mode == WG_DRAW)
        widget_box(app, rect, 0);
    chosen = widget_pick_list(app, rect, text, &pick);
    if (chosen >= 0)
        fmt->split = split_sizes[chosen];
    widget_help(app, rect, "Au-delà, plusieurs parties sont jouées côte à "
        "côte");
}

static void type_row(app_t *app, format_t *fmt, float x, float y)
{
    pick_t pick = {0, 0, &type_name};
    int chosen = 0;

    for (int t = 0; t < NB_FORMAT_TYPES; t++)
        pick.nb += format_type_ready(t);
    while (pick.current < pick.nb && type_at(pick.current) != (int)fmt->type)
        pick.current++;
    label(app, "Type", x, y);
    if (widget_button(app, (float [4]){x + 200, y, 44, 52}, "<"))
        set_type(fmt, next_type(fmt->type, -1));
    chosen = widget_pick_list(app, (float [4]){x + 248, y, 244, 52},
        format_type_name(fmt->type), &pick);
    if (chosen >= 0)
        set_type(fmt, type_at(chosen));
    if (widget_button(app, (float [4]){x + 496, y, 44, 52}, ">"))
        set_type(fmt, next_type(fmt->type, 1));
    if (fmt->type != FMT_GROUPS && fmt->type != FMT_CUSTOM)
        split_pick(app, fmt, x, y);
}

/*
** BO1, BO3 or BO5
*/
static void bo_row(app_t *app, char const *text, int *bo, float const *at)
{
    int values[3] = {1, 3, 5};
    char name[8];

    label(app, text, at[0], at[1]);
    for (int i = 0; i < 3; i++) {
        snprintf(name, sizeof(name), "BO%d", values[i]);
        if (tour_choice(app, (float [4]){at[0] + 200 + i * 190, at[1], 170,
                52}, name,
                *bo == values[i]))
            *bo = values[i];
    }
}

static void switch_row(app_t *app, char const *text, int *value,
    float const *at)
{
    char line[96];

    snprintf(line, sizeof(line), "%s : %s", text, *value ? "oui" : "non");
    if (widget_button(app, (float [4]){at[0], at[1], 560, 52}, line))
        *value = !*value;
}

/*
** a number changed by - and +, from low to high, or typed; text : its
** words, "%d" where the number goes
*/
static void stepper(app_t *app, char const *text, int *value,
    float const *at)
{
    char const *mark = strstr(text, "%d");
    char before[48];
    float x = at[0] + 60;
    int typed = 0;

    snprintf(before, sizeof(before), "%.*s", (int)(mark - text), text);
    if (widget_button(app, (float [4]){at[0], at[1], 52, 52}, "-")
        && *value > at[2])
        (*value)--;
    widget_text(app, before, (float [3]){x, at[1] + 12, 24}, &sfWhite);
    x += widget_text_width(app, before, 24);
    typed = widget_pick_number(app, (float [4]){x, at[1], 56, 52}, *value,
        at[2], at[3]);
    if (typed >= 0)
        *value = typed;
    widget_text(app, mark + 2, (float [3]){x + 58, at[1] + 12, 24},
        &sfWhite);
    if (widget_button(app, (float [4]){at[0] + 300, at[1], 52, 52}, "+")
        && *value < at[3])
        (*value)++;
}

/*
** an elimination: played until its winner, or the players it sends to
** the next phase (qualify_step)
*/
static void qualify_row(app_t *app, format_t *fmt, float x, float y)
{
    char line[48];

    label(app, "Qualifiés", x, y);
    if (widget_button(app, (float [4]){x + 200, y, 52, 52}, "-"))
        fmt->qualify = qualify_step(fmt->type, fmt->qualify, -1);
    if (fmt->qualify > 1)
        snprintf(line, sizeof(line), "%d", fmt->qualify);
    else
        snprintf(line, sizeof(line), "le vainqueur");
    widget_text(app, line, (float [3]){x + 266, y + 12, 24}, &sfWhite);
    if (widget_button(app, (float [4]){x + 500, y, 52, 52}, "+"))
        fmt->qualify = qualify_step(fmt->type, fmt->qualify, 1);
    if (fmt->qualify > BRACKET_GEN_MAX / 2)
        fmt->qualify = BRACKET_GEN_MAX / 2;
}

/*
** each box goes to the next tie-breaker on a click
*/
static void ties_rows(app_t *app, format_t *fmt, float left, float y)
{
    char line[64];
    float x = 0;

    label(app, "Départages", left, y);
    for (int i = 0; i < FORMAT_TIES; i++) {
        x = left + 200 + i % 2 * 290;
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
static void groups_rows(app_t *app, format_t *fmt, float x, float y)
{
    if (fmt->modulable)
        stepper(app, "Groupes de %d", &fmt->group_size,
            (float [4]){x, y, 2, GROUP_MAX});
    else
        stepper(app, "%d groupes", &fmt->nb_groups, (float [4]){x, y, 1,
            64});
    stepper(app, "Qualifiés : %d", &fmt->advance, (float [4]){x + 390, y, 1,
        GROUP_MAX});
}

/*
** wins to be qualified and losses to be out, unless it is modulable
*/
static void swiss_rows(app_t *app, format_t *fmt, float x, float y)
{
    stepper(app, "Victoires : %d", &fmt->wins, (float [4]){x, y, 1, 10});
    stepper(app, "Défaites : %d", &fmt->losses, (float [4]){x + 390, y, 1,
        10});
}

/*
** "Modulable" and the pairing by record side by side
*/
static void swiss_switches(app_t *app, format_t *fmt, float x, float y)
{
    float pair[4] = {x + 390, y, 370, 52};
    char line[48];

    snprintf(line, sizeof(line), "Modulable : %s", fmt->modulable ? "oui"
        : "non");
    if (widget_button(app, (float [4]){x, y, 370, 52}, line))
        fmt->modulable = !fmt->modulable;
    snprintf(line, sizeof(line), "Par bilan : %s", fmt->pairing ? "oui"
        : "non");
    if (widget_button(app, pair, line))
        fmt->pairing = !fmt->pairing;
    widget_help(app, pair, "Chaque bilan joue dès que ses joueurs sont "
        "connus, sans attendre la fin de la ronde");
}

/*
** a free bracket: the games of its matches (those set apart in its
** editor keep theirs), its players and matches, its editor
*/
static void custom_rows(app_t *app, format_t *fmt, float x, float y)
{
    char text[64];
    int shown = custom_bo(fmt);
    int bo = shown;

    bo_row(app, "Matchs", &bo, (float [2]){x, y});
    if (bo != shown)
        custom_set_bo(fmt, bo);
    snprintf(text, sizeof(text), "%d joueurs  -  %d matchs",
        custom_seeds(fmt), fmt->nb_matches);
    widget_text(app, text, (float [3]){x, y + PANEL_ROW + 12, 24}, &gray);
    if (widget_icon_button(app, (float [4]){x, y + 2 * PANEL_ROW, 460, 56},
            ICON_BRACKET, "Éditer le bracket"))
        tour_bedit_open(app, fmt);
}

/*
** the matches played in bo_final
*/
static char const *final_name(format_t const *fmt)
{
    if (fmt->type == FMT_SWISS)
        return "Matchs décisifs";
    if (fmt->qualify > 1 && fmt->type != FMT_GROUPS)
        return "Qualificatifs";
    return fmt->type == FMT_DOUBLE ? "Grande finale" : "Finale";
}

void tour_format_settings(app_t *app, format_t *fmt, float x, float y)
{
    type_row(app, fmt, x, y);
    y += PANEL_ROW;
    if (fmt->type == FMT_CUSTOM) {
        custom_rows(app, fmt, x, y);
        return;
    }
    bo_row(app, "Matchs", &fmt->bo, (float [2]){x, y});
    y += PANEL_ROW;
    if (fmt->type == FMT_SINGLE || fmt->type == FMT_DOUBLE) {
        qualify_row(app, fmt, x, y);
        y += PANEL_ROW;
    }
    if (fmt->type != FMT_GROUPS) {
        bo_row(app, final_name(fmt), &fmt->bo_final, (float [2]){x, y});
        y += PANEL_ROW;
    }
    if (fmt->qualify > 1 && (fmt->type == FMT_SINGLE
            || fmt->type == FMT_DOUBLE))
        return;
    if (fmt->type == FMT_DOUBLE) {
        switch_row(app, "Reset de la grande finale", &fmt->reset,
            (float [2]){x, y});
        y += PANEL_ROW;
    }
    if (fmt->type == FMT_SINGLE) {
        switch_row(app, "Match pour la 3e place", &fmt->third,
            (float [2]){x, y});
        y += PANEL_ROW;
    }
    if (fmt->type == FMT_GROUPS) {
        groups_rows(app, fmt, x, y);
        y += PANEL_ROW;
    }
    if (fmt->type == FMT_SWISS && !fmt->modulable) {
        swiss_rows(app, fmt, x, y);
        y += PANEL_ROW;
    }
    if (fmt->type == FMT_SWISS) {
        swiss_switches(app, fmt, x, y);
        y += PANEL_ROW;
    } else if (format_can_modulate(fmt->type)) {
        switch_row(app, "Modulable", &fmt->modulable, (float [2]){x, y});
        y += PANEL_ROW;
    }
    if (fmt->type == FMT_GROUPS || fmt->type == FMT_SWISS)
        ties_rows(app, fmt, x, y);
}
