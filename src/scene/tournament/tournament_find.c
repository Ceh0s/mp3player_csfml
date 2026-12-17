/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** search of a tournament (Ctrl+F): on the page of a tournament (phase,
** participants, standings) and in "Classement VRS", the songs or artists
** matching the text are lit; the result framed is brought in sight, Enter
** goes to the next one, Shift + Enter to the one before. The screens
** give their results while they are drawn (tour_find_add), the phase
** gives its matches here (by column, then from the top).
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};
static const sfColor lit = {255, 220, 90, 50};
static const sfColor framed = {255, 150, 40, 255};

/*
** the screens of the search; the filters of the statistics of the VRS
** have their own field, which keeps the rows that match
*/
static int find_screen(tourscene_t const *scene)
{
    if (scene->mode == TOUR_BRACKET)
        return 1;
    return scene->mode == TOUR_VRS && (scene->vrs_view != VRS_STATS
        || scene->rec_panel == RPANEL_NONE);
}

/*
** 1 while results are looked for
*/
int tour_find_on(app_t *app)
{
    tourscene_t const *scene = app->tourscene;

    return scene->find_open && app->search.text[0] != '\0'
        && find_screen(scene);
}

int tour_find_match(app_t *app, rank_t const *rank)
{
    return rank && (rank->song || rank->artist) && tour_find_on(app)
        && ranking_match(app, rank);
}

void tour_find_close(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    if (!scene->find_open)
        return;
    scene->find_open = 0;
    app->search.text[0] = '\0';
    app->search.focus = 0;
}

/*
** Ctrl+F opens the field (or gives it the keys); returns 1 if it is used;
** the field counts as shown until it is drawn, else the release of the
** keys would take its focus back
*/
int tour_find_key(app_t *app, sfKeyEvent const *key)
{
    tourscene_t *scene = app->tourscene;

    if (!key->control || key->code != sfKeyF || scene->sim_open
        || scene->sim_running || scene->info >= 0 || scene->renaming)
        return 0;
    if (scene->mode == TOUR_VRS && scene->vrs_view == VRS_STATS
        && scene->rec_panel != RPANEL_NONE) {
        app->search.focus = 1;
        return 1;
    }
    if (!find_screen(scene))
        return 0;
    if (!scene->find_open) {
        app->search.text[0] = '\0';
        scene->find_open = 1;
        scene->find_cur = 0;
    }
    app->search.focus = 1;
    app->search.shown = 1;
    return 1;
}

/*
** a new text starts from the first result, Enter goes to the next one
*/
void tour_find_update(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    search_t *search = &app->search;

    if (!scene->find_open || !find_screen(scene))
        return;
    if (search->changed) {
        search->changed = 0;
        scene->find_cur = 0;
        scene->find_jump = 1;
    }
    if (search->step != 0 && scene->find_count > 0) {
        scene->find_cur = (scene->find_cur + search->step
            + scene->find_count) % scene->find_count;
        scene->find_jump = 1;
    }
    search->step = 0;
}

void tour_find_begin(app_t *app)
{
    app->tourscene->nb_hits = 0;
}

static void push(tourscene_t *scene, find_hit_t const *hit)
{
    find_hit_t *bigger = NULL;
    int cap = scene->hits_cap > 0 ? 2 * scene->hits_cap : 64;

    if (scene->nb_hits == scene->hits_cap) {
        bigger = realloc(scene->hits, cap * sizeof(find_hit_t));
        if (!bigger)
            return;
        scene->hits = bigger;
        scene->hits_cap = cap;
    }
    scene->hits[scene->nb_hits] = *hit;
    scene->nb_hits++;
}

/*
** a row of a list, where[2] : its top and height in the list
*/
void tour_find_add(app_t *app, rank_t const *rank, float const *where,
    int key)
{
    find_hit_t hit = {where[0], where[1], key, -1};

    if (app->wg->mode == WG_DRAW && tour_find_match(app, rank))
        push(app->tourscene, &hit);
}

static int by_place(void const *a, void const *b)
{
    find_hit_t const *left = a;
    find_hit_t const *right = b;

    if (left->col != right->col)
        return left->col - right->col;
    if (left->y != right->y)
        return left->y < right->y ? -1 : 1;
    return left->key - right->key;
}

