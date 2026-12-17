/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** filters of the statistics of the VRS: period, tournaments (all, a tier
** or chosen one by one), players shown (all, the top of today or chosen)
** and opponents (all, the top when their tournament started, or chosen);
** each list opens instead of the statistics
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

    #define PANEL_ROW 56
    #define PANEL_TOP 392

/*
** the default choices (the lists chosen by hand are freed)
*/
void rec_opt_clear(rec_opt_t *opt)
{
    free(opt->tours.ids);
    free(opt->who.ids);
    free(opt->versus.ids);
    memset(opt, 0, sizeof(rec_opt_t));
    opt->tours.top = 1;
    opt->who.top = 10;
    opt->versus.top = 10;
    opt->top = 10;
    opt->keys[0] = REC_PRIZE;
    opt->nb_keys = 1;
}

static int chosen_at(rec_choice_t const *choice, int id)
{
    for (int i = 0; i < choice->nb; i++)
        if (choice->ids[i] == id)
            return i;
    return -1;
}

/*
** checked or unchecked: the choice is then made by hand (everything again
** when nothing is left)
*/
static void toggle(rec_choice_t *choice, int id)
{
    int at = chosen_at(choice, id);
    int *ids = NULL;

    if (at >= 0) {
        choice->nb--;
        choice->ids[at] = choice->ids[choice->nb];
    } else {
        ids = realloc(choice->ids, (choice->nb + 1) * sizeof(int));
        if (!ids)
            return;
        choice->ids = ids;
        choice->ids[choice->nb] = id;
        choice->nb++;
    }
    choice->pick = choice->nb > 0 ? REC_HAND : REC_ALL;
}

static void date_field(app_t *app, float x, char *buf, int focus)
{
    tourscene_t *scene = app->tourscene;
    float rect[4] = {x, 250, 170, 52};

    widget_help(app, rect, "AAAA-MM-JJ");
    if (widget_field(app, rect, buf, scene->rec_focus == focus
            && !app->search.focus))
        scene->rec_focus = focus;
}

/*
** "Tournois : tous", "Tournois : tier A", "Joueurs : top 10",
** "Adversaires : 3": opens its list, or closes it
*/
static void panel_button(app_t *app, float const *rect, char const *name,
    rec_panel_t panel)
{
    tourscene_t *scene = app->tourscene;
    rec_choice_t const *choice = panel == RPANEL_TOURS ? &app->rec_opt.tours
        : panel == RPANEL_WHO ? &app->rec_opt.who : &app->rec_opt.versus;
    char text[64];

    snprintf(text, sizeof(text), "%s : tous", name);
    if (choice->pick == REC_TOP && panel == RPANEL_TOURS)
        snprintf(text, sizeof(text), "%s : tier %s", name,
            tier_name(choice->top));
    else if (choice->pick == REC_TOP)
        snprintf(text, sizeof(text), "%s : top %d", name, choice->top);
    if (choice->pick == REC_HAND)
        snprintf(text, sizeof(text), "%s : %d", name, choice->nb);
    if (!tour_choice(app, rect, text, scene->rec_panel == panel))
        return;
    scene->rec_panel = scene->rec_panel == panel ? RPANEL_NONE : panel;
    app->search.text[0] = '\0';
    scroll_jump(&scene->list, 0);
    app->wg->mode = WG_IDLE;
}

/*
** the usual tops one after the other, or any number typed
*/
static int top_row(app_t *app, float x, float y, int top)
{
    static const int usual[6] = {1, 3, 5, 10, 20, 50};
    int typed = 0;
    int next = top;

    if (widget_button(app, (float [4]){x, y, 44, 52}, "<"))
        for (int i = 0; i < 6 && usual[i] < top; i++)
            next = usual[i];
    typed = widget_pick_number(app, (float [4]){x + 50, y, 70, 52}, top, 1,
        999);
    if (typed > 0)
        next = typed;
    if (widget_button(app, (float [4]){x + 126, y, 44, 52}, ">"))
        for (int i = 5; i >= 0 && usual[i] > top; i--)
            next = usual[i];
    return next;
}

