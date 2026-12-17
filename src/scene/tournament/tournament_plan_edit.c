/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a template of tournament in the page of the formats: its row in the
** list (copy, removal in two clicks), and on the right its name, its
** players, its phases (format chosen by < >, settings shown by a click
** on it, where the format is also chosen by < > or in the list of all, its own tier, entrants by - +, its players and those it sends
** to the next one, set by - + for an elimination, any one removed, as
** many as wanted by - N +, dragged to another place
** (tournament_plan_drag.c), in a list that scrolls:
** also the phases of a tournament being created) and "Enregistrer"
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

    #define EDIT_X PLAN_X
    #define PLAN_MAX 64

/*
** plan opened in the editor (its own copy); a format opened is closed
*/
void tour_plan_open(app_t *app, tplan_t const *plan)
{
    tourscene_t *scene = app->tourscene;

    tour_plan_close(app, 0);
    scene->fmt_open = 0;
    scene->plan_ask = 0;
    scene->fmt_ask = 0;
    if (plan_copy(&scene->plan_edit, plan) == 84) {
        plan_phases_free(&scene->plan_edit);
        return;
    }
    scene->plan_open = 1;
    scene->plan_phase = -1;
    scroll_jump(&scene->plan_rows, 0);
}

/*
** save : 1 to keep it (not with an empty name): it replaces its template,
** or it is added
*/
void tour_plan_close(app_t *app, int save)
{
    tourscene_t *scene = app->tourscene;
    tplan_t *edit = &scene->plan_edit;
    tplan_t *plan = NULL;
    tplan_t *next = NULL;

    if (save && scene->plan_open && edit->name[0] != '\0') {
        plan = edit->id > 0 ? (tplan_t *)plan_by_id(app->lib, edit->id)
            : NULL;
        if (plan) {
            next = plan->next;
            plan_phases_free(plan);
            *plan = *edit;
            plan->next = next;
            edit->phases = NULL;
            edit->nb_phases = 0;
        } else {
            edit->id = 0;
            plan_add(app->lib, edit);
        }
        db_save_plans(app->lib);
    }
    plan_phases_free(edit);
    memset(edit, 0, sizeof(tplan_t));
    scene->plan_open = 0;
    scene->plan_phase = -1;
}

/*
** Escape or the arrow: the settings of a phase, then the template
*/
void tour_plan_back(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    if (scene->plan_phase >= 0 && scene->place_open)
        scene->place_open = 0;
    else if (scene->plan_phase >= 0)
        scene->plan_phase = -1;
    else
        tour_plan_close(app, 0);
}

static int remove_plan(app_t *app, tplan_t const *plan, float y)
{
    tourscene_t *scene = app->tourscene;

    if (scene->plan_ask != plan->id) {
        if (widget_icon_tip(app, (float [4]){770, y + 4, 44, 44}, ICON_TRASH,
                "Supprimer"))
            scene->plan_ask = plan->id;
        return 0;
    }
    if (!widget_button(app, (float [4]){765, y, 75, 52}, "Oui"))
        return 0;
    if (scene->plan_open && scene->plan_edit.id == plan->id)
        tour_plan_close(app, 0);
    plan_remove(app->lib, plan);
    db_save_plans(app->lib);
    scene->plan_ask = 0;
    return 1;
}

/*
** a template in the list: a click opens it; returns 1 if the list
** changed
*/
int tour_plan_row(app_t *app, tplan_t const *plan, float y)
{
    tourscene_t *scene = app->tourscene;
    tplan_t copy = *plan;
    tplan_t *added = NULL;

    if (tour_choice(app, (float [4]){130, y, 560, 52}, plan->name,
            scene->plan_open && scene->plan_edit.id == plan->id)) {
        tour_plan_open(app, plan);
        return 0;
    }
    if (!widget_icon_tip(app, (float [4]){710, y + 4, 44, 44}, ICON_COPY,
            "Copier"))
        return remove_plan(app, plan, y);
    copy.id = 0;
    snprintf(copy.name, TOURNEY_NAME, "%.*s (copie)", TOURNEY_NAME - 10,
        plan->name);
    added = plan_add(app->lib, &copy);
    db_save_plans(app->lib);
    if (added)
        tour_plan_open(app, added);
    return 1;
}

/*
** the format before (-1) or after (1) the one of the phase in the list
** (its origin, else the first one of its type)
*/
static void step_format(library_t const *lib, plan_phase_t *ph, int step)
{
    int nb = format_count(lib);
    format_t const *from = format_origin(lib, &ph->fmt);
    int at = 0;

    while (at < nb && (from ? format_at(lib, at) != from
            : format_at(lib, at)->type != ph->fmt.type))
        at++;
    if (at == nb)
        at = 0;
    at = (at + step + nb) % nb;
    format_set(&ph->fmt, format_at(lib, at));
}

