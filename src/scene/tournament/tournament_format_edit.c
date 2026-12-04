/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a format of the author changed (pencil in the list of the formats):
** its name and its settings, kept by "Enregistrer"; the phases already
** played keep their own copy
*/

#include "mp3player.h"

void tour_format_edit(app_t *app, int id)
{
    tourscene_t *scene = app->tourscene;
    format_t const *fmt = format_by_id(app->lib, id);

    if (!fmt || id <= 0)
        return;
    scene->fmt_edit = *fmt;
    scene->fmt_ask = 0;
    scene->fmt_saving = 0;
    scene->mode = TOUR_FORMAT;
}

/*
** save : 1 to keep the changes (not with an empty name); the phase being
** added takes them if it used this format
*/
void tour_format_leave(app_t *app, int save)
{
    tourscene_t *scene = app->tourscene;
    format_t *fmt = (format_t *)format_by_id(app->lib, scene->fmt_edit.id);
    format_t *next = NULL;

    scene->mode = TOUR_PHASE;
    if (!save || !fmt || scene->fmt_edit.name[0] == '\0')
        return;
    next = fmt->next;
    *fmt = scene->fmt_edit;
    fmt->next = next;
    db_save_formats(app->lib);
    if (scene->fmt_pick == fmt->id) {
        scene->fmt = *fmt;
        scene->fmt.next = NULL;
    }
}

void tour_format_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    float y = 840 + app->extra_h;

    widget_text(app, "Modifier le format", (float [3]){130, 115, 40},
        &sfWhite);
    widget_text(app, "Nom", (float [3]){130, 180, 24}, &sfWhite);
    widget_field(app, (float [4]){130, 212, 760, 52}, scene->fmt_edit.name,
        !app->search.focus);
    tour_format_settings(app, &scene->fmt_edit, 300);
    if (widget_icon_button(app, (float [4]){1430, y, 350, 56}, ICON_SAVE,
            "Enregistrer")) {
        tour_format_leave(app, 1);
        return;
    }
    if (widget_back(app))
        tour_format_leave(app, 0);
}
