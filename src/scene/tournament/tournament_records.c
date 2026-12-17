/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** "Stats" of "Classement VRS": a row by player (prize money, tournaments
** won and played, matches, time and tournaments in the top N of the VRS),
** a click on the name of a column sorts by it (again: the other way),
** Shift + click adds it to break the ties of the columns before; a
** click on a player shows its matches against each opponent (head to
** head); the filters: tournament_records_filter.c
*/

#include <math.h>
#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};
static const sfColor red = {255, 110, 110, 255};

    #define REC_HEAD 322
    #define REC_TOP_Y 362
    #define REC_DUEL_TOP 432
    #define REC_ROW 64

void tour_records_free(tourscene_t *scene)
{
    vrs_hist_free(&scene->hist);
    free(scene->recs);
    free(scene->rec_all);
    scene->recs = NULL;
    scene->rec_all = NULL;
    scene->nb_recs = 0;
    scene->nb_rec_all = 0;
    scene->rec_panel = RPANEL_NONE;
    scene->rec_focus = 0;
}

static double sort_value(vrs_rec_t const *rec, rec_sort_t sort)
{
    int matches = rec->wins + rec->losses;

    if (sort == REC_WON)
        return rec->won;
    if (sort == REC_MATCHES)
        return rec->wins;
    if (sort == REC_RATIO)
        return matches > 0 ? (double)rec->wins / matches : -1;
    if (sort == REC_TIME)
        return rec->top_time;
    if (sort == REC_TOURS)
        return rec->top_tours;
    return rec->prize;
}

/*
** by the columns chosen, one after the other, then the prize money, then
** the wins
*/
static int by_key(void const *a, void const *b)
{
    vrs_rec_t const *left = a;
    vrs_rec_t const *right = b;

    for (int k = 0; k < REC_KEYS; k++)
        if (left->keys[k] != right->keys[k])
            return left->keys[k] < right->keys[k] ? 1 : -1;
    if (left->prize != right->prize)
        return left->prize < right->prize ? 1 : -1;
    if (left->wins != right->wins)
        return right->wins - left->wins;
    return left->id - right->id;
}

static void sort_rows(vrs_rec_t *recs, int nb, rec_opt_t const *opt)
{
    for (int i = 0; i < nb; i++)
        for (int k = 0; k < REC_KEYS; k++)
            recs[i].keys[k] = k < opt->nb_keys ? sort_value(&recs[i],
                opt->keys[k]) * (opt->asc[k] ? -1 : 1) : 0;
    qsort(recs, nb, sizeof(vrs_rec_t), &by_key);
}

/*
** every tournament read, and every player by its prize money
*/
void tour_records_load(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    rec_opt_t *opt = &app->rec_opt;
    rec_filter_t all = {.top = 0};
    rec_opt_t by_prize = {0};

    if (opt->top == 0 || opt->kind != scene->vrs_kind) {
        rec_opt_clear(opt);
        opt->kind = scene->vrs_kind;
    }
    if (vrs_hist_read(app->lib, scene->vrs_kind, &scene->hist) == 84)
        return;
    scene->nb_rec_all = vrs_records(&scene->hist, &all, &scene->rec_all);
    if (scene->nb_rec_all < 0)
        scene->nb_rec_all = 0;
    sort_rows(scene->rec_all, scene->nb_rec_all, &by_prize);
}

/*
** dates badly typed do not count; a choice by hand with nothing chosen
** neither
*/
static rec_filter_t filter_of(rec_opt_t const *opt)
{
    rec_filter_t f = {.top = opt->top};

    f.from = stat_date(opt->from, 0);
    f.to = stat_date(opt->to, 1);
    if (opt->tours.pick == REC_TOP)
        f.tier = opt->tours.top;
    if (opt->tours.pick == REC_HAND && opt->tours.nb > 0) {
        f.tours = opt->tours.ids;
        f.nb_tours = opt->tours.nb;
    }
    if (opt->versus.pick == REC_TOP)
        f.versus_top = opt->versus.top;
    if (opt->versus.pick == REC_HAND && opt->versus.nb > 0) {
        f.versus = opt->versus.ids;
        f.nb_versus = opt->versus.nb;
    }
    return f;
}

static int by_int(void const *a, void const *b)
{
    return (*(int const *)a > *(int const *)b)
        - (*(int const *)a < *(int const *)b);
}

