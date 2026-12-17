/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** tournaments screen: list of the tournaments, creation of one, its
** bracket and the match in play (drawn with the widgets); Escape goes
** back from the match to the bracket, then to the list
*/

#include "mp3player.h"

/*
** back from a page, what was shown before is shown again
*/
int tour_init(app_t *app)
{
    float panel[4] = {87, 110, 1745, PANEL_H};
    sfColor dark = {0, 0, 0, 140};
    tournament_t *tour = NULL;

    app->tourscene = calloc(1, sizeof(tourscene_t));
    if (!app->tourscene)
        return 84;
    app->tourscene->bg = background_create(BG_BLUR_PATH,
        &app->tourscene->bg_texture);
    app->tourscene->panel = rect_create(panel, &dark);
    if (!app->tourscene->bg || !app->tourscene->panel)
        return 84;
    app->tourscene->swap = -1;
    app->tourscene->focus = -1;
    app->tourscene->cursor = -1;
    app->tourscene->anchor = -1;
    app->tourscene->info = -1;
    app->tourscene->champion = TOURNEY_TBD;
    tour = tournament_by_id(app->lib, app->tourney_open);
    if (tour && tour_open(app, tour) == 84)
        return 84;
    tour_keep_restore(app);
    return 0;
}

static void build(app_t *app)
{
    void (*const screens[8])(app_t *) = {&tour_list_view, &tour_create_view,
        &tour_bracket_view, &tour_match_view, &tour_phase_view,
        &tour_format_view, &tour_vrs_view, &tour_bedit_view};

    screens[app->tourscene->mode](app);
}

static void escape(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    if (scene->sim_running)
        tour_sim_stop(app);
    else if (scene->sim_open)
        scene->sim_open = 0;
    else if (scene->info >= 0)
        scene->info = -1;
    else if (scene->fmt_saving)
        scene->fmt_saving = NULL;
    else if (scene->renaming)
        tour_rename_end(app, 0);
    else if (scene->find_open && (scene->mode == TOUR_BRACKET
            || scene->mode == TOUR_VRS))
        tour_find_close(app);
    else if (scene->mode == TOUR_BEDIT && scene->bedit.col_edit >= 0)
        tour_bedit_name_end(app, 0);
    else if (scene->mode == TOUR_BEDIT && !tour_bedit_deselect(app))
        tour_bedit_close(app);
    else if (scene->mode == TOUR_FORMAT && scene->plan_open)
        tour_plan_back(app);
    else if (scene->mode == TOUR_FORMAT && scene->fmt_open)
        tour_format_close(app, 0);
    else if (scene->mode == TOUR_FORMAT)
        tour_formats_leave(app);
    else if (scene->mode == TOUR_PHASE)
        tour_phase_leave(app);
    else if (scene->mode == TOUR_CREATE)
        tour_create_back(app);
    else if (scene->mode == TOUR_BRACKET && scene->navigate)
        scene->navigate = 0;
    else if (scene->mode == TOUR_LIST)
        scene_back(app);
    else if (scene->mode == TOUR_MATCH)
        tour_match_leave(app);
    else if (scene->mode != TOUR_VRS || !tour_records_back(app))
        tour_back_to_list(app);
}

static float wheel_step(tourscene_t const *scene)
{
    if (scene->mode == TOUR_BRACKET)
        return scene->page == TOUR_PAGE_PHASE ? TOUR_UNIT : 64;
    if (scene->mode == TOUR_VRS)
        return 64;
    return scene->mode == TOUR_LIST ? 62 : 56;
}

/*
** in the bracket: the action key moves the cursor with the arrows, else
** Enter plays the next match (or goes on to the next phase planned,
** once this one is played) and left / right move it in width (not
** over the players or the standings)
*/
static void bracket_key(app_t *app, sfKeyCode code)
{
    tourscene_t *scene = app->tourscene;

    if (scene->renaming) {
        if (code == sfKeyEnter)
            tour_rename_end(app, 1);
        return;
    }
    if (code == sfKeyEnter && tour_can_follow(app)) {
        tour_phase_follow(app);
        return;
    }
    if (scene->page != TOUR_PAGE_PHASE)
        return;
    if ((int)code == app->lib->settings.keys[SC_ACTION]) {
        tour_navigate_toggle(app);
        return;
    }
    if (tour_navigate_key(app, code))
        return;
    if (code == sfKeyEnter)
        tour_play(app, stage_next(&scene->stage));
    if (code == sfKeyLeft || code == sfKeyRight)
        tour_x_by(app, (code == sfKeyLeft ? -1 : 1)
            * tour_column_w(&scene->stage));
}

