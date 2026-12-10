/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** page of a tournament: its name and format, the next match or its
** winner, its phases in tabs (tournament_tabs.c) and the one shown
** (tournament_bracket.c) or its players (tournament_participants.c) or
** its final standings (tournament_standings.c), the last vote taken back,
** its removal (two clicks), its name changed (pencil), its simulation
** (tournament_sim_view.c: window over the page, then games drawn)
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

/*
** the name typed in a field; Enter or the check keeps it, Escape or a
** click elsewhere (swallowed) leaves it; returns 1 if the click is used
*/
static int rename_field(app_t *app, tourscene_t *scene)
{
    widget_field(app, (float [4]){130, 110, 900, 56}, scene->rename, 1);
    if (widget_icon_tip(app, (float [4]){1046, 114, 48, 48}, ICON_CHECK,
            "Enregistrer")) {
        tour_rename_end(app, 1);
        return 1;
    }
    if (app->wg->mode != WG_CLICK)
        return app->wg->mode == WG_IDLE;
    tour_rename_end(app, 0);
    app->wg->mode = WG_IDLE;
    return 1;
}

/*
** after the line under the name, for a swiss phase shown: when it
** starts to qualify and to put out (not once the winner is written on
** the right)
*/
static void swiss_line(app_t *app, tourscene_t const *scene, float x)
{
    char line[260];
    char rounds[128];

    if (scene->page != TOUR_PAGE_PHASE || scene->stage.fmt.type != FMT_SWISS
        || scene->stage.nb_players == 0 || scene->champion != TOURNEY_TBD)
        return;
    swiss_info(&scene->stage.fmt, 0, line);
    swiss_info(&scene->stage.fmt, 1, rounds);
    rounds[0] = 'd';
    strcat(line, " : ");
    strcat(line, rounds);
    widget_fit(app, line, (float [4]){x + 40, 170, 22, 1780 - x - 40},
        &gray);
}

/*
** returns 1 if a click was used by the name
*/
static int header(app_t *app, tourscene_t *scene)
{
    tournament_t const *tour = scene->tour;
    char line[NAME_LEN];
    float width = 0;

    if (scene->renaming && rename_field(app, scene))
        return 1;
    if (!scene->renaming) {
        widget_fit(app, tour->name, (float [4]){130, 115, 40, 1000},
            &sfWhite);
        width = widget_text_width(app, tour->name, 40);
        if (widget_icon_tip(app, (float [4]){130 + (width > 1000 ? 1000
                : width) + 20, 118, 44, 44}, ICON_EDIT, "Renommer")) {
            tour_rename_start(app);
            return 1;
        }
    }
    if (tour->drawn && tour->nb_pool > 0)
        snprintf(line, sizeof(line), "%s%d %s   -   %d catégorie%s tirée%s "
            "au hasard", tier_prefix(tour->tier), tour->nb_players,
            tour->kind == KIND_SONG
            ? "musiques" : "artistes", tour->nb_pool, tour->nb_pool > 1
            ? "s" : "", tour->nb_pool > 1 ? "s" : "");
    else
        snprintf(line, sizeof(line), "%s%d %s   -   %s",
            tier_prefix(tour->tier), tour->nb_players,
            tour->kind == KIND_SONG ? "musiques" : "artistes", tour->drawn
            ? "catégories tirées au hasard" : "Tout confondu");
    widget_text(app, line, (float [3]){130, 170, 22}, &gray);
    swiss_line(app, scene, 130 + widget_text_width(app, line, 22));
    return 0;
}

/*
** "Prochain match" while it goes on, then the winner and its image
*/
static int next(app_t *app, tourscene_t *scene)
{
    rank_t const *rank = tour_rank(scene, scene->champion);
    char line[NAME_LEN + 16];

    if (!rank) {
        if (stage_next(&scene->stage) >= 0 && widget_icon_button(app,
                (float [4]){1430, 115, 350, 56}, ICON_SWORDS,
                "Prochain match")) {
            tour_play(app, stage_next(&scene->stage));
            return 1;
        }
        return 0;
    }
    widget_image(app, image_get(app, rank, 1), (float [4]){1130, 110, 72,
        72}, rank->artist != NULL);
    widget_icon(app, (float [4]){1220, 118, 56, 56}, ICON_TROPHY,
        ICON_FILLED);
    snprintf(line, sizeof(line), "%s", rank_name(rank));
    widget_fit(app, line, (float [4]){1290, 128, 30, 500}, &sfWhite);
    return 0;
}

/*
** the gestures that are not seen: right click, the action key
*/
static void keys_help(app_t *app, tourscene_t const *scene, float y)
{
    char line[96];
    char key[32];

    widget_text(app, "Clic droit sur un nom : sa page",
        (float [3]){620, y + 2, 20}, &gray);
    if (scene->navigate)
        snprintf(line, sizeof(line), "Entrée : jouer ce match");
    else
        snprintf(line, sizeof(line), "%s : choisir un match au clavier",
            key_name(app->lib->settings.keys[SC_ACTION], key));
    if (stage_next(&scene->stage) >= 0)
        widget_text(app, line, (float [3]){620, y + 30, 20}, &gray);
}