/*
** a player shown: in the region, among those chosen (by hand, or the top
** of the VRS after the last tournament)
*/
static int is_shown(app_t *app, int id, int const *members, int nb)
{
    tourscene_t const *scene = app->tourscene;
    rec_choice_t const *who = &app->rec_opt.who;
    int place = 0;

    if (members && !bsearch(&id, members, nb, sizeof(int), &by_int))
        return 0;
    if (who->pick == REC_TOP) {
        place = vrs_day_place(&scene->hist, scene->hist.nb_days - 1, id);
        return place > 0 && place <= who->top;
    }
    if (who->pick != REC_HAND || who->nb == 0)
        return 1;
    for (int i = 0; i < who->nb; i++)
        if (who->ids[i] == id)
            return 1;
    return 0;
}

/*
** the rows shown, made again when a filter changes
*/
void tour_records_build(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    rec_opt_t const *opt = &app->rec_opt;
    rec_filter_t f = filter_of(opt);
    int *members = NULL;
    int nb = 0;
    int kept = 0;

    scene->rec_dirty = 0;
    free(scene->recs);
    scene->recs = NULL;
    if (opt->duel)
        scene->nb_recs = vrs_duels(&scene->hist, &f, opt->duel, &scene->recs);
    else
        scene->nb_recs = vrs_records(&scene->hist, &f, &scene->recs);
    if (scene->nb_recs < 0)
        scene->nb_recs = 0;
    if (opt->duel)
        return;
    members = tour_region_members(app, scene->vrs_kind, scene->vrs_board,
        &nb);
    for (int i = 0; i < scene->nb_recs; i++)
        if (is_shown(app, scene->recs[i].id, members, nb)) {
            scene->recs[kept] = scene->recs[i];
            kept++;
        }
    free(members);
    scene->nb_recs = kept;
    sort_rows(scene->recs, kept, opt);
}

/*
** Escape or the arrow: the date typed, the filter open, the opponents of a
** player; returns 0 if there was none
*/
int tour_records_back(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    if (scene->vrs_view != VRS_STATS)
        return 0;
    if (scene->rec_focus) {
        scene->rec_focus = 0;
        return 1;
    }
    if (scene->rec_panel != RPANEL_NONE) {
        scene->rec_panel = RPANEL_NONE;
        app->search.text[0] = '\0';
        scroll_jump(&scene->list, 0);
        return 1;
    }
    if (!app->rec_opt.duel)
        return 0;
    app->rec_opt.duel = 0;
    tour_records_build(app);
    scroll_jump(&scene->list, scene->rec_scroll);
    return 1;
}

/*
** digits and "-" in the date that has the keys (and the keys under 32)
*/
void tour_records_type(app_t *app, sfUint32 code)
{
    tourscene_t *scene = app->tourscene;
    rec_opt_t *opt = &app->rec_opt;

    if (scene->vrs_view != VRS_STATS || !scene->rec_focus
        || (code >= 32 && code != '-' && (code < '0' || code > '9')))
        return;
    text_input_n(app, scene->rec_focus == 1 ? opt->from : opt->to, 11, code);
    scene->rec_dirty = 1;
}

/*
** "12 j", or the hours under a day; "-" if none
*/
static void time_text(long seconds, char *buf, size_t size)
{
    if (seconds <= 0)
        snprintf(buf, size, "-");
    else if (seconds < 86400)
        snprintf(buf, size, "%ld h", seconds / 3600);
    else
        snprintf(buf, size, "%ld j", seconds / 86400);
}

static void ratio_text(vrs_rec_t const *rec, char *buf, size_t size)
{
    int nb = rec->wins + rec->losses;

    if (nb == 0)
        snprintf(buf, size, "-");
    else
        snprintf(buf, size, "%d %%", (200 * rec->wins + nb) / (2 * nb));
}

/*
** where the column is among the keys of the sort, -1 if it is not one
*/
static int key_of(rec_opt_t const *opt, rec_sort_t sort)
{
    for (int k = 0; k < opt->nb_keys; k++)
        if (opt->keys[k] == sort)
            return k;
    return -1;
}

/*
** click: the column alone (again: the other way); Shift + click: added
** after the others (again: the other way)
*/
static void column_click(rec_opt_t *opt, rec_sort_t sort)
{
    int k = key_of(opt, sort);
    int shift = sfKeyboard_isKeyPressed(sfKeyLShift)
        || sfKeyboard_isKeyPressed(sfKeyRShift);

    if (k >= 0 && (shift || opt->nb_keys == 1)) {
        opt->asc[k] = !opt->asc[k];
        return;
    }
    if (!shift || opt->nb_keys >= REC_KEYS)
        opt->nb_keys = 0;
    opt->keys[opt->nb_keys] = sort;
    opt->asc[opt->nb_keys] = 0;
    opt->nb_keys++;
}

