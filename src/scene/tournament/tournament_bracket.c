/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** a phase of a tournament drawn as boxes: one column per round, each
** match at the height given by its format and linked to the matches it
** comes from, the image of each player before its name; a match ready
** to be played is framed, a click plays it;
** the match of the cursor has a white frame (blinking while the arrows
** move it); wider than the screen, it also scrolls in width (x_pos);
** the sides found by the search are lit (tournament_find.c)
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};
static const sfColor sim_color = {110, 180, 255, 255};

/*
** where the image starts in a box: after a seed of two or three digits
*/
static float image_x(stage_t const *st)
{
    return st->nb_players >= 100 ? 42 : 32;
}

/*
** wide enough for a name to be read; 7 columns (a swiss phase of 16
** players) fit in the screen
*/
float tour_column_w(stage_t const *st)
{
    float width = 1660.0 / (st->view_cols > 0 ? st->view_cols : 1);
    float least = 208 + image_x(st);

    if (width > 320)
        return 320;
    return width < least ? least : width;
}

/*
** left of the column col on the screen
*/
float tour_column_x(app_t *app, int col)
{
    tourscene_t *scene = app->tourscene;

    return 130 + col * tour_column_w(&scene->stage) - scene->x_pos;
}

/*
** a side of the match m[index]: its score in blue if a game of it was
** simulated
*/
static void side(app_t *app, int index, int s, float const *box)
{
    tourscene_t *scene = app->tourscene;
    tmatch_t const *m = &scene->stage.m[index];
    rank_t const *rank = tour_rank(scene, m->ids[s]);
    sfColor const *color = m->winner == 1 - s ? &gray : &sfWhite;
    int sim = tournament_sim_match(scene->tour, &scene->stage, index);
    float y = box[1] + 3 + s * 30;
    float x = image_x(&scene->stage);
    char text[32] = "-";

    if (!rank) {
        tour_seed_text(&scene->origins, m->seeds[s], text);
        widget_text(app, m->ids[s] == TOURNEY_BYE ? "Exempt" : text,
            (float [3]){box[0] + x + 2, y, 22}, &gray);
        return;
    }
    tour_find_fill(app, rank, (float [4]){box[0] + 2, box[1] + 2 + s * 30,
        box[2] - 4, 30});
    snprintf(text, sizeof(text), "%d", m->seeds[s] + 1);
    widget_text(app, text, (float [3]){box[0] + 8, y + 3, 18}, &gray);
    widget_image(app, image_get(app, rank, 1), (float [4]){box[0] + x,
        y + 1, 26, 26}, rank->artist != NULL);
    widget_fit(app, rank_name(rank), (float [4]){box[0] + x + 32, y, 22,
        box[2] - x - 64}, color);
    if (m->ids[1 - s] >= 0) {
        snprintf(text, sizeof(text), "%d", m->wins[s]);
        widget_text(app, text, (float [3]){box[0] + box[2] - 26, y, 22},
            sim ? &sim_color : color);
    }
    if (mouse_in_rect(app, (float [4]){box[0], y, box[2], 30}))
        scene->hover = *rank;
}

/*
** white, apart from the yellow frame of a match ready to be played;
** blinking (about 1.2 s) while the arrows move the cursor
*/
static void cursor_frame(app_t *app, float const *box)
{
    tourscene_t const *scene = app->tourscene;
    sfColor color = scene->navigate ? focus_color(scene->blink) : sfWhite;

    widget_frame(app, box, 9, &color);
}

/*
** returns 1 if it is now played or its games shown (the phase must not
** be read further)
*/
static int match_box(app_t *app, int index, float const *box)
{
    stage_t *st = &app->tourscene->stage;
    char name[64];

    if (st->m[index].tag && app->wg->mode == WG_DRAW) {
        stage_tag_name(st, index, name);
        widget_fit(app, name, (float [4]){box[0], box[1] - 34, 20, box[2]},
            &gray);
    }
    if (stage_playable(st, index)) {
        if (widget_button(app, box, "")) {
            tour_play(app, index);
            return 1;
        }
        if (app->wg->mode == WG_DRAW)
            widget_box(app, box, 1);
    } else if (tour_info_can(st, index) && app->wg->mode == WG_CLICK
        && mouse_in_rect(app, box)) {
        app->tourscene->info = index;
        app->wg->mode = WG_IDLE;
        return 1;
    } else if (app->wg->mode == WG_DRAW)
        widget_box(app, box, 0);
    if (app->wg->mode != WG_DRAW)
        return 0;
    side(app, index, 0, box);
    side(app, index, 1, box);
    if (index == app->tourscene->cursor)
        cursor_frame(app, box);
    tour_find_frame(app, index, box);
    return 0;
}

