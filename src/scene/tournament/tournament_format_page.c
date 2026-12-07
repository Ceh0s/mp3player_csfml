/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** page of the formats (from the list of the tournaments, or the pencil
** of a format when a phase is added): on the left the formats of a
** phase, built-in ones then those of the author (copy, removal in two
** clicks), on the right the one opened: its name and its settings; a
** built-in one or a new one is kept as a new format of the author, the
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
    scene->fmt_open = 0;
    scene->mode = TOUR_FORMAT;
    scroll_jump(&scene->flist, 0);
    if (fmt && id > 0) {
        scene->fmt_edit = *fmt;
        scene->fmt_open = 1;
    }
}

/*
** the format opened in the editor: a built-in one gets a new name, to be
** kept as a copy
*/
static void edit(tourscene_t *scene, format_t const *fmt)
{
    scene->fmt_edit = *fmt;
    scene->fmt_edit.next = NULL;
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
    *fmt = scene->fmt_edit;
    fmt->next = next;
    db_save_formats(app->lib);
    if (scene->fmt_pick == fmt->id) {
        scene->fmt = *fmt;
        scene->fmt.next = NULL;
    }
}

/*
** back to the screen the page was opened from
*/
void tour_formats_leave(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    scene->fmt_open = 0;
    scene->fmt_ask = 0;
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
    tourscene_t *scene = app->tourscene;
    format_t added = *fmt;
    format_t *kept = NULL;

    added.id = 0;
    snprintf(added.name, TOURNEY_NAME, "%.*s (copie)", TOURNEY_NAME - 10,
        fmt->name);
    kept = format_add(app->lib, &added);
    if (!kept)
        return 1;
    db_save_formats(app->lib);
    edit(scene, kept);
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
static int row(app_t *app, format_t const *fmt, int nb)
{
    tourscene_t *scene = app->tourscene;
    float y = scroll_y(&scene->flist, nb * PAGE_ROW);
    int on = scene->fmt_open && scene->fmt_edit.id == fmt->id
        && fmt->id > 0;

    if (!scroll_seen(&scene->flist, y, 52))
        return 0;
    if (tour_choice(app, (float [4]){130, y, 560, 52}, fmt->name, on))
        edit(scene, fmt);
    if (widget_icon_tip(app, (float [4]){710, y + 4, 44, 44}, ICON_COPY,
            "Copier"))
        return copy(app, fmt);
    return fmt->id > 0 && trash(app, fmt, y);
}

static void list(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    float area[4] = {120, 212, 780, 600 + app->extra_h};
    int nb = format_builtin_count();

    for (format_t const *fmt = app->lib->formats; fmt; fmt = fmt->next)
        nb++;
    widget_text(app, "Phases", (float [3]){130, 176, 24}, &sfWhite);
    scroll_frame(&scene->flist, area, nb * PAGE_ROW - 8);
    scroll_bar_draw(app, &scene->flist);
    if (!scroll_rows_begin(app, &scene->flist))
        return;
    for (int i = 0; i < format_builtin_count(); i++)
        if (row(app, format_builtin(i), i)) {
            scroll_rows_end(app);
            return;
        }
    nb = format_builtin_count();
    for (format_t const *fmt = app->lib->formats; fmt; fmt = fmt->next) {
        if (row(app, fmt, nb))
            break;
        nb++;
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

void tour_format_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    format_t const *first = format_builtin(0);

    widget_text(app, "Formats", (float [3]){130, 115, 40}, &sfWhite);
    list(app);
    if (scene->mode != TOUR_FORMAT)
        return;
    if (widget_icon_button(app, (float [4]){130, 840 + app->extra_h, 480,
            56}, ICON_PLUS, "Nouveau format")) {
        edit(scene, first);
        scene->fmt_edit.name[0] = '\0';
    }
    if (scene->fmt_open)
        editor(app, scene);
    if (scene->mode != TOUR_FORMAT || !widget_back(app))
        return;
    if (scene->fmt_open)
        tour_format_close(app, 0);
    else
        tour_formats_leave(app);
}
