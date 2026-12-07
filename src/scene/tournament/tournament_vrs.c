/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** "Classement VRS" (vrs.c): the songs or the artists by their VRS
** points, in a region (a ranking or a playlist: its members only, their
** places counted between them) or all of them ("Général"); the three
** factors in percent; right click : the page of the song or artist
*/

#include <math.h>
#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

    #define ROW_H 64

/*
** the VRS of a kind, built again (also used by the final standings)
*/
int tour_vrs_load(app_t *app, elo_kind_t kind)
{
    tourscene_t *scene = app->tourscene;

    free(scene->vrs);
    scene->nb_vrs = vrs_build(app->lib, kind, &scene->vrs);
    scene->vrs_kind = kind;
    if (scene->nb_vrs < 0) {
        scene->nb_vrs = 0;
        return 84;
    }
    return 0;
}

/*
** "1 234": the points of a player, "-" if it is not in the VRS
*/
void vrs_points_text(vrs_t const *vrs, int nb, int id, char *buf,
    size_t size)
{
    vrs_t const *found = vrs_find(vrs, nb, id);

    if (found)
        snprintf(buf, size, "%ld", lround(found->points));
    else
        snprintf(buf, size, "-");
}

static int by_int(void const *a, void const *b)
{
    return (*(int const *)a > *(int const *)b)
        - (*(int const *)a < *(int const *)b);
}

/*
** members : ids of the region sorted (NULL : all of them)
*/
static void keep_rows(tourscene_t *scene, int const *members, int nb)
{
    scene->nb_vrs_rows = 0;
    for (int i = 0; i < scene->nb_vrs; i++)
        if (!members || bsearch(&scene->vrs[i].id, members, nb,
            sizeof(int), &by_int)) {
            scene->vrs_rows[scene->nb_vrs_rows] = i;
            scene->nb_vrs_rows++;
        }
}

/*
** the rows of the region chosen
*/
static void region_rows(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    arena_t arena = {scene->vrs_kind, scene->vrs_board, CAT_ALL};
    pool_t pool = {NULL, 0};
    int *members = NULL;

    free(scene->vrs_rows);
    scene->vrs_rows = malloc((scene->nb_vrs + 1) * sizeof(int));
    scene->nb_vrs_rows = 0;
    scroll_jump(&scene->list, 0);
    if (!scene->vrs_rows)
        return;
    if (scene->vrs_board == BOARD_GENERAL) {
        keep_rows(scene, NULL, 0);
        return;
    }
    pool_build(app->lib, &arena, &pool);
    members = malloc((pool.nb + 1) * sizeof(int));
    for (int i = 0; members && i < pool.nb; i++)
        members[i] = rank_id(&pool.items[i]);
    if (members) {
        qsort(members, pool.nb, sizeof(int), &by_int);
        keep_rows(scene, members, pool.nb);
    }
    free(members);
    free(pool.items);
}

void tour_vrs_open(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    scene->mode = TOUR_VRS;
    scene->vrs_board = BOARD_GENERAL;
    tour_vrs_load(app, app->arena.kind);
    region_rows(app);
}

static void top(app_t *app, tourscene_t *scene)
{
    board_t *board = board_by_id(app->lib, scene->vrs_board);
    int old[2] = {scene->vrs_kind, scene->vrs_board};

    widget_text(app, "Classement VRS", (float [3]){130, 115, 40}, &sfWhite);
    if (tour_choice(app, (float [4]){130, 190, 240, 52}, "Musiques",
            scene->vrs_kind == KIND_SONG))
        tour_vrs_load(app, KIND_SONG);
    if (tour_choice(app, (float [4]){390, 190, 240, 52}, "Artistes",
            scene->vrs_kind == KIND_ARTIST))
        tour_vrs_load(app, KIND_ARTIST);
    widget_text(app, "Région", (float [3]){700, 200, 24}, &gray);
    if (widget_button(app, (float [4]){800, 190, 52, 52}, "<"))
        scene->vrs_board = previous_board(app->lib, board);
    widget_fit(app, board ? board->name : "?", (float [4]){870, 198, 26,
        520}, &sfWhite);
    if (widget_button(app, (float [4]){1400, 190, 52, 52}, ">"))
        scene->vrs_board = next_board(app->lib, board);
    if (old[0] != scene->vrs_kind || old[1] != scene->vrs_board)
        region_rows(app);
}

static void header(app_t *app)
{
    widget_text(app, "Place", (float [3]){150, 270, 20}, &gray);
    widget_text(app, "Points", (float [3]){1000, 270, 20}, &gray);
    widget_text(app, "Prime", (float [3]){1200, 270, 20}, &gray);
    widget_text(app, "Collectée", (float [3]){1380, 270, 20}, &gray);
    widget_text(app, "Réseau", (float [3]){1580, 270, 20}, &gray);
}

/*
** the place in the region: shared with the row above by the same
** rounded points
*/
static int region_place(tourscene_t const *scene, int row)
{
    int place = row + 1;

    while (row > 0 && lround(scene->vrs[scene->vrs_rows[row]].points)
        == lround(scene->vrs[scene->vrs_rows[row - 1]].points)) {
        row--;
        place = row + 1;
    }
    return place;
}

static void factor(app_t *app, double value, float x, float y)
{
    char text[16];

    snprintf(text, sizeof(text), "%ld %%", lround(value * 100));
    widget_text(app, text, (float [3]){x, y + 18, 22}, &gray);
}

static void row(app_t *app, int i, float y)
{
    tourscene_t *scene = app->tourscene;
    vrs_t const *v = &scene->vrs[scene->vrs_rows[i]];
    rank_t rank;
    char text[32];

    tour_rank_of(app->lib, scene->vrs_kind, v->id, &rank);
    snprintf(text, sizeof(text), "%d", region_place(scene, i));
    widget_text(app, text, (float [3]){150, y + 16, 26}, &sfWhite);
    if (!rank.song && !rank.artist)
        return;
    if (mouse_in_rect(app, (float [4]){130, y, 1640, ROW_H}))
        scene->hover = rank;
    widget_image(app, image_get(app, &rank, 1), (float [4]){250, y + 4,
        56, 56}, rank.artist != NULL);
    widget_rank(app, &rank, (float [4]){326, y + 6, 640, 52}, &sfWhite);
    snprintf(text, sizeof(text), "%ld", lround(v->points));
    widget_text(app, text, (float [3]){1000, y + 16, 26}, &sfWhite);
    factor(app, v->offered, 1200, y);
    factor(app, v->collected, 1380, y);
    factor(app, v->network, 1580, y);
}

static void rows(app_t *app, tourscene_t *scene)
{
    float y = 0;

    tour_list_area(app, scene->nb_vrs_rows * ROW_H);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    for (int i = 0; i < scene->nb_vrs_rows; i++) {
        y = scroll_y(&scene->list, i * ROW_H);
        if (scroll_seen(&scene->list, y, ROW_H))
            row(app, i, y);
    }
    scroll_rows_end(app);
}

void tour_vrs_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    top(app, scene);
    if (scene->mode != TOUR_VRS)
        return;
    if (scene->nb_vrs_rows == 0)
        widget_text(app, scene->nb_vrs == 0 ? "Aucun tournoi terminé."
            : "Personne de cette région.", (float [3]){130, TOUR_TOP, 26},
            &gray);
    else if (app->wg->mode == WG_DRAW) {
        header(app);
        rows(app, scene);
    }
    if (widget_back(app))
        tour_back_to_list(app);
}