/*
** the matches shown where a side matches, as the path of a player
*/
static void phase_hits(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    stage_t const *st = &scene->stage;
    find_hit_t hit = {0, TOUR_BOX_H, 0, 0};

    for (int i = 0; i < st->nb; i++) {
        if (stage_hidden(st, i)
            || (!tour_find_match(app, tour_rank(scene, st->m[i].ids[0]))
                && !tour_find_match(app, tour_rank(scene, st->m[i].ids[1]))))
            continue;
        hit.y = st->m[i].y - TOUR_BOX_H / 2;
        hit.key = i;
        hit.col = st->m[i].col;
        push(scene, &hit);
    }
    qsort(scene->hits, scene->nb_hits, sizeof(find_hit_t), &by_place);
}

/*
** what is shown: another tab or view starts from the first result
*/
static unsigned int signature(app_t *app)
{
    tourscene_t const *scene = app->tourscene;
    int const parts[7] = {scene->mode, scene->page, scene->tab,
        scene->vrs_view, scene->vrs_kind, scene->vrs_board,
        app->rec_opt.duel};
    unsigned int sig = 17;

    for (int i = 0; i < 7; i++)
        sig = sig * 31 + (unsigned int)parts[i];
    return sig;
}

/*
** the result framed brought in sight
*/
static void go_to(app_t *app, find_hit_t const *hit)
{
    scroll_t *list = &app->tourscene->list;

    if (hit->col >= 0) {
        tour_follow_match(app, hit->key, 1);
        return;
    }
    if (hit->y < list->to || hit->y + hit->h > list->to + list->area[3])
        scroll_by(list, hit->y - list->area[3] / 3 - list->to);
}

/*
** after the screen is drawn: its results are known
*/
void tour_find_end(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    unsigned int sig = signature(app);

    if (app->wg->mode != WG_DRAW)
        return;
    if (tour_find_on(app) && scene->mode == TOUR_BRACKET
        && scene->page == TOUR_PAGE_PHASE)
        phase_hits(app);
    if ((unsigned int)scene->find_sig != sig) {
        scene->find_sig = sig;
        scene->find_cur = 0;
        scene->find_jump = 1;
    }
    if (scene->find_cur >= scene->nb_hits)
        scene->find_cur = 0;
    scene->find_count = scene->nb_hits;
    scene->find_key = scene->nb_hits > 0
        ? scene->hits[scene->find_cur].key : -1;
    if (scene->find_jump && scene->nb_hits > 0)
        go_to(app, &scene->hits[scene->find_cur]);
    scene->find_jump = 0;
}

/*
** the background of a row or a side that matches
*/
void tour_find_fill(app_t *app, rank_t const *rank, float const *rect)
{
    if (app->wg->mode == WG_DRAW && tour_find_match(app, rank))
        widget_rect(app, rect, &lit);
}

/*
** the frame of the result framed
*/
void tour_find_frame(app_t *app, int key, float const *rect)
{
    tourscene_t const *scene = app->tourscene;

    if (app->wg->mode == WG_DRAW && tour_find_on(app)
        && scene->find_count > 0 && key == scene->find_key)
        widget_frame(app, rect, 4, &framed);
}

/*
** under the list: the field while it is open, else how to open it (Ctrl+F
** is not seen)
*/
void tour_find_bottom(app_t *app)
{
    float y = 840 + app->extra_h;

    if (!find_screen(app->tourscene))
        return;
    if (app->tourscene->find_open)
        tour_find_view(app, (float [4]){620, y, 400, 56});
    else if (app->wg->mode == WG_DRAW)
        widget_text(app, "Ctrl+F : rechercher", (float [3]){620, y + 17,
            18}, &gray);
}

/*
** the field and "2 / 5" in it, while the search is open
*/
void tour_find_view(app_t *app, float const *rect)
{
    tourscene_t const *scene = app->tourscene;
    char count[32];

    if (!scene->find_open || !find_screen(scene))
        return;
    search_find_field(app, rect);
    if (app->wg->mode != WG_DRAW || app->search.text[0] == '\0')
        return;
    if (scene->find_count > 0)
        snprintf(count, sizeof(count), "%d / %d", scene->find_cur + 1,
            scene->find_count);
    else
        snprintf(count, sizeof(count), "Aucun");
    widget_text(app, count, (float [3]){rect[0] + rect[2] - 14
        - widget_text_width(app, count, 20), rect[1] + rect[3] / 2 - 12, 20},
        &gray);
}