void tour_records_filters(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    rec_opt_t *opt = &app->rec_opt;
    int top = opt->top;

    if (app->wg->mode == WG_CLICK)
        scene->rec_focus = 0;
    widget_text(app, "Du", (float [3]){130, 262, 24}, &gray);
    date_field(app, 170, opt->from, 1);
    widget_text(app, "au", (float [3]){352, 262, 24}, &gray);
    date_field(app, 390, opt->to, 2);
    panel_button(app, (float [4]){580, 250, 290, 52}, "Tournois",
        RPANEL_TOURS);
    if (!opt->duel)
        panel_button(app, (float [4]){880, 250, 270, 52}, "Joueurs",
            RPANEL_WHO);
    panel_button(app, (float [4]){1160, 250, 320, 52}, "Adversaires",
        RPANEL_VERSUS);
    if (opt->duel || app->wg->mode == WG_IDLE)
        return;
    widget_text(app, "Top", (float [3]){1510, 262, 24}, &gray);
    opt->top = top_row(app, 1570, 250, opt->top);
    scene->rec_dirty |= opt->top != top;
}

static void check_icon(app_t *app, rec_choice_t const *choice, int id,
    float y)
{
    widget_icon(app, (float [4]){136, y + 6, 40, 40}, ICON_CHECK,
        choice->pick == REC_HAND && chosen_at(choice, id) >= 0
        ? ICON_FILLED : ICON_DIM);
}

/*
** a row of a list is clicked; a choice made another way starts again from
** nothing
*/
static int row_click(app_t *app, rec_choice_t *choice, int id, float y)
{
    if (app->wg->mode != WG_CLICK || !mouse_in_rect(app, (float [4]){130, y,
            1640, PANEL_ROW}))
        return 0;
    if (choice->pick != REC_HAND)
        choice->nb = 0;
    toggle(choice, id);
    app->tourscene->rec_dirty = 1;
    app->wg->mode = WG_IDLE;
    return 1;
}

static void tour_row(app_t *app, vrs_tour_t const *read, float y)
{
    rec_choice_t *choice = &app->rec_opt.tours;
    tournament_t const *tour = read->tour;
    time_t end = read->end;
    struct tm *day = localtime(&end);
    char text[48];

    if (row_click(app, choice, tour->id, y) || app->wg->mode != WG_DRAW)
        return;
    check_icon(app, choice, tour->id, y);
    widget_fit(app, tour->name, (float [4]){200, y + 12, 24, 800}, &sfWhite);
    if (tour->tier > 0) {
        snprintf(text, sizeof(text), "Tier %s", tier_name(tour->tier));
        widget_text(app, text, (float [3]){1040, y + 14, 22}, &gray);
    }
    snprintf(text, sizeof(text), "%d joueurs", tour->nb_players);
    widget_text(app, text, (float [3]){1200, y + 14, 22}, &gray);
    if (day && strftime(text, sizeof(text), "%d/%m/%Y", day) > 0)
        widget_text(app, text, (float [3]){1440, y + 14, 22}, &gray);
}

static void player_row(app_t *app, rec_choice_t *choice, int id, float y)
{
    rank_t rank;

    if (row_click(app, choice, id, y) || app->wg->mode != WG_DRAW)
        return;
    tour_rank_of(app->lib, app->tourscene->vrs_kind, id, &rank);
    check_icon(app, choice, id, y);
    widget_image(app, image_get(app, &rank, 1), (float [4]){200, y + 3, 50,
        50}, rank.artist != NULL);
    widget_rank(app, &rank, (float [4]){270, y + 3, 1200, 50}, &sfWhite);
    if (mouse_in_rect(app, (float [4]){130, y, 1640, PANEL_ROW}))
        app->tourscene->hover = rank;
}