/*
** a planned phase launched by the last vote of the one before, without a
** game yet
*/
static int followed(app_t *app, tourscene_t const *scene)
{
    tplan_t const *plan = tournament_plan(app->lib, scene->tour);

    return scene->tab > 0 && scene->tab == scene->tour->nb_phases - 1
        && plan && scene->tab < plan->nb_phases;
}

/*
** the last vote of the last phase, or this phase while it has none (with
** the vote that launched it when it was planned);
** returns 1 if the phase was removed
*/
static int take_back(app_t *app, tourscene_t *scene, float y)
{
    tournament_t *tour = scene->tour;
    float rect[4] = {130, y, 440, 56};
    int vote = followed(app, scene);

    if (tour_sim_undoable(scene)) {
        if (widget_icon_button(app, rect, ICON_UNDO,
                "Annuler la simulation")) {
            tour_sim_undo(app);
            return 1;
        }
        return 0;
    }
    if (tournament_can_undo(tour, scene->tab)) {
        if (widget_icon_button(app, rect, ICON_UNDO,
                "Annuler le dernier vote")) {
            scene->remove_ask = 0;
            tournament_undo(app->lib, tour, &scene->stage);
            tour_refresh(app);
        }
        return 0;
    }
    if (scene->tab != tour->nb_phases - 1 || !widget_icon_button(app, rect,
            vote ? ICON_UNDO : ICON_MINUS, vote ? "Annuler le dernier vote"
            : "Retirer cette phase"))
        return 0;
    tournament_phase_drop(tour);
    db_save_tournaments(app->lib);
    tour_open(app, tour);
    if (vote) {
        tournament_undo(app->lib, tour, &scene->stage);
        tour_refresh(app);
        scene->cursor = stage_next(&scene->stage);
        tour_follow(app, 0);
    }
    return 1;
}

/*
** "Simuler" while the last phase has a match to play; during the
** simulation, the games already drawn
*/
static void simulate(app_t *app, tourscene_t *scene, float y)
{
    char line[48];
    char key[32];

    if (scene->sim_running) {
        snprintf(line, sizeof(line), "Simulation : %d manches",
            scene->sim_count);
        widget_text(app, line, (float [3]){1020, y + 14, 24}, &sfWhite);
        return;
    }
    snprintf(line, sizeof(line), "Simuler (%s)",
        key_name(app->lib->settings.keys[SC_SIMULATE], key));
    if (tour_sim_ready(scene) && widget_icon_button(app,
            (float [4]){1040, y, 320, 56}, ICON_DICE, line))
        tour_sim_open(app);
}

/*
** returns 1 if the tournament was removed
*/
static int bottom(app_t *app, tourscene_t *scene)
{
    float y = 840 + app->extra_h;

    if (take_back(app, scene, y))
        return 1;
    simulate(app, scene, y);
    if (scene->sim_open)
        return 0;
    if (scene->page == TOUR_PAGE_PHASE)
        keys_help(app, scene, y);
    else
        widget_text(app, "Clic droit sur un nom : sa page",
            (float [3]){620, y + 2, 20}, &gray);
    if (!widget_icon_button(app, (float [4]){1380, y, 400, 56}, ICON_TRASH,
            scene->remove_ask ? "Confirmer la suppression"
            : "Supprimer le tournoi"))
        return 0;
    if (!scene->remove_ask) {
        scene->remove_ask = 1;
        return 0;
    }
    tournament_remove(app->lib, scene->tour);
    db_save_tournaments(app->lib);
    tour_back_to_list(app);
    return 1;
}

/*
** the page under the window of the simulation
*/
static void page_view(app_t *app, tourscene_t *scene)
{
    if (header(app, scene) || next(app, scene) || tour_tabs(app)
        || bottom(app, scene))
        return;
    if (scene->page == TOUR_PAGE_PLAYERS)
        tour_participants_view(app);
    else if (scene->page == TOUR_PAGE_STANDINGS)
        tour_standings_view(app);
    else
        tour_bracket_rounds(app);
    if (scene->mode == TOUR_BRACKET && widget_back(app))
        tour_back_to_list(app);
}

void tour_bracket_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    if (app->wg->mode == WG_CLICK && (scene->sim_open || scene->sim_running
            || scene->info >= 0)) {
        if (scene->sim_open)
            tour_sim_panel(app);
        else if (scene->info >= 0 && !scene->sim_running)
            tour_info_panel(app);
        return;
    }
    page_view(app, scene);
    if (scene->sim_open && scene->mode == TOUR_BRACKET)
        tour_sim_panel(app);
    else if (scene->info >= 0 && scene->mode == TOUR_BRACKET)
        tour_info_panel(app);
}