static void key(app_t *app, sfKeyEvent const *event)
{
    tourscene_t *scene = app->tourscene;
    sfKeyCode code = event->code;

    if (tour_find_key(app, event))
        return;
    if (code == sfKeyEscape) {
        escape(app);
        return;
    }
    if (scene->mode == TOUR_BRACKET && tour_sim_key(app, code))
        return;
    if (scene->sim_open || scene->sim_running)
        return;
    if (scene->info >= 0) {
        if (!focus_key(app, code) && code == sfKeyEnter)
            focus_click(app, &tour_info_panel);
        return;
    }
    if (scene->fmt_saving) {
        if (code == sfKeyEnter)
            tour_format_save_end(app);
        return;
    }
    if (scene->mode == TOUR_BEDIT && scene->bedit.col_edit >= 0
        && code == sfKeyEnter)
        tour_bedit_name_end(app, 1);
    if (scene->mode == TOUR_BEDIT
        && (int)code == app->lib->settings.keys[SC_DELETE])
        tour_bedit_delete(app);
    if (scene->mode == TOUR_BEDIT)
        tour_bedit_arrow(app, code);
    if (scene->mode == TOUR_MATCH)
        tour_match_key(app, code);
    else if (scene->mode == TOUR_BRACKET)
        bracket_key(app, code);
}

/*
** Shift + wheel (or a wheel in width) moves the bracket in width
*/
static void wheel(app_t *app, sfMouseWheelScrollEvent const *event)
{
    tourscene_t *scene = app->tourscene;
    int across = event->wheel == sfMouseHorizontalWheel
        || sfKeyboard_isKeyPressed(sfKeyLShift)
        || sfKeyboard_isKeyPressed(sfKeyRShift);

    if (scene->mode == TOUR_BEDIT) {
        if (across && !app->arrow_key)
            tour_bedit_wheel_x(app, event->delta);
        else
            scroll_wheel(app, &scene->bedit.list, event->delta, TOUR_UNIT);
        return;
    }
    if (scene->plan_seen && app->mouse.x >= scene->plan_rows.area[0]) {
        scroll_wheel(app, &scene->plan_rows, event->delta, PLAN_ROW);
        return;
    }
    if (scene->mode == TOUR_BRACKET && scene->page == TOUR_PAGE_PHASE
        && across && !app->arrow_key) {
        tour_x_by(app, -event->delta * tour_column_w(&scene->stage) / 2);
        return;
    }
    if ((scene->mode == TOUR_PHASE || scene->mode == TOUR_FORMAT)
        && app->mouse.x < 920) {
        scroll_wheel(app, &scene->flist, event->delta, 60);
        return;
    }
    scroll_wheel(app, &scene->list, event->delta, wheel_step(scene));
}