/*
** the name of a column, the way it is sorted, and its rank among the
** columns sorted by when there are several
*/
static void column(app_t *app, char const *name, float x, rec_sort_t sort)
{
    rec_opt_t *opt = &app->rec_opt;
    float width = widget_text_width(app, name, 20);
    int k = key_of(opt, sort);
    char rank[8];

    if (app->wg->mode == WG_CLICK && mouse_in_rect(app, (float [4]){x - 6,
            REC_HEAD - 6, width + 56, 38})) {
        column_click(opt, sort);
        app->tourscene->rec_dirty = 1;
        app->wg->mode = WG_IDLE;
        return;
    }
    if (app->wg->mode != WG_DRAW)
        return;
    widget_text(app, name, (float [3]){x, REC_HEAD, 20}, k >= 0 ? &sfWhite
        : &gray);
    widget_icon(app, (float [4]){x + width + 6, REC_HEAD, 24, 24},
        k >= 0 && opt->asc[k] ? ICON_ASC : ICON_DESC,
        k >= 0 ? ICON_FILLED : ICON_DIM);
    if (k < 0 || opt->nb_keys < 2)
        return;
    snprintf(rank, sizeof(rank), "%d", k + 1);
    widget_text(app, rank, (float [3]){x + width + 32, REC_HEAD + 6, 16},
        &sfWhite);
}

static void header(app_t *app)
{
    char text[32];

    if (app->wg->mode == WG_DRAW)
        widget_text(app, "Maj + clic : départager par une autre colonne",
            (float [3]){130, REC_HEAD + 2, 18}, &gray);
    column(app, "Gains", 780, REC_PRIZE);
    column(app, "Tournois gagnés", 930, REC_WON);
    column(app, "Matchs", 1140, REC_MATCHES);
    column(app, "Victoires", 1260, REC_RATIO);
    snprintf(text, sizeof(text), "Temps top %d", app->rec_opt.top);
    column(app, text, 1390, REC_TIME);
    snprintf(text, sizeof(text), "Tournois top %d", app->rec_opt.top);
    column(app, text, 1590, REC_TOURS);
}

static void numbers(app_t *app, vrs_rec_t const *rec, float y)
{
    char text[48];

    money_text(lround(rec->prize), text, sizeof(text));
    widget_text(app, text, (float [3]){780, y + 18, 22}, &sfWhite);
    snprintf(text, sizeof(text), "%d / %d", rec->won, rec->played);
    widget_text(app, text, (float [3]){930, y + 18, 22}, &sfWhite);
    snprintf(text, sizeof(text), "%d-%d", rec->wins, rec->losses);
    widget_text(app, text, (float [3]){1140, y + 18, 22}, &sfWhite);
    ratio_text(rec, text, sizeof(text));
    widget_text(app, text, (float [3]){1260, y + 18, 22}, &sfWhite);
    time_text(rec->top_time, text, sizeof(text));
    widget_text(app, text, (float [3]){1390, y + 18, 22}, &sfWhite);
    snprintf(text, sizeof(text), rec->top_tours > 0 ? "%d" : "-",
        rec->top_tours);
    widget_text(app, text, (float [3]){1590, y + 18, 22}, &sfWhite);
}

/*
** the matches against an opponent, and the date of the last one
*/
static void duel_numbers(app_t *app, vrs_rec_t const *rec, float y)
{
    char text[48];
    time_t last = rec->last;
    struct tm *day = localtime(&last);

    snprintf(text, sizeof(text), "%d-%d", rec->wins, rec->losses);
    widget_text(app, text, (float [3]){1000, y + 16, 26}, &sfWhite);
    ratio_text(rec, text, sizeof(text));
    widget_text(app, text, (float [3]){1230, y + 18, 22}, &sfWhite);
    if (day && strftime(text, sizeof(text), "%d/%m/%Y", day) > 0)
        widget_text(app, text, (float [3]){1520, y + 18, 22}, &gray);
}

/*
** the matches of another player are shown
*/
static void open_duel(app_t *app, int id)
{
    tourscene_t *scene = app->tourscene;

    if (!app->rec_opt.duel)
        scene->rec_scroll = scene->list.to;
    app->rec_opt.duel = id;
    scene->rec_dirty = 1;
    scroll_jump(&scene->list, 0);
    app->wg->mode = WG_IDLE;
}

