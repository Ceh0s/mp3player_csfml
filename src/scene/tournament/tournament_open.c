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

/*
** the phase shown in the page of the tournament (its last one at first),
** the cursor on its next match; one only planned is shown empty
*/
void tour_show_phase(app_t *app, int phase)
{
    tourscene_t *scene = app->tourscene;

    scene->tab = phase;
    scene->page = TOUR_PAGE_PHASE;
    scene->navigate = 0;
    scene->info = -1;
    free(scene->origins.list);
    memset(&scene->origins, 0, sizeof(origins_t));
    if (phase < scene->tour->nb_phases)
        stage_build(scene->tour, phase, &scene->stage);
    else
        tour_preview(app, phase);
    scroll_jump(&scene->list, 0);
    scene->x_pos = 0;
    scene->x_to = 0;
    scene->cursor = stage_next(&scene->stage);
    tour_follow(app, 0);
}

/*
** the winner once the tournament is over (its last phase played and
** nobody waiting for a later one, no other planned; none if it is cut into parts, each with its own
** winner), its final standings
*/
void tour_refresh(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tournament_t const *tour = scene->tour;
    stage_t last = {0};

    scene->finished = tournament_final(tour, scene->final);
    scene->champion = TOURNEY_TBD;
    scene->last_done = tour->nb_phases == 0;
    if (tour->nb_phases > 0
        && stage_build(tour, tour->nb_phases - 1, &last) == 0) {
        scene->last_done = last.done;
        if (last.done && last.nb_players > 0 && last.nb_parts == 0
            && tournament_nb_waiting(tour) == 0
            && tournament_planned_left(tour) == 0)
            scene->champion = last.rank[0].id;
    }
    stage_free(&last);
}

/*
** room for the standings and the stats of the players (none unfolded)
*/
static int players_room(tourscene_t *scene, int nb)
{
    free(scene->ranks);
    free(scene->final);
    free(scene->unfold);
    free(scene->stat_vals);
    free(scene->card_tab);
    free(scene->list_count);
    scene->ranks = calloc(nb + 1, sizeof(rank_t));
    scene->final = calloc(nb + 1, sizeof(tfinal_t));
    scene->unfold = calloc(nb + 1, 1);
    scene->stat_vals = malloc((nb + 1) * NB_STATS * sizeof(int));
    scene->card_tab = calloc(nb + 1, 1);
    scene->list_count = malloc((nb + 1) * sizeof(int));
    scene->unfold_all = 0;
    if (!scene->ranks || !scene->final || !scene->unfold || !scene->stat_vals
        || !scene->card_tab || !scene->list_count)
        return 84;
    for (int i = 0; i < (nb + 1) * NB_STATS; i++)
        scene->stat_vals[i] = -3;
    for (int i = 0; i <= nb; i++)
        scene->list_count[i] = -1;
    return 0;
}

int tour_open(app_t *app, tournament_t *tour)
{
    tourscene_t *scene = app->tourscene;

    preview_stop(app);
    if (players_room(scene, tour->nb_players) == 84)
        return 84;
    for (int i = 0; i < tour->nb_players; i++)
        tour_rank_of(app->lib, tour->kind, tour->players[i], &scene->ranks[i]);
    scene->tour = tour;
    scene->mode = TOUR_BRACKET;
    scene->remove_ask = 0;
    scene->renaming = 0;
    scene->keep_navigate = 0;
    tour_refresh(app);
    tour_show_phase(app, tour->nb_phases > 0 ? tour->nb_phases - 1 : 0);
    app->tourney_open = tour->id;
    return 0;
}

void tour_back_to_list(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    preview_stop(app);
    tour_draft_keep(app);
    tour_records_free(scene);
    tour_find_close(app);
    scene->mode = TOUR_LIST;
    scene->tour = NULL;
    tour_draft_plan_set(scene, NULL);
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

    if (!stage_playable(&scene->stage, index))
        return;
    preview_stop(app);
    scene->page = TOUR_PAGE_PHASE;
    scene->match = index;
    scene->category = tournament_category(app->lib, scene->tour,
        &scene->stage, index);
    scene->focus = -1;
    scene->mode = TOUR_MATCH;
}

/*
** back to the phase, the cursor on the match left (out of the keyboard
** mode once no match is left to play)
*/
void tour_match_leave(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    preview_stop(app);
    scene->mode = TOUR_BRACKET;
    scene->cursor = scene->match;
    if (stage_next(&scene->stage) < 0)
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