/*
** returns 1 if a match is now played
*/
static int boxes(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    stage_t *st = &scene->stage;
    float width = tour_column_w(st);
    float box[4] = {0, 0, width - 40, TOUR_BOX_H};
    link_geo_t geo = {st, &scene->list, tour_column_x(app, 0), width,
        width - 40};

    tour_links_draw(app, &geo);
    tour_qualified_draw(app, 1);
    tour_qualified_draw(app, 0);
    for (int i = 0; i < st->nb; i++) {
        if (stage_hidden(st, i))
            continue;
        box[0] = tour_column_x(app, st->m[i].col);
        if (box[0] + width < 120 || box[0] - 40 > 1810)
            continue;
        box[1] = scroll_y(&scene->list, st->m[i].y) - TOUR_BOX_H / 2;
        if (scroll_seen(&scene->list, box[1] - 30, TOUR_BOX_H + 30)
            && match_box(app, i, box))
            return 1;
    }
    return 0;
}

/*
** the names of the columns over them; one cut on the left or on the
** right of the phase is not written; y : their top, lower : 0 for the
** upper bracket, else the number of the lower one
*/
static void titles(app_t *app, stage_t const *st, float y, int lower)
{
    float width = tour_column_w(&app->tourscene->stage);
    float x = 0;
    char name[64];

    for (int c = 0; c < st->view_cols; c++) {
        x = tour_column_x(app, c);
        if (x < 120 || x + width - 40 > 1810)
            continue;
        stage_column_name(st, c, lower, name);
        if (name[0] == ' ' && tour_qualified_column(st, c, lower))
            snprintf(name, sizeof(name), "Qualifiés");
        if (name[0] != ' ')
            widget_fit(app, name, (float [4]){x, y, lower ? 20 : 22,
                width - 40}, &gray);
    }
}

/*
** a lower bracket under the others: its title and the names of its
** columns, scrolling with it; top : of the phase (or of its part)
*/
static void lower_title(app_t *app, stage_t const *st, float top, int lower)
{
    tourscene_t *scene = app->tourscene;
    float y = scroll_y(&scene->list, top + st->lower_y[lower]);
    char text[32] = "Bracket du bas";

    if (st->lower_y[lower] <= 0 || app->wg->mode != WG_DRAW
        || !scroll_seen(&scene->list, y - 70, 70))
        return;
    if (lower > 1)
        snprintf(text, sizeof(text), "Bracket du bas %d", lower);
    widget_text(app, text, (float [3]){130 - scene->x_pos,
        y - 70, 24}, &sfWhite);
    titles(app, st, y - 36, lower);
}

static void lower_titles(app_t *app, stage_t const *st, float top)
{
    for (int k = 1; k <= LOWER_MAX; k++)
        lower_title(app, st, top, k);
}

/*
** a phase cut into parts: the name of each one, its columns under it
*/
static void part_titles(app_t *app, stage_t const *st)
{
    tourscene_t *scene = app->tourscene;
    char name[64];
    float y = 0;

    if (app->wg->mode != WG_DRAW)
        return;
    for (int p = 0; p < st->nb_parts; p++) {
        y = scroll_y(&scene->list, st->parts[p].top);
        lower_titles(app, &st->parts[p], st->parts[p].top + SPLIT_HEAD);
        if (!scroll_seen(&scene->list, y, SPLIT_HEAD))
            continue;
        split_name(st, p, name);
        widget_text(app, name, (float [3]){130 - scene->x_pos, y + 4, 26},
            &sfWhite);
        titles(app, &st->parts[p], y + 46, 0);
    }
}

/*
** area and height of the phase given to its scroll (before a jump to
** the cursor too)
*/
void tour_bracket_frame(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    float area[4] = {120, TOUR_TOP, 1690,
        CONTENT_BOTTOM + app->extra_h - TOUR_TOP};

    scroll_frame(&scene->list, area, scene->stage.height);
}

void tour_bracket_rounds(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    if (scene->stage.nb_parts == 0)
        titles(app, &scene->stage, TOUR_TOP - 40, 0);
    tour_bracket_frame(app);
    scroll_bar_draw(app, &scene->list);
    if (scene->stage.nb_players == 0 && scene->tab >= scene->tour->nb_phases)
        widget_text(app, "Nombre de joueurs pas encore connu",
            (float [3]){130, TOUR_TOP + 10, 24}, &gray);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    part_titles(app, &scene->stage);
    lower_titles(app, &scene->stage, 0);
    tour_groups_draw(app);
    tour_swiss_draw(app);
    boxes(app);
    scroll_rows_end(app);
}
