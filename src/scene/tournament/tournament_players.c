/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** creation of a tournament, right column: who may play (the songs or
** artists of the chosen ranking or playlist), all checked at first (the
** TOURNEY_MAX first seeds if more), in the order of the seeds; two
** clicks on seeds swap them
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

static int by_rating(void const *a, void const *b)
{
    double left = ((tour_cand_t const *)a)->rank.rating;
    double right = ((tour_cand_t const *)b)->rank.rating;

    if (left == right)
        return 0;
    return left < right ? 1 : -1;
}

static void shuffle(tour_cand_t *cands, int nb)
{
    tour_cand_t tmp;
    int other = 0;

    for (int i = nb - 1; i > 0; i--) {
        other = rand() % (i + 1);
        tmp = cands[i];
        cands[i] = cands[other];
        cands[other] = tmp;
    }
}

/*
** made again when the kind, the source or the seeding changes
*/
void tour_candidates(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    arena_t arena = {scene->draft.kind, scene->draft.board, scene->seed_cat};
    pool_t pool = {NULL, 0};

    free(scene->cands);
    scene->cands = NULL;
    scene->nb_cands = 0;
    scene->swap = -1;
    scroll_jump(&scene->list, 0);
    if (!board_by_id(app->lib, arena.board)) {
        arena.board = BOARD_GENERAL;
        scene->draft.board = BOARD_GENERAL;
    }
    pool_build(app->lib, &arena, &pool);
    scene->cands = calloc(pool.nb + 1, sizeof(tour_cand_t));
    for (int i = 0; scene->cands && i < pool.nb; i++) {
        scene->cands[i].rank = pool.items[i];
        elo_score(app->lib, &arena, &scene->cands[i].rank);
        scene->cands[i].checked = 1;
    }
    scene->nb_cands = scene->cands ? pool.nb : 0;
    free(pool.items);
    if (scene->draft.seeding)
        qsort(scene->cands, scene->nb_cands, sizeof(tour_cand_t), &by_rating);
    else
        shuffle(scene->cands, scene->nb_cands);
    for (int i = TOURNEY_MAX; i < scene->nb_cands; i++)
        scene->cands[i].checked = 0;
}

int tour_checked(tourscene_t const *scene)
{
    int nb = 0;

    for (int i = 0; i < scene->nb_cands; i++)
        nb += scene->cands[i].checked;
    return nb;
}

static int shown(app_t *app, rank_t const *rank)
{
    if (rank->song)
        return search_song(app, rank->song);
    return search_text(app, rank_name(rank));
}

/*
** the first click on a seed keeps it (framed), the second swaps them
*/
static void seed_click(tourscene_t *scene, int i)
{
    tour_cand_t tmp;

    if (scene->swap < 0 || scene->swap >= scene->nb_cands) {
        scene->swap = i;
        return;
    }
    tmp = scene->cands[i];
    scene->cands[i] = scene->cands[scene->swap];
    scene->cands[scene->swap] = tmp;
    scene->swap = -1;
}

static void row(app_t *app, int i, int seed, float y)
{
    tourscene_t *scene = app->tourscene;
    tour_cand_t *cand = &scene->cands[i];
    float number[4] = {1010, y, 76, 48};
    float line[4] = {1100, y, 670, 48};
    char text[16];

    if (widget_icon(app, (float [4]){960, y + 4, 40, 40}, ICON_CHECK,
            cand->checked ? ICON_FILLED : ICON_DIM))
        cand->checked = !cand->checked;
    snprintf(text, sizeof(text), "%d", seed);
    if (cand->checked && widget_button(app, number, text))
        seed_click(scene, i);
    if (cand->checked && scene->swap == i && app->wg->mode == WG_DRAW) {
        widget_box(app, number, 1);
        widget_text(app, text, (float [3]){number[0] + 12, y + 10, 24},
            &sfWhite);
    }
    widget_rank(app, &cand->rank, line, cand->checked ? &sfWhite : &gray);
    if (app->wg->mode == WG_DRAW && mouse_in_rect(app, line))
        scene->hover = cand->rank;
}

static void rows(app_t *app, tourscene_t *scene)
{
    float top = 300;
    float area[4] = {950, top, 840, CONTENT_BOTTOM + app->extra_h - top};
    int seed = 0;
    int nb = 0;
    float y = 0;

    for (int i = 0; i < scene->nb_cands; i++)
        nb += shown(app, &scene->cands[i].rank);
    scroll_frame(&scene->list, area, nb * 56);
    scroll_bar_draw(app, &scene->list);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    nb = 0;
    for (int i = 0; i < scene->nb_cands; i++) {
        seed += scene->cands[i].checked;
        if (!shown(app, &scene->cands[i].rank))
            continue;
        y = scroll_y(&scene->list, nb * 56);
        nb++;
        if (scroll_seen(&scene->list, y, 48))
            row(app, i, seed, y);
    }
    scroll_rows_end(app);
}

static void check_all(tourscene_t *scene, int on)
{
    for (int i = 0; i < scene->nb_cands; i++)
        scene->cands[i].checked = on;
}

void tour_players_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    char line[64];

    search_field(app, (float [4]){960, 180, 420, 52});
    if (widget_button(app, (float [4]){1400, 180, 190, 52}, "Tout cocher"))
        check_all(scene, 1);
    if (widget_button(app, (float [4]){1610, 180, 170, 52}, "Aucun"))
        check_all(scene, 0);
    snprintf(line, sizeof(line), "%d / %d", tour_checked(scene),
        scene->nb_cands);
    widget_text(app, line, (float [3]){960, 250, 22}, &gray);
    widget_text(app, "Clic sur deux numéros : échange",
        (float [3]){1200, 250, 22}, &gray);
    rows(app, scene);
}

/*
** the checked ones become the players, in the order of the seeds
*/
void tour_create_done(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    library_t *lib = app->lib;
    tournament_t *tour = tournament_add(lib, lib->next_tournament > 0
        ? lib->next_tournament : 1, 1);
    tour_cand_t const *cand = NULL;

    if (!tour)
        return;
    memcpy(tour->name, scene->draft.name, TOURNEY_NAME);
    if (tour->name[0] == '\0')
        snprintf(tour->name, TOURNEY_NAME, "Tournoi %d", tour->id);
    tour->kind = scene->draft.kind;
    tour->board = scene->draft.board;
    tour->bo = scene->draft.bo;
    tour->drawn = scene->draft.drawn;
    tour->seeding = scene->draft.seeding;
    snprintf(tour->seed_cat, CAT_NAME_LEN, "%s",
        category_name(lib, scene->seed_cat));
    tour->third = scene->draft.third;
    tour->created = time(NULL);
    for (int i = 0; i < scene->nb_cands; i++) {
        cand = &scene->cands[i];
        if (cand->checked)
            tournament_player_add(tour, cand->rank.song
                ? cand->rank.song->id : cand->rank.artist->id);
    }
    db_save_tournaments(lib);
    tour_open(app, tour);
}