static void tier_pick_name(app_t *app, int index, char *buf)
{
    (void)app;
    snprintf(buf, PICK_NAME, "%s", index > 0 ? tier_name(index)
        : "Celui du tournoi");
}

/*
** the tier of the phase, "-" for that of the tournament: a click opens
** the list
*/
static void phase_tier(app_t *app, plan_phase_t *ph, float y)
{
    pick_t pick = {NB_TOUR_TIERS + 1, ph->tier, &tier_pick_name};
    int chosen = widget_pick_list(app, (float [4]){1356, y, 64, 52},
        ph->tier > 0 ? tier_name(ph->tier) : "-", &pick);

    if (chosen >= 0)
        ph->tier = chosen;
}

/*
** entrants by - and + (at least 2 in the first phase)
*/
static void entrants(app_t *app, plan_phase_t *ph, int least, float y)
{
    int typed = 0;

    if (widget_button(app, (float [4]){1430, y, 44, 52}, "-")
        && ph->entrants > least)
        ph->entrants--;
    typed = widget_pick_number(app, (float [4]){1476, y, 52, 52},
        ph->entrants, least, 4096);
    if (typed >= 0)
        ph->entrants = typed;
    if (widget_button(app, (float [4]){1530, y, 44, 52}, "+")
        && ph->entrants < 4096)
        ph->entrants++;
}

/*
** "16", "≈ 16" when only likely, "?" when not known (buf : 16 bytes)
*/
static void count_text(int nb, int exact, char *buf)
{
    if (nb < 0)
        snprintf(buf, 16, "?");
    else
        snprintf(buf, 16, "%s%d", exact ? "" : "≈ ", nb);
}

/*
** players of the phase (red under 2), what it sends to the next one: set
** by - + for an elimination (the qualified ones of each part,
** qualify_step)
*/
static void sizes(app_t *app, plan_phase_t *ph, int const *size, float y)
{
    int exact = 1;
    int out = phase_outgoing(&ph->fmt, size[0], &exact);
    int each = out / split_count(&ph->fmt, size[0]);
    sfColor red = {255, 110, 110, 255};
    char text[16];

    count_text(size[0], size[1], text);
    widget_text(app, text, (float [3]){1596, y + 12, 24},
        size[0] >= 0 && size[0] < 2 ? &red : &gray);
    if (size[2])
        return;
    count_text(size[0] < 0 ? -1 : out, size[1] && exact, text);
    if (ph->fmt.type != FMT_SINGLE && ph->fmt.type != FMT_DOUBLE) {
        widget_text(app, text, (float [3]){1754, y + 12, 24}, &gray);
        return;
    }
    if (widget_button(app, (float [4]){1700, y, 44, 52}, "-"))
        ph->fmt.qualify = qualify_step(ph->fmt.type, each, -1);
    widget_text(app, text, (float [3]){1754, y + 12, 24}, &sfWhite);
    if (widget_button(app, (float [4]){1800, y, 44, 52}, "+"))
        ph->fmt.qualify = qualify_step(ph->fmt.type, each, 1);
}

/*
** least : phases that may not be removed (1 in a template, 0 in a
** tournament being created); size : its players, 1 if sure, 1 if it is
** the last one; returns 1 if the phases changed (one removed)
*/
static int phase_row(app_t *app, plan_edit_t const *edit, int k,
    int const *size)
{
    tplan_t *plan = edit->plan;
    plan_phase_t *ph = &plan->phases[k];
    float y = scroll_y(&app->tourscene->plan_rows, k * PLAN_ROW);
    char text[32];
    char label[TOURNEY_NAME];

    snprintf(text, sizeof(text), "Phase %d", k + 1);
    widget_text(app, text, (float [3]){EDIT_X, y + 12, 24}, &gray);
    if (widget_button(app, (float [4]){1100, y, 44, 52}, "<"))
        step_format(app->lib, ph, -1);
    if (widget_button(app, (float [4]){1150, y, 150, 52}, "")) {
        *edit->open = k;
        app->tourscene->place_open = 0;
    }
    widget_fit(app, format_label(app->lib, &ph->fmt, label),
        (float [4]){1164, y + 12, 24, 122}, &sfWhite);
    if (widget_button(app, (float [4]){1306, y, 44, 52}, ">"))
        step_format(app->lib, ph, 1);
    phase_tier(app, ph, y);
    entrants(app, ph, k == 0 ? 2 : 0, y);
    sizes(app, ph, size, y);
    if (plan->nb_phases > edit->least && widget_icon_tip(app,
            (float [4]){1850, y + 6, 40, 40}, ICON_TRASH, "Retirer")) {
        plan_phase_remove(plan, k);
        return 1;
    }
    return 0;
}

