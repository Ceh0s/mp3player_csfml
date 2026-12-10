/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a match of a tournament, game after game: two cards as in a battle,
** the category drawn for the game under them; the vote goes to
** tournament_games.tsv (never to battles.log)
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

/*
** seed and games won in this match
*/
static void card_stats(app_t *app, tmatch_t const *m, int side, float x)
{
    char line[96];
    int seed = m->seeds[side] + 1;

    if (m->need > 1)
        snprintf(line, sizeof(line), "Tête de série %d   -   %d manche%s "
            "gagnée%s", seed, m->wins[side], m->wins[side] > 1 ? "s" : "",
            m->wins[side] > 1 ? "s" : "");
    else
        snprintf(line, sizeof(line), "Tête de série %d", seed);
    widget_text(app, line, (float [3]){x + 30, BATTLE_CARD_Y + 326, 22},
        &gray);
}

/*
** the whole card votes (but not its likes nor the listening, tested
** first); returns 1 if clicked
*/
static int card(app_t *app, tmatch_t const *m, int side, float x)
{
    rank_t const *rank = tour_rank(app->tourscene, m->ids[side]);
    float rect[4] = {x, BATTLE_CARD_Y, 760, BATTLE_CARD_H};
    int clicked = 0;

    if (!rank)
        return 0;
    if (app->wg->mode == WG_CLICK && (battle_likes(app, rank, x)
            || battle_listen(app, rank, x)))
        return 0;
    clicked = widget_button(app, rect, "");
    widget_image(app, image_get(app, rank, 0), (float [4]){x + 270,
        BATTLE_CARD_Y + 16, 220, 220}, rank->artist != NULL);
    widget_fit(app, rank_name(rank), (float [4]){x + 30, BATTLE_CARD_Y + 246,
        32, 700}, &sfWhite);
    if (rank->song)
        widget_fit(app, rank->song->artists ? rank->song->artists
            : "Artiste inconnu", (float [4]){x + 30, BATTLE_CARD_Y + 288, 24,
            700}, &gray);
    card_stats(app, m, side, x);
    if (app->wg->mode != WG_DRAW)
        return clicked;
    battle_likes(app, rank, x);
    battle_listen(app, rank, x);
    if (mouse_in_rect(app, rect))
        app->tourscene->hover = *rank;
    return 0;
}

/*
** side : 0 on the left, 1 on the right; back to the phase when the
** match is won (to the next phase planned when it was the last one, in
** the keyboard mode if it was on), else a new category for the next game
*/
void tour_vote(app_t *app, int side)
{
    tourscene_t *scene = app->tourscene;
    int navigate = scene->navigate;

    preview_stop(app);
    scene->focus = -1;
    tournament_vote(app->lib, scene->tour, &scene->stage,
        (int [3]){scene->match, side, scene->category});
    tour_refresh(app);
    if (scene->stage.m[scene->match].winner >= 0) {
        tour_match_leave(app);
        if (tour_phase_follow(app) && scene->mode == TOUR_BRACKET)
            scene->navigate = navigate;
        return;
    }
    scene->category = tournament_category(app->lib, scene->tour,
        &scene->stage, scene->match);
}

void tour_match_key(app_t *app, sfKeyCode code)
{
    tourscene_t *scene = app->tourscene;

    if (code == sfKeyLeft)
        scene->focus = 0;
    if (code == sfKeyRight)
        scene->focus = 1;
    if (code == sfKeyEnter && scene->focus >= 0)
        tour_vote(app, scene->focus);
}

static void header(app_t *app, tourscene_t *scene, tmatch_t const *m)
{
    char line[NAME_LEN + 64];
    char round[64];

    stage_round_name(&scene->stage, scene->match, round);
    if (scene->tour->nb_phases > 1)
        snprintf(line, sizeof(line), "Phase %d   -   %s", scene->tab + 1,
            round);
    else
        snprintf(line, sizeof(line), "%s", round);
    widget_text(app, line, (float [3]){130, 115, 40}, &sfWhite);
    if (m->need > 1)
        snprintf(line, sizeof(line), "%s   -   BO%d   -   Manche %d   -   "
            "%d - %d", scene->tour->name, m->need * 2 - 1,
            m->wins[0] + m->wins[1] + 1, m->wins[0], m->wins[1]);
    else
        snprintf(line, sizeof(line), "%s", scene->tour->name);
    widget_fit(app, line, (float [4]){130, 175, 24, 1600}, &gray);
}

void tour_match_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tmatch_t const *m = &scene->stage.m[scene->match];
    float middle = BATTLE_CARD_Y + BATTLE_CARD_H / 2 - 30;

    header(app, scene, m);
    tour_match_games(app);
    if (tournament_flaw(app->lib, scene->tour, scene->category))
        widget_text(app, "Défaut : le choix perd la manche", (float [3]){
            960 - widget_text_width(app, "Défaut : le choix perd la manche",
            22) / 2, 300, 22}, &(sfColor){255, 110, 110, 255});
    battle_category(app, scene->category);
    widget_text(app, "VS", (float [3]){930, middle, 48}, &sfWhite);
    for (int side = 0; side < 2; side++)
        if (card(app, m, side, side == 0 ? 130 : 1030)) {
            tour_vote(app, side);
            return;
        }
    if (scene->focus >= 0 && app->wg->mode == WG_DRAW)
        battle_frame(app, scene->focus == 0 ? 130 : 1030);
    widget_text(app, "Clic droit : page", (float [3]){130,
        856 + app->extra_h, 22}, &gray);
    if (widget_back(app))
        tour_match_leave(app);
}