static void row(app_t *app, int i, float y)
{
    tourscene_t *scene = app->tourscene;
    vrs_rec_t const *rec = &scene->recs[i];
    float line[4] = {130, y, 1640, REC_ROW};
    rank_t rank;
    char text[16];

    if (app->wg->mode == WG_CLICK && mouse_in_rect(app, line)) {
        open_duel(app, rec->id);
        return;
    }
    if (app->wg->mode != WG_DRAW)
        return;
    tour_rank_of(app->lib, scene->vrs_kind, rec->id, &rank);
    if (!rank.song && !rank.artist)
        return;
    tour_find_fill(app, &rank, (float [4]){124, y, 1660, REC_ROW});
    tour_find_frame(app, i, (float [4]){124, y, 1660, REC_ROW});
    if (mouse_in_rect(app, line)) {
        scene->hover = rank;
        widget_rect(app, (float [4]){124, y, 1660, REC_ROW},
            &(sfColor){255, 255, 255, 14});
    }
    snprintf(text, sizeof(text), "%d", i + 1);
    widget_text(app, text, (float [3]){130, y + 18, 22}, &gray);
    widget_image(app, image_get(app, &rank, 1), (float [4]){200, y + 4,
        56, 56}, rank.artist != NULL);
    widget_rank(app, &rank, (float [4]){276, y + 6, app->rec_opt.duel ? 700
        : 480, 52}, &sfWhite);
    if (app->rec_opt.duel)
        duel_numbers(app, rec, y);
    else
        numbers(app, rec, y);
}

/*
** the rows found by the search (tournament_find.c)
*/
static void find_rows(app_t *app, tourscene_t *scene)
{
    rank_t rank;

    if (!tour_find_on(app))
        return;
    for (int i = 0; i < scene->nb_recs; i++) {
        tour_rank_of(app->lib, scene->vrs_kind, scene->recs[i].id, &rank);
        tour_find_add(app, &rank, (float [2]){i * REC_ROW, REC_ROW}, i);
    }
}

static void rows(app_t *app, float top)
{
    tourscene_t *scene = app->tourscene;
    float area[4] = {120, top, 1690, CONTENT_BOTTOM + app->extra_h - top};
    float y = 0;

    find_rows(app, scene);
    scroll_frame(&scene->list, area, scene->nb_recs * REC_ROW);
    scroll_bar_draw(app, &scene->list);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    for (int i = 0; i < scene->nb_recs && app->wg->mode != WG_IDLE; i++) {
        y = scroll_y(&scene->list, i * REC_ROW);
        if (scroll_seen(&scene->list, y, REC_ROW))
            row(app, i, y);
    }
    scroll_rows_end(app);
}

/*
** the player whose opponents are shown, its matches against all of them
*/
static void duel_header(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    vrs_rec_t sum = {0};
    rank_t rank;
    char text[32];

    if (app->wg->mode != WG_DRAW)
        return;
    tour_rank_of(app->lib, scene->vrs_kind, app->rec_opt.duel, &rank);
    for (int i = 0; i < scene->nb_recs; i++) {
        sum.wins += scene->recs[i].wins;
        sum.losses += scene->recs[i].losses;
    }
    if (rank.song || rank.artist) {
        widget_image(app, image_get(app, &rank, 1), (float [4]){130, 330,
            80, 80}, rank.artist != NULL);
        widget_rank(app, &rank, (float [4]){230, 344, 740, 56}, &sfWhite);
    }
    snprintf(text, sizeof(text), "%d-%d", sum.wins, sum.losses);
    widget_text(app, text, (float [3]){1000, 352, 34}, &sfWhite);
    ratio_text(&sum, text, sizeof(text));
    widget_text(app, text, (float [3]){1230, 356, 28}, &sfWhite);
    widget_text(app, "Dernier match", (float [3]){1520, 366, 20}, &gray);
}

static void dates_problem(app_t *app)
{
    rec_opt_t const *opt = &app->rec_opt;

    if (stat_date(opt->from, 0) < 0 || stat_date(opt->to, 1) < 0)
        widget_text(app, "Date invalide : AAAA-MM-JJ", (float [3]){480, 126,
            20}, &red);
}

void tour_records_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    if (scene->rec_dirty)
        tour_records_build(app);
    dates_problem(app);
    if (scene->hist.nb_tours == 0) {
        widget_text(app, "Aucun tournoi terminé.", (float [3]){130, TOUR_TOP,
            26}, &gray);
    } else {
        tour_records_filters(app);
        if (app->wg->mode != WG_IDLE && scene->rec_panel != RPANEL_NONE)
            tour_records_panel(app);
        else if (app->wg->mode != WG_IDLE) {
            if (app->rec_opt.duel)
                duel_header(app);
            else
                header(app);
            if (scene->nb_recs == 0)
                widget_text(app, "Aucun résultat.", (float [3]){130,
                    REC_DUEL_TOP, 26}, &gray);
            if (app->wg->mode != WG_IDLE)
                rows(app, app->rec_opt.duel ? REC_DUEL_TOP : REC_TOP_Y);
        }
    }
    if (app->wg->mode != WG_IDLE && widget_back(app)
        && !tour_records_back(app))
        tour_back_to_list(app);
}
