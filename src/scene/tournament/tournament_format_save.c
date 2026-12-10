/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** "Sauvegarder le format", in the editor of a free bracket and under the
** settings of a phase (added, planned or of a template): the format of
** the author it comes from is changed in the list, any other one is added
** under a name typed here; dimmed when the list already has it; without
** it the changes are only those of the tournament (or template) edited
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};
static const sfColor red = {255, 110, 110, 255};

static format_t const *named(library_t const *lib, char const *name)
{
    for (int i = 0; i < format_count(lib); i++)
        if (strcmp(format_at(lib, i)->name, name) == 0)
            return format_at(lib, i);
    return NULL;
}

/*
** the format of the list fmt comes from: by its id, else by its name (a
** copy read from the disk has no id); the one opened in the page of the
** formats has a name being typed, only its id counts
*/
static format_t const *origin(app_t *app, format_t const *fmt)
{
    format_t const *from = fmt->id > 0 ? format_by_id(app->lib, fmt->id)
        : NULL;

    if (from || fmt == &app->tourscene->fmt_edit)
        return from;
    return named(app->lib, fmt->name);
}

/*
** its format of the list changed in its place, its name kept (except
** from the page of the formats, where it is edited); the phase being
** added takes the changes if it uses this format
*/
static void update(app_t *app, format_t *fmt, format_t *from)
{
    tourscene_t *scene = app->tourscene;
    format_t *next = from->next;
    int id = from->id;

    if (fmt != &scene->fmt_edit || fmt->name[0] == '\0')
        snprintf(fmt->name, TOURNEY_NAME, "%s", from->name);
    fmt->id = id;
    if (format_set(from, fmt) == 84)
        return;
    from->next = next;
    custom_group_clear(from);
    db_save_formats(app->lib);
    if (fmt == &scene->fmt_edit && scene->fmt_pick == id)
        format_set(&scene->fmt, from);
}

/*
** Enter or the check: the format is added under the name typed (refused
** if it is empty or taken)
*/
void tour_format_save_end(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    format_t *fmt = scene->fmt_saving;
    format_t *added = NULL;

    if (!fmt || scene->save_name[0] == '\0'
        || named(app->lib, scene->save_name))
        return;
    scene->fmt_saving = NULL;
    snprintf(fmt->name, TOURNEY_NAME, "%s", scene->save_name);
    fmt->id = 0;
    added = format_add(app->lib, fmt);
    if (!added)
        return;
    custom_group_clear(added);
    fmt->id = added->id;
    if (fmt == &scene->fmt)
        scene->fmt_pick = added->id;
    db_save_formats(app->lib);
}

/*
** a click out of the name being typed gives it up (before the screen
** gets the click: the format may not be shown anymore after it)
*/
void tour_format_save_click(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    if (scene->fmt_saving && !mouse_in_rect(app, scene->save_rect))
        scene->fmt_saving = NULL;
}

static void name_field(app_t *app, float const *rect)
{
    tourscene_t *scene = app->tourscene;

    memcpy(scene->save_rect, rect, sizeof(scene->save_rect));
    if (named(app->lib, scene->save_name))
        widget_text(app, "Nom déjà pris", (float [3]){rect[0], rect[1] - 30,
            20}, &red);
    widget_field(app, (float [4]){rect[0], rect[1], rect[2] - 60, rect[3]},
        scene->save_name, 1);
    if (widget_icon_tip(app, (float [4]){rect[0] + rect[2] - 48, rect[1] + 6,
            44, 44}, ICON_CHECK, "Sauvegarder"))
        tour_format_save_end(app);
}

static void dimmed(app_t *app, float const *rect, char const *text)
{
    if (app->wg->mode == WG_DRAW)
        widget_icon(app, (float [4]){rect[0] + 8, rect[1] + 4, 48, 48},
            ICON_SAVE, ICON_DIM);
    widget_text(app, text, (float [3]){rect[0] + 70, rect[1] + 14, 24},
        &gray);
}

/*
** rect = {x, y, w, 56}; a name of the author is proposed again, not that
** of a built-in format
*/
void tour_format_save(app_t *app, format_t *fmt, float const *rect)
{
    tourscene_t *scene = app->tourscene;
    format_t const *from = origin(app, fmt);
    char why[96];

    if (scene->fmt_saving == fmt) {
        name_field(app, rect);
        return;
    }
    if (from && format_same(fmt, from)) {
        dimmed(app, rect, "Format sauvegardé");
        return;
    }
    if (fmt->type == FMT_CUSTOM && custom_problem(fmt, why)) {
        dimmed(app, rect, "Sauvegarder le format");
        return;
    }
    if (!widget_icon_button(app, rect, ICON_SAVE, "Sauvegarder le format"))
        return;
    if (from && from->id > 0) {
        update(app, fmt, (format_t *)from);
        return;
    }
    scene->fmt_saving = fmt;
    snprintf(scene->save_name, TOURNEY_NAME, "%s", from ? "" : fmt->name);
}
