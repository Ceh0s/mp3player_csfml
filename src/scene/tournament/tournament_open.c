/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** going from the list of the tournaments to the bracket of one, to a
** match and back; players of the tournament shown
*/

#include "mp3player.h"

/*
** song (resolved: a merged one shows the one it was merged into) or
** artist of a raw id
*/
void tour_rank_of(library_t *lib, elo_kind_t kind, int id, rank_t *rank)
{
    memset(rank, 0, sizeof(rank_t));
    if (kind == KIND_SONG)
        rank->song = song_resolve(lib, song_by_id(lib, id));
    else
        rank->artist = artist_by_id(lib, id);
}

int tour_open(app_t *app, tournament_t *tour)
{
    tourscene_t *scene = app->tourscene;

    preview_stop(app);
    if (bracket_build(tour, &scene->bracket) == 84)
        return 84;
    free(scene->ranks);
    scene->ranks = calloc(tour->nb_players + 1, sizeof(rank_t));
    if (!scene->ranks)
        return 84;
    for (int i = 0; i < tour->nb_players; i++)
        tour_rank_of(app->lib, tour->kind, tour->players[i], &scene->ranks[i]);
    scene->tour = tour;
    scene->mode = TOUR_BRACKET;
    scene->remove_ask = 0;
    scene->navigate = 0;
    scene->renaming = 0;
    scroll_jump(&scene->list, 0);
    scene->x_pos = 0;
    scene->x_to = 0;
    scene->cursor = bracket_next(&scene->bracket);
    tour_follow(app, 0);
    app->tourney_open = tour->id;
    return 0;
}

void tour_back_to_list(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    preview_stop(app);
    scene->mode = TOUR_LIST;
    scene->tour = NULL;
    scene->navigate = 0;
    scene->renaming = 0;
    free(scene->cands);
    scene->cands = NULL;
    scene->nb_cands = 0;
    app->tourney_open = 0;
    scroll_jump(&scene->list, 0);
}

/*
** seed of a player (1 = the first), 0 if it is not one
*/
int tour_seed(tournament_t const *tour, int id)
{
    for (int i = 0; i < tour->nb_players; i++)
        if (tour->players[i] == id)
            return i + 1;
    return 0;
}

/*
** rank of a player of the tournament shown, NULL for a bye or a player
** not known yet
*/
rank_t const *tour_rank(tourscene_t const *scene, int id)
{
    int seed = id >= 0 ? tour_seed(scene->tour, id) : 0;

    return seed > 0 ? &scene->ranks[seed - 1] : NULL;
}

/*
** the match m[index] is played: a category is drawn for its game
*/
void tour_play(app_t *app, int index)
{
    tourscene_t *scene = app->tourscene;

    if (index < 0 || !bracket_playable(&scene->bracket, index))
        return;
    preview_stop(app);
    scene->match = index;
    scene->category = tournament_category(app->lib, scene->tour,
        &scene->bracket, index);
    scene->focus = -1;
    scene->mode = TOUR_MATCH;
}

/*
** back to the bracket, the cursor on the match left (out of the keyboard
** mode once no match is left to play)
*/
void tour_match_leave(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    preview_stop(app);
    scene->mode = TOUR_BRACKET;
    scene->cursor = scene->match;
    if (bracket_next(&scene->bracket) < 0)
        scene->navigate = 0;
    tour_follow(app, 0);
}

void tour_rename_start(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    snprintf(scene->rename, TOURNEY_NAME, "%s", scene->tour->name);
    scene->renaming = 1;
    scene->navigate = 0;
    scene->remove_ask = 0;
}

/*
** save : 1 to keep the name typed (not if it is empty)
*/
void tour_rename_end(app_t *app, int save)
{
    tourscene_t *scene = app->tourscene;
    char const *name = scene->rename;

    scene->renaming = 0;
    while (*name == ' ')
        name++;
    if (!save || *name == '\0')
        return;
    snprintf(scene->tour->name, TOURNEY_NAME, "%s", name);
    db_save_tournaments(app->lib);
}

void tour_right_click(app_t *app)
{
    rank_t hover = app->tourscene->hover;

    if (!hover.song && !hover.artist)
        return;
    preview_stop(app);
    page_open(app, &hover);
}