/*
** 1 if the player matches the search (those gone never do)
*/
static int found(app_t *app, int id)
{
    rank_t rank;

    tour_rank_of(app->lib, app->tourscene->vrs_kind, id, &rank);
    if (rank.song)
        return search_song(app, rank.song);
    return rank.artist && search_text(app, rank_name(&rank));
}

/*
** the tournaments, or the players by their prize money
*/
static void list(app_t *app, rec_choice_t *choice)
{
    tourscene_t *scene = app->tourscene;
    int tours = scene->rec_panel == RPANEL_TOURS;
    int nb = tours ? scene->hist.nb_tours : scene->nb_rec_all;
    int *shown = malloc((nb + 1) * sizeof(int));
    float area[4] = {120, PANEL_TOP, 1690, CONTENT_BOTTOM + app->extra_h
        - PANEL_TOP};
    int kept = 0;
    float y = 0;

    for (int i = 0; shown && i < nb; i++)
        if (tours || found(app, scene->rec_all[i].id))
            shown[kept++] = i;
    scroll_frame(&scene->list, area, kept * PANEL_ROW);
    scroll_bar_draw(app, &scene->list);
    if (!scroll_rows_begin(app, &scene->list)) {
        free(shown);
        return;
    }
    for (int i = 0; i < kept && app->wg->mode != WG_IDLE; i++) {
        y = scroll_y(&scene->list, i * PANEL_ROW);
        if (scroll_seen(&scene->list, y, PANEL_ROW) && tours)
            tour_row(app, &scene->hist.tours[shown[i]], y);
        else if (scroll_seen(&scene->list, y, PANEL_ROW))
            player_row(app, choice, scene->rec_all[shown[i]].id, y);
    }
    scroll_rows_end(app);
    free(shown);
}

static void tiers(app_t *app, rec_choice_t *choice)
{
    char name[16];

    for (int t = 1; t <= NB_TOUR_TIERS; t++) {
        snprintf(name, sizeof(name), "Tier %s", tier_name(t));
        if (!tour_choice(app, (float [4]){150 + t * 150, 322, 140, 52}, name,
                choice->pick == REC_TOP && choice->top == t))
            continue;
        choice->pick = REC_TOP;
        choice->top = t;
        app->tourscene->rec_dirty = 1;
    }
}

/*
** "Top" and its number; the moment it is read at
*/
static void tops(app_t *app, rec_choice_t *choice)
{
    tourscene_t *scene = app->tourscene;
    int top = choice->top;

    if (tour_choice(app, (float [4]){300, 322, 320, 52},
            scene->rec_panel == RPANEL_WHO ? "Top actuel"
            : "Top avant le tournoi", choice->pick == REC_TOP)) {
        choice->pick = REC_TOP;
        scene->rec_dirty = 1;
    }
    choice->top = top_row(app, 640, 322, choice->top);
    if (choice->top != top) {
        choice->pick = REC_TOP;
        scene->rec_dirty = 1;
    }
    if (app->search.changed) {
        app->search.changed = 0;
        scroll_jump(&scene->list, 0);
    }
    search_field(app, (float [4]){1300, 322, 480, 52});
}

void tour_records_panel(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    rec_opt_t *opt = &app->rec_opt;
    rec_choice_t *choice = scene->rec_panel == RPANEL_TOURS ? &opt->tours
        : scene->rec_panel == RPANEL_WHO ? &opt->who : &opt->versus;

    if (tour_choice(app, (float [4]){130, 322, 150, 52}, "Tous",
            choice->pick == REC_ALL)) {
        choice->pick = REC_ALL;
        scene->rec_dirty = 1;
    }
    if (scene->rec_panel == RPANEL_TOURS)
        tiers(app, choice);
    else
        tops(app, choice);
    if (app->wg->mode != WG_IDLE)
        list(app, choice);
}