void tour_event(app_t *app, sfEvent *event)
{
    tourscene_t *scene = app->tourscene;

    if (event->type == sfEvtTextEntered && scene->fmt_saving) {
        text_input_n(app, scene->save_name, TOURNEY_NAME,
            event->text.unicode);
        return;
    }
    if (event->type == sfEvtTextEntered && scene->mode == TOUR_CREATE)
        tour_create_text(app, event->text.unicode);
    if (event->type == sfEvtTextEntered && scene->mode == TOUR_VRS)
        tour_records_type(app, event->text.unicode);
    if (event->type == sfEvtTextEntered && scene->mode == TOUR_BEDIT)
        tour_bedit_type(app, event->text.unicode);
    if (event->type == sfEvtTextEntered && scene->renaming)
        text_input_n(app, scene->rename, TOURNEY_NAME, event->text.unicode);
    if (event->type == sfEvtTextEntered && scene->mode == TOUR_FORMAT
        && scene->plan_open)
        text_input_n(app, scene->plan_edit.name, TOURNEY_NAME,
            event->text.unicode);
    if (event->type == sfEvtTextEntered && scene->mode == TOUR_FORMAT
        && scene->fmt_open)
        text_input_n(app, scene->fmt_edit.name, TOURNEY_NAME,
            event->text.unicode);
    if (event->type == sfEvtKeyPressed && event->key.code == sfKeyEscape
        && scene->plan_drag) {
        scene->plan_drag = 0;
        return;
    }
    if (event->type == sfEvtKeyPressed)
        key(app, &event->key);
    if (event->type == sfEvtMouseWheelScrolled)
        wheel(app, &event->mouseWheelScroll);
    if (event->type == sfEvtMouseButtonReleased
        && event->mouseButton.button == sfMouseRight
        && scene->mode == TOUR_BEDIT) {
        scene->bedit.right = 1;
        app->wg->mode = WG_CLICK;
        build(app);
        app->wg->mode = WG_DRAW;
        scene->bedit.right = 0;
        return;
    }
    if (event->type == sfEvtMouseButtonReleased
        && event->mouseButton.button == sfMouseRight)
        tour_right_click(app);
    if (event->type == sfEvtMouseButtonPressed
        && event->mouseButton.button == sfMouseLeft)
        tour_plan_press(app);
    if (event->type != sfEvtMouseButtonReleased
        || event->mouseButton.button != sfMouseLeft || tour_plan_release(app))
        return;
    tour_format_save_click(app);
    app->wg->mode = WG_CLICK;
    build(app);
    app->wg->mode = WG_DRAW;
}

void tour_update(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    scroll_grab(app, &scene->list);
    scroll_update(app, &scene->list);
    if (scene->mode == TOUR_PHASE || scene->mode == TOUR_FORMAT) {
        scroll_grab(app, &scene->flist);
        scroll_update(app, &scene->flist);
    }
    if (scene->plan_seen) {
        tour_plan_drag_scroll(app);
        scroll_grab(app, &scene->plan_rows);
        scroll_update(app, &scene->plan_rows);
    }
    if (scene->mode == TOUR_BRACKET)
        tour_x_update(app);
    if (scene->mode == TOUR_BEDIT) {
        tour_bedit_drag(app);
        scroll_grab(app, &scene->bedit.list);
        scroll_update(app, &scene->bedit.list);
    }
    tour_sim_update(app);
    tour_find_update(app);
    if (scene->navigate)
        scene->blink = (scene->blink + app->delta_us) % FOCUS_BLINK;
}

void tour_draw(app_t *app)
{
    background_draw(app, app->tourscene->bg);
    sfRenderWindow_drawRectangleShape(app->window, app->tourscene->panel,
        NULL);
    app->wg->mode = WG_DRAW;
    memset(&app->tourscene->hover, 0, sizeof(rank_t));
    app->tourscene->plan_seen = NULL;
    tour_find_begin(app);
    build(app);
    tour_find_end(app);
    widget_tip_draw(app);
}

void tour_layout(app_t *app)
{
    sfVector2f size = {1745, PANEL_H + app->extra_h};

    background_layout(app, app->tourscene->bg);
    sfRectangleShape_setSize(app->tourscene->panel, size);
}

void tour_destroy(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    if (!scene)
        return;
    preview_stop(app);
    tour_keep_save(app);
    tour_records_free(scene);
    if (scene->bg)
        sfSprite_destroy(scene->bg);
    if (scene->bg_texture)
        sfTexture_destroy(scene->bg_texture);
    if (scene->panel)
        sfRectangleShape_destroy(scene->panel);
    free(scene->cands);
    free(scene->ranks);
    free(scene->final);
    free(scene->unfold);
    free(scene->stat_vals);
    free(scene->card_tab);
    free(scene->list_count);
    free(scene->vrs);
    free(scene->vrs_rows);
    free(scene->invited);
    free(scene->region_of);
    free(scene->hits);
    plan_phases_free(&scene->plan_edit);
    plan_phases_free(&scene->draft_plan);
    format_clear(&scene->fmt);
    format_clear(&scene->fmt_edit);
    stage_free(&scene->stage);
    stage_free(&scene->bedit.stage);
    free(scene->bedit.origins.list);
    free(scene->origins.list);
    free(scene);
    app->tourscene = NULL;
}
