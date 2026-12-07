/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** page of the formats (from the list of the tournaments, or the pencil
** of a format when a phase is added): on the left the formats of a
** phase, built-in ones then those of the author, then the templates of
** tournaments (copy, removal in two clicks), on the right the one
** opened: its name and its settings (a template: tournament_plan_edit.c);
** a built-in one or a new one is kept as a new format of the author, the
** phases already played keep their own copy
*/

#include "mp3player.h"

    #define PAGE_ROW 60
    #define EDIT_X 1000

/*
** from : screen to go back to (TOUR_LIST or TOUR_PHASE); id : format of
** the author opened at once (0 = none)
*/
void tour_formats_open(app_t *app, int id, tour_mode_t from)
{
    tourscene_t *scene = app->tourscene;
    format_t const *fmt = format_by_id(app->lib, id);

    scene->fmt_from = from;
    scene->fmt_ask = 0;
    scene->plan_ask = 0;
    scene->fmt_open = 0;
    scene->plan_open = 0;
    scene->mode = TOUR_FORMAT;
    scroll_jump(&scene->flist, 0);
    if (fmt && id > 0 && format_set(&scene->fmt_edit, fmt) == 0)
        scene->fmt_open = 1;
}

/*
** the format opened in the editor: a built-in one gets a new name, to be
** kept as a copy
*/
static void edit(app_t *app, format_t const *fmt)
{
    tourscene_t *scene = app->tourscene;

    tour_plan_close(app, 0);
    if (format_set(&scene->fmt_edit, fmt) == 84)
        return;
    scene->fmt_ask = 0;
    scene->fmt_open = 1;
    if (fmt->id <= 0)
        snprintf(scene->fmt_edit.name, TOURNEY_NAME, "%.*s (copie)",
            TOURNEY_NAME - 10, fmt->name);
}

/*
** save : 1 to keep the changes (not with an empty name): a format of the
** author is changed, any other one is added; the phase being added takes
** them if it used this format
*/
void tour_format_close(app_t *app, int save)
{
    tourscene_t *scene = app->tourscene;
    format_t *fmt = NULL;
    format_t *next = NULL;

    scene->fmt_open = 0;
    if (!save || scene->fmt_edit.name[0] == '\0')
        return;
    if (scene->fmt_edit.id > 0)
        fmt = (format_t *)format_by_id(app->lib, scene->fmt_edit.id);
    if (!fmt) {
        scene->fmt_edit.id = 0;
        format_add(app->lib, &scene->fmt_edit);
        db_save_formats(app->lib);
        return;
    }
    next = fmt->next;
    format_set(fmt, &scene->fmt_edit);
    fmt->next = next;
    db_save_formats(app->lib);
    if (scene->fmt_pick == fmt->id)
        format_set(&scene->fmt, fmt);
}

/*
** back to the screen the page was opened from
*/
void tour_formats_leave(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    scene->fmt_open = 0;
    scene->fmt_ask = 0;
    tour_plan_close(app, 0);
    if (scene->fmt_from == TOUR_PHASE) {
        scene->mode = TOUR_PHASE;
        return;
    }
    scene->mode = TOUR_LIST;
    scroll_jump(&scene->list, 0);
}

/*
** a copy added at the end of the list and opened; returns 1 (the list
** changed)
*/
static int copy(app_t *app, format_t const *fmt)
{
    format_t added = *fmt;
    format_t *kept = NULL;

    added.id = 0;
    snprintf(added.name, TOURNEY_NAME, "%.*s (copie)", TOURNEY_NAME - 10,
        fmt->name);
    kept = format_add(app->lib, &added);
    /* added borrowed the matches of fmt: format_add made its own copy */
    if (!kept)
        return 1;
    db_save_formats(app->lib);
    edit(app, kept);
    return 1;
}

/*
** removal of a format of the author in two clicks; returns 1 if the
** list changed
*/
static int trash(app_t *app, format_t const *fmt, float y)
{
    tourscene_t *scene = app->tourscene;

    if (scene->fmt_ask != fmt->id) {
        if (widget_icon_tip(app, (float [4]){770, y + 4, 44, 44}, ICON_TRASH,
                "Supprimer"))
            scene->fmt_ask = fmt->id;
        return 0;
    }
    if (!widget_button(app, (float [4]){765, y, 75, 52}, "Oui"))
        return 0;
    if (scene->fmt_open && scene->fmt_edit.id == fmt->id)
        scene->fmt_open = 0;
    format_remove(app->lib, fmt);
    db_save_formats(app->lib);
    scene->fmt_ask = 0;
    return 1;
}