/*
** the first phase with less than 2 players, or whose free bracket has a
** problem
*/
static void problems(app_t *app, tplan_t const *plan, int short_at, float y)
{
    char why[96];
    char text[128];

    if (short_at >= 0) {
        snprintf(text, sizeof(text), "Phase %d : moins de 2 joueurs",
            short_at + 1);
        widget_fit(app, text, (float [4]){EDIT_X, y + 12, 22, 760},
            &(sfColor){255, 110, 110, 255});
        return;
    }
    for (int k = 0; k < plan->nb_phases; k++)
        if (plan->phases[k].fmt.type == FMT_CUSTOM
            && custom_problem(&plan->phases[k].fmt, why)) {
            snprintf(text, sizeof(text), "Phase %d : %s", k + 1, why);
            widget_fit(app, text, (float [4]){EDIT_X, y + 12, 22, 760},
                &(sfColor){255, 110, 110, 255});
            return;
        }
}

/*
** a phase added after the last one, with its format; the first one with
** the default format and edit->first entrants
*/
static void phase_add(plan_edit_t const *edit)
{
    tplan_t *plan = edit->plan;

    if (plan->nb_phases == 0)
        plan_phase_add(plan, format_builtin(0), edit->first);
    else
        plan_phase_add(plan, &plan->phases[plan->nb_phases - 1].fmt, 0);
}

/*
** "- N +" phases, N typed too: phases added after the last one, or the
** last ones removed (never under edit->least), then the players
*/
static void phase_count(app_t *app, plan_edit_t const *edit)
{
    tplan_t *plan = edit->plan;
    int want = plan->nb_phases;
    int typed = 0;
    char text[48];

    if (widget_button(app, (float [4]){EDIT_X, 280, 44, 44}, "-"))
        want--;
    typed = widget_pick_number(app, (float [4]){EDIT_X + 46, 280, 52, 44},
        plan->nb_phases, edit->least, PLAN_MAX);
    if (typed >= 0)
        want = typed;
    if (widget_button(app, (float [4]){EDIT_X + 100, 280, 44, 44}, "+"))
        want++;
    while (want > plan->nb_phases && plan->nb_phases < PLAN_MAX)
        phase_add(edit);
    while (want < plan->nb_phases && plan->nb_phases > edit->least)
        plan_phase_drop(plan);
    snprintf(text, sizeof(text), "phases  ·  %d joueurs", plan_total(plan));
    widget_fit(app, text, (float [4]){EDIT_X + 156, 290, 22, 190}, &gray);
}

/*
** the rows of the phases, then the first problem and "+", in a list
** that scrolls above the bottom buttons; returns 1 if the phases changed
*/
static int phase_rows(app_t *app, plan_edit_t const *edit, int *players,
    int *exact)
{
    tplan_t *plan = edit->plan;
    scroll_t *rows = &app->tourscene->plan_rows;
    int short_at = plan_sizes(plan, players, exact);
    float y = 0;

    scroll_frame(rows, (float [4]){EDIT_X - 10, PLAN_TOP, 902,
        790 + app->extra_h - PLAN_TOP}, (plan->nb_phases + 2) * PLAN_ROW);
    scroll_bar_draw(app, rows);
    if (!scroll_rows_begin(app, rows))
        return 0;
    for (int k = 0; k < plan->nb_phases; k++) {
        y = scroll_y(rows, k * PLAN_ROW);
        if (scroll_seen(rows, y, 52) && phase_row(app, edit, k,
                (int [3]){players[k], exact[k], k == plan->nb_phases - 1})) {
            scroll_rows_end(app);
            return 1;
        }
    }
    y = scroll_y(rows, plan->nb_phases * PLAN_ROW);
    problems(app, plan, short_at, y + 60);
    if (plan->nb_phases < PLAN_MAX && widget_icon_tip(app, (float [4]){EDIT_X,
            y + 4, 44, 44}, ICON_PLUS, "Ajouter une phase"))
        phase_add(edit);
    tour_plan_drag_draw(app);
    scroll_rows_end(app);
    return 0;
}

static void phases(app_t *app, plan_edit_t const *edit)
{
    tplan_t *plan = edit->plan;
    int *players = NULL;

    tour_plan_drop(app, plan);
    app->tourscene->plan_seen = plan;
    phase_count(app, edit);
    players = malloc((2 * plan->nb_phases + 1) * sizeof(int));
    if (!players)
        return;
    widget_text(app, "Tier", (float [3]){1356, 290, 22}, &gray);
    widget_text(app, "Entrants", (float [3]){1430, 290, 22}, &gray);
    widget_text(app, "Joueurs", (float [3]){1596, 290, 22}, &gray);
    widget_text(app, "Sortants", (float [3]){1700, 290, 22}, &gray);
    phase_rows(app, edit, players, players + plan->nb_phases);
    free(players);
}

