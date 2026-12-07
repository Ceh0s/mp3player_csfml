/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** creation of a tournament from the VRS: its players by their points,
** the invited ones checked (vrs_quotas.c); right column when "Régions"
** is open: the rankings and playlists to share the places between,
** with the quota of each one checked
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

/*
** the invited ones are checked again (the checks made by hand are lost)
*/
void tour_vrs_invite(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    vrs_invite_t inv = {0};

    if (!scene->invited || !scene->region_of)
        return;
    if (scene->invites > scene->nb_cands)
        scene->invites = scene->nb_cands;
    inv = (vrs_invite_t){scene->draft.kind, scene->vrs, scene->nb_vrs,
        scene->invites, app->lib->settings.vrs_mixed, scene->regions,
        scene->nb_regions, {0}, scene->invited, scene->region_of};
    if (vrs_invite(app->lib, &inv) == 84)
        return;
    memcpy(scene->quotas, inv.quotas, sizeof(scene->quotas));
    for (int i = 0; i < scene->nb_cands; i++)
        scene->cands[i].checked = scene->invited[scene->cands[i].vrs];
    scene->swap = -1;
}

/*
** the players of the VRS of the kind chosen, by their points (or their
** mixed scores, Elo in the general ranking); as many invited as the
** template has players (16 without one)
*/
void tour_vrs_candidates(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tplan_t const *plan = plan_by_id(app->lib, scene->draft.plan);
    tour_cand_t *cand = NULL;

    tour_vrs_load(app, scene->draft.kind);
    if (app->lib->settings.vrs_mixed)
        tour_vrs_mix(app, BOARD_GENERAL);
    free(scene->invited);
    free(scene->region_of);
    scene->cands = calloc(scene->nb_vrs + 1, sizeof(tour_cand_t));
    scene->invited = calloc(scene->nb_vrs + 1, 1);
    scene->region_of = calloc(scene->nb_vrs + 1, sizeof(int));
    if (!scene->cands || !scene->invited || !scene->region_of)
        return;
    for (int i = 0; i < scene->nb_vrs; i++) {
        cand = &scene->cands[scene->nb_cands];
        tour_rank_of(app->lib, scene->draft.kind, scene->vrs[i].id,
            &cand->rank);
        if (!cand->rank.song && !cand->rank.artist)
            continue;
        cand->rank.rating = app->lib->settings.vrs_mixed
            ? scene->vrs[i].mixed : scene->vrs[i].points;
        cand->vrs = i;
        scene->nb_cands++;
    }
    scene->invites = plan ? plan_total(plan) : 16;
    tour_vrs_invite(app);
    tour_cands_order(scene, scene->draft.seeding);
}

/*
** index of the ranking in the regions chosen, -1 if it is not one
*/
static int region_index(tourscene_t const *scene, int board)
{
    for (int i = 0; i < scene->nb_regions; i++)
        if (scene->regions[i] == board)
            return i;
    return -1;
}

static void toggle(app_t *app, int board)
{
    tourscene_t *scene = app->tourscene;
    int at = region_index(scene, board);

    if (at >= 0) {
        scene->nb_regions--;
        for (int i = at; i < scene->nb_regions; i++)
            scene->regions[i] = scene->regions[i + 1];
    } else if (scene->nb_regions < MAX_REGIONS) {
        scene->regions[scene->nb_regions] = board;
        scene->nb_regions++;
    }
    tour_vrs_invite(app);
}

static void row(app_t *app, board_t const *board, float y)
{
    tourscene_t *scene = app->tourscene;
    int at = region_index(scene, board->id);
    char text[32];

    if (widget_icon(app, (float [4]){960, y + 4, 40, 40}, ICON_CHECK,
            at >= 0 ? ICON_FILLED : ICON_DIM)) {
        toggle(app, board->id);
        return;
    }
    widget_fit(app, board->name, (float [4]){1020, y + 8, 26, 560},
        at >= 0 ? &sfWhite : &gray);
    if (at < 0)
        return;
    snprintf(text, sizeof(text), "%d place%s", scene->quotas[at],
        scene->quotas[at] > 1 ? "s" : "");
    widget_text(app, text, (float [3]){1620, y + 12, 22}, &gray);
}

void tour_regions_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    float top = 200;
    float area[4] = {950, top, 840, CONTENT_BOTTOM + app->extra_h - top};
    int nb = 0;
    float y = 0;

    widget_text(app, "Régions", (float [3]){960, 140, 26}, &sfWhite);
    for (board_t const *b = app->lib->boards; b; b = b->next)
        nb += b->id != BOARD_GENERAL;
    scroll_frame(&scene->list, area, nb * 56);
    scroll_bar_draw(app, &scene->list);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    nb = 0;
    for (board_t const *b = app->lib->boards; b; b = b->next) {
        if (b->id == BOARD_GENERAL)
            continue;
        y = scroll_y(&scene->list, nb * 56);
        nb++;
        if (scroll_seen(&scene->list, y, 48))
            row(app, b, y);
    }
    scroll_rows_end(app);
}