/*
** a row of the list: a click opens it; returns 1 if the list changed
*/
static int row(app_t *app, format_t const *fmt, float y)
{
    tourscene_t *scene = app->tourscene;
    int on = scene->fmt_open && scene->fmt_edit.id == fmt->id
        && fmt->id > 0;

    if (tour_choice(app, (float [4]){130, y, 560, 52}, fmt->name, on))
        edit(app, fmt);
    if (widget_icon_tip(app, (float [4]){710, y + 4, 44, 44}, ICON_COPY,
            "Copier"))
        return copy(app, fmt);
    return fmt->id > 0 && trash(app, fmt, y);
}

static int nb_plans(library_t const *lib)
{
    int nb = 0;

    for (tplan_t const *plan = lib->plans; plan; plan = plan->next)
        nb++;
    return nb;
}

/*
** row k of the list: "Phases", the formats, "Modèles", the templates;
** returns 1 if the list changed
*/
static int list_row(app_t *app, int k, float y)
{
    int formats = format_count(app->lib);
    tplan_t const *plan = app->lib->plans;

    if (k == 0 || k == formats + 1) {
        widget_text(app, k == 0 ? "Phases" : "Modèles", (float [3]){130,
            y + 14, 24}, &sfWhite);
        return 0;
    }
    if (k <= formats)
        return row(app, format_at(app->lib, k - 1), y);
    for (int i = formats + 2; plan && i < k; i++)
        plan = plan->next;
    return plan && tour_plan_row(app, plan, y);
}

static void list(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    float area[4] = {120, 176, 780, 640 + app->extra_h};
    int nb = format_count(app->lib) + nb_plans(app->lib) + 2;
    float y = 0;

    scroll_frame(&scene->flist, area, nb * PAGE_ROW - 8);
    scroll_bar_draw(app, &scene->flist);
    if (!scroll_rows_begin(app, &scene->flist))
        return;
    for (int k = 0; k < nb; k++) {
        y = scroll_y(&scene->flist, k * PAGE_ROW);
        if (scroll_seen(&scene->flist, y, 52) && list_row(app, k, y))
            break;
    }
    scroll_rows_end(app);
}

/*
** the format opened: its name and its settings, then "Enregistrer"
*/
static void editor(app_t *app, tourscene_t *scene)
{
    float y = 840 + app->extra_h;

    widget_text(app, "Nom", (float [3]){EDIT_X, 176, 24}, &sfWhite);
    widget_field(app, (float [4]){EDIT_X, 212, 760, 52},
        scene->fmt_edit.name, !app->search.focus);
    tour_format_settings(app, &scene->fmt_edit, EDIT_X, 300);
    if (widget_icon_button(app, (float [4]){1430, y, 350, 56}, ICON_SAVE,
            "Enregistrer"))
        tour_format_close(app, 1);
}

/*
** "Nouveau format" (a copy of the first built-in one without a name),
** "Nouveau modèle" (one phase of it, 16 players)
*/
static void news(app_t *app, tourscene_t *scene)
{
    float y = 840 + app->extra_h;
    tplan_t plan = {0};

    if (widget_icon_button(app, (float [4]){130, y, 370, 56}, ICON_PLUS,
            "Nouveau format")) {
        edit(app, format_builtin(0));
        scene->fmt_edit.name[0] = '\0';
        return;
    }
    if (!widget_icon_button(app, (float [4]){520, y, 370, 56}, ICON_PLUS,
            "Nouveau modèle"))
        return;
    if (plan_phase_add(&plan, format_builtin(0), 16) == 0)
        tour_plan_open(app, &plan);
    plan_phases_free(&plan);
}

void tour_format_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    widget_text(app, "Formats", (float [3]){130, 115, 40}, &sfWhite);
    list(app);
    if (scene->mode != TOUR_FORMAT)
        return;
    news(app, scene);
    if (scene->fmt_open)
        editor(app, scene);
    if (scene->plan_open)
        tour_plan_view(app);
    if (scene->mode != TOUR_FORMAT || !widget_back(app))
        return;
    if (scene->plan_open)
        tour_plan_back(app);
    else if (scene->fmt_open)
        tour_format_close(app, 0);
    else
        tour_formats_leave(app);
}