/*
** "2 x 16 joueurs" if the phase opened is cut into parts and its players
** are known (buf : 64 bytes), else ""
*/
static void parts_text(plan_edit_t const *edit, char *buf)
{
    tplan_t const *plan = edit->plan;
    int *players = malloc((2 * plan->nb_phases + 1) * sizeof(int));
    buf[0] = '\0';
    if (!players)
        return;
    plan_sizes(plan, players, players + plan->nb_phases);
    split_text(&plan->phases[*edit->open].fmt, players[*edit->open], buf);
    free(players);
}

static void format_pick_name(app_t *app, int index, char *buf)
{
    snprintf(buf, PICK_NAME, "%s", format_at(app->lib, index)->name);
}

/*
** "Phase N", then its format changed by < >, or chosen in the list of
** all of them (a click on its name), then the parts it is cut into
*/
static void format_pick(app_t *app, plan_edit_t const *edit, float y)
{
    plan_phase_t *ph = &edit->plan->phases[*edit->open];
    format_t const *from = format_origin(app->lib, &ph->fmt);
    pick_t pick = {format_count(app->lib), 0, &format_pick_name};
    char label[TOURNEY_NAME];
    char text[64];
    int chosen = 0;

    while (from && pick.current < pick.nb
        && format_at(app->lib, pick.current) != from)
        pick.current++;
    if (pick.current >= pick.nb)
        pick.current = 0;
    snprintf(text, sizeof(text), "Phase %d", *edit->open + 1);
    widget_text(app, text, (float [3]){EDIT_X, y + 12, 24}, &gray);
    if (widget_button(app, (float [4]){1100, y, 44, 52}, "<"))
        step_format(app->lib, ph, -1);
    chosen = widget_pick_list(app, (float [4]){1148, y, 300, 52},
        format_label(app->lib, &ph->fmt, label), &pick);
    if (chosen >= 0)
        format_set(&ph->fmt, format_at(app->lib, chosen));
    if (widget_button(app, (float [4]){1452, y, 44, 52}, ">"))
        step_format(app->lib, ph, 1);
    parts_text(edit, text);
    widget_fit(app, text, (float [4]){1500, y + 14, 22, 226}, &gray);
}

/*
** the settings of the phase clicked, its copy of the format changed, and
** what gives its seeds (from the second phase on)
*/
static void phase_settings(app_t *app, plan_edit_t const *edit)
{
    plan_phase_t *ph = &edit->plan->phases[*edit->open];

    format_pick(app, edit, 280);
    if (widget_icon_tip(app, (float [4]){1736, 286, 44, 44}, ICON_CLOSE,
            "Fermer")) {
        if (!app->tourscene->place_open)
            *edit->open = -1;
        app->tourscene->place_open = 0;
        return;
    }
    if (app->tourscene->place_open && *edit->open > 0) {
        tour_placement_view(app, edit);
        return;
    }
    tour_format_settings(app, &ph->fmt, EDIT_X, 350);
    if (app->tourscene->mode == TOUR_BEDIT)
        tour_bedit_planned(app, edit->plan, *edit->open);
    if (*edit->open > 0 && app->tourscene->mode != TOUR_BEDIT)
        tour_placement_row(app, edit, 776);
    if (app->tourscene->mode != TOUR_BEDIT && !app->tourscene->place_open)
        tour_format_save(app, &ph->fmt, (float [4]){EDIT_X,
            840 + app->extra_h, 410, 56});
}

/*
** the phases of a template or of a tournament being created, or the
** settings of the one opened (*edit->open, -1 = none)
*/
void tour_plan_phases(app_t *app, plan_edit_t const *edit)
{
    if (*edit->open >= 0 && *edit->open < edit->plan->nb_phases)
        phase_settings(app, edit);
    else
        phases(app, edit);
}

void tour_plan_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    widget_text(app, "Nom", (float [3]){EDIT_X, 176, 24}, &sfWhite);
    widget_field(app, (float [4]){EDIT_X, 212, 760, 52},
        scene->plan_edit.name, !app->search.focus && !scene->fmt_saving);
    tour_plan_phases(app, &(plan_edit_t){&scene->plan_edit,
        &scene->plan_phase, 1, 0});
    if (scene->plan_open && widget_icon_button(app, (float [4]){1430,
            840 + app->extra_h, 350, 56}, ICON_SAVE, "Enregistrer"))
        tour_plan_close(app, 1);
}
