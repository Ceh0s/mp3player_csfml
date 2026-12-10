/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** games of a match played (tournament_game.c): a window over the page of
** the tournament, opened by a click on a match that is over, lists them
** (category, winner, in blue if simulated); the screen of a match being
** played writes its games already played and the categories left
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};
static const sfColor sim_color = {110, 180, 255, 255};
static const sfColor panel_color = {25, 25, 30, 245};

    #define INFO_X 560
    #define INFO_Y 200
    #define INFO_W 800
    #define INFO_ROW 44

/*
** games of the match m[index] (allocated, NULL if it has none)
*/
static int *games_of(tourscene_t const *scene, int index, int *nb)
{
    stage_t const *st = &scene->stage;
    int *games = malloc((st->first[index + 1] - st->first[index] + 1)
        * sizeof(int));

    *nb = games ? tournament_match_games(scene->tour, st, index, games) : 0;
    return games;
}

static char const *player_name(tourscene_t const *scene, int id)
{
    rank_t const *rank = tour_rank(scene, id);

    return rank ? rank_name(rank) : "-";
}

/*
** "Peak : name, Émotion : name" (buf : size bytes)
*/
static void games_line(tourscene_t const *scene, int const *games, int nb,
    char *buf)
{
    tgame_t const *game = NULL;
    int len = 0;

    buf[0] = '\0';
    for (int i = 0; i < nb && len < 500; i++) {
        game = &scene->tour->games[games[i]];
        len += snprintf(buf + len, 512 - len, "%s%s : %s", i > 0 ? ",   "
            : "", game->category, player_name(scene, game->winner));
    }
}

static void left_line(app_t *app, tourscene_t const *scene, char *buf)
{
    int left[MAX_CATEGORIES];
    int nb = tournament_left_categories(app->lib, scene->tour,
        &scene->stage, scene->match, left);
    int len = snprintf(buf, 512, "Reste :");

    for (int i = 0; i < nb && len < 500; i++)
        len += snprintf(buf + len, 512 - len, "%s %s", i > 0 ? "," : "",
            category_name(app->lib, left[i]));
}

/*
** under the header of a match being played, once it has a game
*/
void tour_match_games(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int nb = 0;
    int *games = NULL;
    char line[512];

    if (app->wg->mode != WG_DRAW)
        return;
    games = games_of(scene, scene->match, &nb);
    if (nb > 0) {
        games_line(scene, games, nb, line);
        widget_fit(app, line, (float [4]){130, 225, 24, 1650}, &sfWhite);
        left_line(app, scene, line);
        if (strcmp(line, "Reste :") != 0)
            widget_fit(app, line, (float [4]){130, 265, 22, 1650}, &gray);
    }
    free(games);
}

/*
** a match whose winner is known and that was played (no bye)
*/
int tour_info_can(stage_t const *st, int index)
{
    tmatch_t const *m = &st->m[index];

    return !m->skip && m->winner >= 0 && m->ids[0] >= 0 && m->ids[1] >= 0;
}

static void side_row(app_t *app, tmatch_t const *m, int s, float y)
{
    tourscene_t *scene = app->tourscene;
    sfColor const *color = m->winner == s ? &sfWhite : &gray;
    rank_t const *rank = tour_rank(scene, m->ids[s]);
    char text[16];

    if (rank)
        widget_image(app, image_get(app, rank, 1), (float [4]){INFO_X + 40,
            y, 34, 34}, rank->artist != NULL);
    widget_fit(app, player_name(scene, m->ids[s]), (float [4]){INFO_X + 88,
        y, 26, INFO_W - 208}, color);
    snprintf(text, sizeof(text), "%d", m->wins[s]);
    widget_text(app, text, (float [3]){INFO_X + INFO_W - 70, y, 26}, color);
}

static void game_row(app_t *app, tgame_t const *game, int n, float y)
{
    sfColor const *color = game->sim ? &sim_color : &sfWhite;
    char text[32];

    snprintf(text, sizeof(text), "Manche %d", n);
    widget_text(app, text, (float [3]){INFO_X + 40, y, 22}, &gray);
    widget_fit(app, game->category, (float [4]){INFO_X + 180, y, 22, 250},
        color);
    widget_fit(app, player_name(app->tourscene, game->winner),
        (float [4]){INFO_X + 450, y, 22, INFO_W - 490}, color);
}

static void info_draw(app_t *app, tourscene_t *scene, float h)
{
    tmatch_t const *m = &scene->stage.m[scene->info];
    int nb = 0;
    int *games = games_of(scene, scene->info, &nb);
    char name[64];

    widget_rect(app, (float [4]){INFO_X, INFO_Y, INFO_W, h}, &panel_color);
    stage_round_name(&scene->stage, scene->info, name);
    widget_fit(app, name, (float [4]){INFO_X + 40, INFO_Y + 30, 30,
        INFO_W - 80}, &sfWhite);
    side_row(app, m, 0, INFO_Y + 90);
    side_row(app, m, 1, INFO_Y + 130);
    for (int i = 0; i < nb; i++)
        game_row(app, &scene->tour->games[games[i]], i + 1,
            INFO_Y + 200 + i * INFO_ROW);
    free(games);
    if (mouse_in_rect(app, (float [4]){INFO_X, INFO_Y, INFO_W, h}))
        memset(&scene->hover, 0, sizeof(rank_t));
}

/*
** the window of the match scene->info; a click out of it closes it
*/
void tour_info_panel(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int nb = 0;
    int *games = games_of(scene, scene->info, &nb);
    float h = 230 + nb * INFO_ROW;

    free(games);
    if (app->wg->mode == WG_DRAW)
        info_draw(app, scene, h);
    focus_begin(app, FOCUS_INFO);
    if (widget_icon_tip(app, (float [4]){INFO_X + INFO_W + 12, INFO_Y, 48,
            48}, ICON_CLOSE, "Fermer")
        || (app->wg->mode == WG_CLICK && !mouse_in_rect(app,
            (float [4]){INFO_X, INFO_Y, INFO_W, h})))
        scene->info = -1;
    focus_end(app);
    if (app->wg->mode == WG_CLICK)
        app->wg->mode = WG_IDLE;
}
