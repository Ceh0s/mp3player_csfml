/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** editor of a free bracket: its preview drawn as a bracket (the engine
** without players), each side writing where it comes from, the places of
** those who go nowhere at the right of their match; a click on a side
** chooses it, then Shift + click on an earlier match gives it its winner
** (Shift + right click: its loser); a click on the name of a column
** chooses it; Delete takes away the match, the column or the grouped
** matches chosen (a column with matches and a group ask twice); a match held moves (tournament_bracket_drag.c);
** "+" over a column adds a match at its bottom; the lower bracket is
** under the upper one, with its own names and "+" over its columns, and
** "Tour du bas" adds its next round already linked (custom_lower.c);
** the places are written "V 1" (its winner) and "P 5-8" (its loser,
** in green if it is qualified);
** the pencil of a column names it; the panel under it:
** tournament_bracket_panel.c
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};
static const sfColor chosen = {60, 70, 140, 255};
static const sfColor gold = {255, 200, 0, 255};
static const sfColor green = {90, 190, 110, 255};

void tour_bedit_open(app_t *app, format_t *fmt)
{
    tourscene_t *scene = app->tourscene;
    bedit_t *be = &scene->bedit;

    be->fmt = fmt;
    be->from = scene->mode;
    be->sel = -1;
    be->side = -1;
    be->x = 0;
    be->gen = fmt->nb_matches == 0;
    be->gen_ask = 0;
    be->col_edit = -1;
    be->col_sel = -1;
    be->col_low = 0;
    be->low = custom_lowers(fmt);
    be->level = 1;
    be->del_ask = 0;
    be->drag = -1;
    be->zone = 0;
    be->plan = NULL;
    tour_bedit_origins(app, NULL);
    custom_group_clear(fmt);
    if (be->gen_size < 2) {
        be->gen_size = 8;
        be->gen_reset = 1;
        be->gen_multi = 2;
    }
    if (fmt->nb_cols < 1)
        fmt->nb_cols = 1;
    scroll_jump(&be->list, 0);
    scene->mode = TOUR_BEDIT;
}

/*
** its seeds are written as these origins (a copy of them; NULL = none),
** unless the bracket is complete and made to be played several times side
** by side
*/
void tour_bedit_origins(app_t *app, origins_t const *origins)
{
    bedit_t *be = &app->tourscene->bedit;
    char why[96];

    free(be->origins.list);
    memset(&be->origins, 0, sizeof(origins_t));
    if (!origins || origins->nb == 0 || (!custom_problem(be->fmt, why)
            && split_count(be->fmt, origins->nb) > 1))
        return;
    be->origins.list = malloc(origins->nb * sizeof(origin_t));
    if (!be->origins.list)
        return;
    memcpy(be->origins.list, origins->list, origins->nb * sizeof(origin_t));
    be->origins.nb = origins->nb;
    be->origins.blocks = origins->blocks;
}

void tour_bedit_close(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    scene->bedit.col_edit = -1;
    if (scene->bedit.fmt)
        custom_group_clear(scene->bedit.fmt);
    scene->mode = scene->bedit.from;
    scene->bedit.fmt = NULL;
    scene->bedit.plan = NULL;
}

float tour_bedit_col_x(bedit_t const *be, int col)
{
    return 130 + col * BEDIT_COL_W - be->x;
}

static float col_x(bedit_t const *be, int col)
{
    return tour_bedit_col_x(be, col);
}

/*
** Shift + wheel: in width, within the columns
*/
void tour_bedit_wheel_x(app_t *app, float delta)
{
    bedit_t *be = &app->tourscene->bedit;
    float most = be->fmt ? be->fmt->nb_cols * BEDIT_COL_W - 1660 : 0;

    be->x -= delta * BEDIT_COL_W / 2;
    if (be->x > most)
        be->x = most;
    if (be->x < 0)
        be->x = 0;
}

/*
** "Tête de série 3" (or its origin "A2" when it is known), "Vainqueur
** M2", "Perdant M5" or "-" (buf : 48)
*/
void tour_source_text(bedit_t const *be, source_kind_t kind, int value,
    char *buf)
{
    if (kind == SRC_SEED && tour_seed_text(&be->origins, value - 1, buf))
        return;
    if (kind == SRC_SEED)
        snprintf(buf, 48, "Tête de série %d", value);
    else if (kind == SRC_WIN)
        snprintf(buf, 48, "Vainqueur M%d", value + 1);
    else if (kind == SRC_LOSE)
        snprintf(buf, 48, "Perdant M%d", value + 1);
    else
        snprintf(buf, 48, "-");
}

/*
** "5-8" from the places of the bracket (buf : 16)
*/
void tour_bedit_place(int const *place, int nb, int value, char *buf)
{
    int same = 0;

    for (int i = 0; i < 2 * nb; i++)
        same += place[i] == value;
    if (same > 1)
        snprintf(buf, 16, "%d-%d", value, value + same - 1);
    else
        snprintf(buf, 16, "%d", value);
}

static void frame(app_t *app, float const *box)
{
    float x = box[0] - 6;
    float y = box[1] - 6;
    float w = box[2] + 12;
    float h = box[3] + 12;

    widget_rect(app, (float [4]){x, y, w, 3}, &sfWhite);
    widget_rect(app, (float [4]){x, y + h - 3, w, 3}, &sfWhite);
    widget_rect(app, (float [4]){x, y + 3, 3, h - 6}, &sfWhite);
    widget_rect(app, (float [4]){x + w - 3, y + 3, 3, h - 6}, &sfWhite);
}

/*
** the box of the match i, its number, its sides, the places of its
** winner / loser when they go nowhere, and over it its condition
*/
static void draw_match(app_t *app, int i, float const *box,
    int const *place)
{
    bedit_t const *be = &app->tourscene->bedit;
    bmatch_t const *m = &be->fmt->matches[i];
    char text[48];
    char range[16];

    widget_box(app, box, be->side >= 0 && i < be->sel);
    if (i == be->sel && be->side >= 0)
        widget_rect(app, (float [4]){box[0] + 44, box[1] + 2 + be->side * 30,
            box[2] - 46, 30}, &chosen);
    snprintf(text, sizeof(text), "M%d", i + 1);
    widget_text(app, text, (float [3]){box[0] + 6, box[1] + 22, 18}, &gray);
    if (m->cond >= 0) {
        snprintf(text, sizeof(text), "Si le côté 2 gagne M%d", m->cond + 1);
        widget_fit(app, text, (float [4]){box[0], box[1] - 24, 16, box[2]},
            &gray);
    }
    for (int s = 0; s < 2; s++) {
        tour_source_text(be, m->kind[s], m->value[s], text);
        widget_fit(app, text, (float [4]){box[0] + 50, box[1] + 5 + s * 30,
            20, box[2] - 56}, m->kind[s] == SRC_NONE ? &gray : &sfWhite);
        if (place[2 * i + s] <= 0)
            continue;
        tour_bedit_place(place, be->fmt->nb_matches, place[2 * i + s], range);
        snprintf(text, sizeof(text), "%s %s", s == 0 ? "V" : "P", range);
        widget_text(app, text, (float [3]){box[0] + box[2] + 8,
            box[1] + 5 + s * 30, 20}, s == 1 && m->pass ? &green : &gold);
    }
    if (i == be->sel || m->grouped)
        frame(app, box);
}

static int shift_held(void)
{
    return sfKeyboard_isKeyPressed(sfKeyLShift)
        || sfKeyboard_isKeyPressed(sfKeyRShift);
}

/*
** Shift + click on the match i: an earlier match gives its winner (its
** loser on a right click) to the side waiting, the other side waits next
** if it is empty; a click alone chooses the side s of the match i
*/
static void click_match(app_t *app, int i, int s)
{
    bedit_t *be = &app->tourscene->bedit;
    format_t *fmt = be->fmt;

    app->wg->mode = WG_IDLE;
    be->del_ask = 0;
    if (tour_bedit_grouping(be))
        return;
    if (shift_held()) {
        if (be->sel < 0 || be->side < 0 || i >= be->sel)
            return;
        custom_link(fmt, be->sel, be->side, be->right ? SRC_LOSE : SRC_WIN,
            i);
        be->side = fmt->matches[be->sel].kind[1 - be->side] == SRC_NONE
            ? 1 - be->side : -1;
        return;
    }
    if (be->right)
        return;
    be->sel = i;
    be->side = s;
    be->level = fmt->matches[i].lower > 0 ? fmt->matches[i].lower : 1;
    be->col_sel = -1;
    tour_bedit_follow(app);
}

/*
** Escape: the match or the column chosen is left; returns 0 if there
** was none
*/
int tour_bedit_deselect(app_t *app)
{
    bedit_t *be = &app->tourscene->bedit;
    int had = be->sel >= 0 || be->col_sel >= 0 || tour_bedit_grouping(be);

    if (be->fmt)
        custom_group_clear(be->fmt);
    be->sel = -1;
    be->side = -1;
    be->col_sel = -1;
    be->del_ask = 0;
    return had;
}

/*
** matches of the column chosen (or of its lower part)
*/
static int chosen_size(bedit_t const *be)
{
    return be->col_low ? custom_lower_size(be->fmt, be->col_sel,
            be->col_low)
        : custom_column_size(be->fmt, be->col_sel);
}

/*
** Delete: the grouped matches (asked twice), the match chosen, or the
** column chosen (asked twice if it has matches; only its lower matches
** when its lower part is chosen)
*/
void tour_bedit_delete(app_t *app)
{
    bedit_t *be = &app->tourscene->bedit;

    if (!be->fmt || be->col_edit >= 0)
        return;
    if (tour_bedit_grouping(be)) {
        if (be->del_ask)
            custom_group_remove(be->fmt);
        be->del_ask = !be->del_ask;
        return;
    }
    if (be->sel >= 0 && be->sel < be->fmt->nb_matches) {
        custom_remove(be->fmt, be->sel);
        tour_bedit_deselect(app);
        return;
    }
    if (be->col_sel < 0 || (be->fmt->nb_cols < 2 && !be->col_low))
        return;
    if (chosen_size(be) > 0 && !be->del_ask) {
        be->del_ask = 1;
        return;
    }
    if (be->col_low)
        custom_drop_lower(be->fmt, be->col_sel, be->col_low);
    else
        custom_drop_column(be->fmt, be->col_sel);
    tour_bedit_deselect(app);
}

static void boxes(app_t *app, int const *place)
{
    bedit_t *be = &app->tourscene->bedit;
    stage_t const *st = &be->stage;
    float box[4] = {0, 0, BEDIT_BOX_W, TOUR_BOX_H};
    link_geo_t geo = {st, &be->list, col_x(be, 0), BEDIT_COL_W,
        BEDIT_BOX_W};

    tour_links_draw(app, &geo);
    for (int i = 0; i < st->nb; i++) {
        box[0] = col_x(be, i < be->fmt->nb_matches
            ? tour_bedit_drawn_col(be, i) : st->m[i].col);
        if (box[0] + BEDIT_COL_W < 120 || box[0] - 40 > 1810)
            continue;
        box[1] = scroll_y(&be->list, st->m[i].y) - TOUR_BOX_H / 2;
        if (!scroll_seen(&be->list, box[1], TOUR_BOX_H))
            continue;
        if (app->wg->mode == WG_CLICK && mouse_in_rect(app, box)) {
            click_match(app, i, app->mouse.y >= box[1] + TOUR_BOX_H / 2);
            return;
        }
        if (app->wg->mode == WG_DRAW)
            draw_match(app, i, box, place);
    }
}

/*
** the name typed for a column: kept by Enter or the check ("" = "Tour
** n"), left by Escape or a click elsewhere (save 0)
*/
void tour_bedit_name_end(app_t *app, int save)
{
    bedit_t *be = &app->tourscene->bedit;
    char const *name = be->col_text;

    while (*name == ' ')
        name++;
    if (save && be->fmt && be->col_edit >= 0)
        custom_name_column(be->fmt, be->col_edit, be->col_low, name);
    be->col_edit = -1;
}

/*
** a character typed in the name ("|" separates the names in the files)
*/
void tour_bedit_type(app_t *app, sfUint32 code)
{
    bedit_t *be = &app->tourscene->bedit;

    if (be->col_edit >= 0 && code != '|')
        text_input_n(app, be->col_text, COLUMN_NAME, code);
}

/*
** top of the names over the columns, or over those of a lower bracket
** (they scroll with it)
*/
static float names_y(bedit_t const *be, int lower)
{
    return lower ? scroll_y(&be->list, be->stage.lower_y[lower]) - 54
        : BEDIT_TOP - 54;
}

/*
** the field of the column being named (kept in sight); returns 1 if a click is used
** (a click elsewhere leaves it and is swallowed)
*/
static int name_field(app_t *app, bedit_t *be, float x)
{
    float y = names_y(be, be->col_low);
    float bottom = tour_bedit_bottom(app) - 44;

    if (be->col_low && y < BEDIT_TOP)
        y = BEDIT_TOP;
    if (y > bottom)
        y = bottom;
    widget_field(app, (float [4]){x, y - 2, BEDIT_BOX_W, 44}, be->col_text, 1);
    if (widget_icon_tip(app, (float [4]){x + BEDIT_BOX_W + 10, y, 40, 40}, ICON_CHECK, "Enregistrer")) {
        tour_bedit_name_end(app, 1);
        return 1;
    }
    if (app->wg->mode != WG_CLICK)
        return app->wg->mode == WG_IDLE;
    tour_bedit_name_end(app, 0);
    app->wg->mode = WG_IDLE;
    return 1;
}

/*
** its name ("Tour n" if it has none, framed when the column is chosen,
** a click on it chooses it), its pencil
*/
static void column_title(app_t *app, bedit_t *be, int c, int lower)
{
    char text[64];
    float x = col_x(be, c);
    float y = names_y(be, lower);
    float name[4] = {x - 4, y, BEDIT_BOX_W - 100, 48};
    int on = be->col_sel == c && be->col_low == lower;

    custom_round_name(be->fmt, c, lower, text);
    if (app->wg->mode == WG_CLICK && mouse_in_rect(app, name)) {
        tour_bedit_deselect(app);
        be->col_sel = c;
        be->col_low = lower;
        be->level = lower > 0 ? lower : 1;
        app->wg->mode = WG_IDLE;
        return;
    }
    if (app->wg->mode == WG_DRAW && on)
        frame(app, (float [4]){name[0] + 6, name[1] + 6, name[2] - 12,
            name[3] - 12});
    widget_fit(app, text, (float [4]){x, y + 10, 20, BEDIT_BOX_W - 110},
        on ? &sfWhite : &gray);
    if (widget_icon_tip(app, (float [4]){x + BEDIT_BOX_W + 10, y + 4, 40,
            40}, ICON_EDIT, "Renommer")) {
        be->col_edit = c;
        be->col_low = lower;
        be->col_sel = -1;
        snprintf(be->col_text, COLUMN_NAME, "%s",
            custom_column_name(be->fmt, c, lower));
    }
}

/*
** "+" over a column: a match at its bottom; returns 1 if it was added
*/
static int column_plus(app_t *app, bedit_t *be, int c, int lower)
{
    if (!widget_icon_tip(app, (float [4]){col_x(be, c) + BEDIT_BOX_W - 40,
            names_y(be, lower) + 4, 40, 40}, ICON_PLUS, "Ajouter un match"))
        return 0;
    be->sel = custom_add(be->fmt, c, lower);
    be->side = be->sel >= 0 ? 0 : -1;
    be->col_sel = -1;
    return 1;
}

/*
** the name of each column, "+" adds a match at its bottom; the empty
** column at the end can be taken away
*/
static void columns(app_t *app, bedit_t *be)
{
    format_t *fmt = be->fmt;
    float x = 0;

    for (int c = 0; c < fmt->nb_cols; c++) {
        x = col_x(be, c);
        if (x < 120 || x + BEDIT_BOX_W > 1810)
            continue;
        if (c == be->col_edit && !be->col_low)
            continue;
        column_title(app, be, c, 0);
        if (column_plus(app, be, c, 0))
            return;
        if (c == fmt->nb_cols - 1 && c > 0 && be->stage.base[c] == fmt->nb_matches
            && widget_icon_tip(app, (float [4]){x + BEDIT_BOX_W - 90,
                BEDIT_TOP - 50, 40, 40}, ICON_TRASH, "Retirer la colonne")) {
            custom_drop_column(fmt, c);
            return;
        }
    }
}

/*
** a lower bracket: a line over it, the names of its columns
*/
static void lower_columns(app_t *app, bedit_t *be, int lower)
{
    float x = 0;

    if (be->stage.lower_y[lower] <= 0
        || !scroll_seen(&be->list, names_y(be, lower) - 6, 60))
        return;
    if (app->wg->mode == WG_DRAW)
        widget_rect(app, (float [4]){120, names_y(be, lower) - 8, 1690, 2},
            &(sfColor){90, 90, 90, 255});
    for (int c = 0; c < be->fmt->nb_cols && app->wg->mode != WG_IDLE; c++) {
        x = col_x(be, c);
        if (x < 120 || x + BEDIT_BOX_W > 1810
            || (c == be->col_edit && be->col_low == lower))
            continue;
        column_title(app, be, c, lower);
        if (app->wg->mode != WG_IDLE)
            column_plus(app, be, c, lower);
    }
}

/*
** the preview: the engine without players, laid out again (its format
** borrows the matches of the one edited); the matches held are drawn
** under the mouse
*/
static void preview(bedit_t *be)
{
    stage_t *st = &be->stage;

    st->fmt = *be->fmt;
    if (stage_room(st, st->fmt.nb_matches, st->fmt.nb_cols) == 84) {
        st->nb = 0;
        return;
    }
    custom_layout(st);
    for (int k = custom_lowers(be->fmt) + 1; k <= be->low; k++)
        stage_add_lower(st, k);
    tour_bedit_held(be);
}

/*
** "Tour du bas": the next round of the lower bracket chosen (the one of
** the match or the column clicked last), brought in sight; with nobody
** left to pair, the lower bracket is shown, then a column
** is added
*/
static void lower_round(bedit_t *be)
{
    int added = custom_lower_round(be->fmt, be->level);
    int last = 0;

    if (!added && be->low >= be->level)
        be->fmt->nb_cols++;
    if (be->low < be->level)
        be->low = be->level;
    be->sel = -1;
    be->side = -1;
    be->col_sel = -1;
    be->del_ask = 0;
    custom_group_clear(be->fmt);
    if (!added)
        return;
    for (int i = 0; i < be->fmt->nb_matches; i++)
        if (be->fmt->matches[i].lower == be->level)
            last = be->fmt->matches[i].col;
    if ((last + 1) * BEDIT_COL_W - 1660 > be->x)
        be->x = (last + 1) * BEDIT_COL_W - 1660;
    preview(be);
    scroll_jump(&be->list, be->stage.lower_y[be->level] - CUSTOM_LOWER_GAP);
}

/*
** "Bracket": another lower bracket, empty, under the others; "Tour du bas"
** then fills it
*/
static void add_bracket(bedit_t *be)
{
    if (be->low >= LOWER_MAX)
        return;
    be->low++;
    be->level = be->low;
    preview(be);
    scroll_jump(&be->list, be->stage.lower_y[be->low] - CUSTOM_LOWER_GAP);
}

/*
** the zone being drawn: its frame over a light fill
*/
static void zone_draw(app_t *app, bedit_t const *be)
{
    float rect[4];

    tour_bedit_zone_rect(app, be, rect);
    widget_rect(app, rect, &(sfColor){255, 200, 0, 40});
    widget_rect(app, (float [4]){rect[0], rect[1], rect[2], 2}, &gold);
    widget_rect(app, (float [4]){rect[0], rect[1] + rect[3] - 2, rect[2], 2},
        &gold);
    widget_rect(app, (float [4]){rect[0], rect[1], 2, rect[3]}, &gold);
    widget_rect(app, (float [4]){rect[0] + rect[2] - 2, rect[1], 2, rect[3]},
        &gold);
}

static void canvas(app_t *app, bedit_t *be, int const *place)
{
    float area[4] = {120, BEDIT_TOP, 1690, tour_bedit_bottom(app)
        - BEDIT_TOP};

    scroll_frame(&be->list, area, be->stage.height);
    if (app->wg->mode == WG_DRAW)
        scroll_bar_draw(app, &be->list);
    if (!scroll_rows_begin(app, &be->list))
        return;
    for (int k = 1; k <= LOWER_MAX && app->wg->mode != WG_IDLE; k++)
        lower_columns(app, be, k);
    boxes(app, place);
    if (be->zone == 2 && app->wg->mode == WG_DRAW)
        zone_draw(app, be);
    scroll_rows_end(app);
    if (app->wg->mode == WG_CLICK && !be->right
        && mouse_in_rect(app, area))
        tour_bedit_deselect(app);
}

/*
** the first problem of the bracket, followed by the origin of the seed it
** is about if it is known (buf : 128 bytes); 0 if there is none
*/
static int problem_text(bedit_t const *be, char *buf)
{
    char name[32];
    int seed = 0;

    if (!custom_problem(be->fmt, buf))
        return 0;
    if (sscanf(buf, "Tête de série %d", &seed) == 1
        && tour_seed_text(&be->origins, seed - 1, name))
        snprintf(buf + strlen(buf), 32, " (%.28s)", name);
    return 1;
}

/*
** title, "Partir de...", "Tour du bas", "Bracket", "Colonne", what to do, the first
** problem
*/
static void top(app_t *app, bedit_t *be)
{
    char text[TOURNEY_NAME + 16];
    char label[TOURNEY_NAME];

    snprintf(text, sizeof(text), "Bracket : %s",
        format_label(app->lib, be->fmt, label));
    widget_fit(app, text, (float [4]){130, 116, 30, 296}, &sfWhite);
    if (tour_choice(app, (float [4]){440, 108, 236, 56}, "Lignes longues",
            app->lib->settings.bracket_lines)) {
        app->lib->settings.bracket_lines = !app->lib->settings.bracket_lines;
        db_save_settings(app->lib);
    }
    if (tour_choice(app, (float [4]){684, 108, 136, 56}, "Grille",
            app->lib->settings.bracket_grid)) {
        app->lib->settings.bracket_grid = !app->lib->settings.bracket_grid;
        db_save_settings(app->lib);
    }
    if (widget_icon_button(app, (float [4]){828, 108, 226, 56},
            ICON_BRACKET, "Partir de…")) {
        be->gen = !be->gen;
        be->gen_ask = 0;
    }
    snprintf(text, sizeof(text), be->level > 1 ? "Tour du bas %d"
        : "Tour du bas", be->level);
    if (widget_icon_button(app, (float [4]){1062, 108, 266, 56}, ICON_PLUS,
            text))
        lower_round(be);
    if (widget_icon_button(app, (float [4]){1336, 108, 214, 56}, ICON_PLUS,
            "Bracket"))
        add_bracket(be);
    if (widget_icon_button(app, (float [4]){1558, 108, 222, 56}, ICON_PLUS,
            "Colonne"))
        be->fmt->nb_cols++;
    widget_text(app, "Maj + clic : vainqueur d'un match d'avant, Maj + clic "
        "droit : son perdant, Suppr : retirer, glisser dans le vide : grouper", (float [3]){130, 176, 20},
        &gray);
    if (be->del_ask && (be->col_sel >= 0 || tour_bedit_grouping(be))) {
        if (tour_bedit_grouping(be))
            snprintf(text, sizeof(text), "Suppr encore : les %d matchs "
                "groupés", custom_group_count(be->fmt));
        else
            snprintf(text, sizeof(text), "Suppr encore : %s (%d match%s)",
                be->col_low ? "ce tour du bas" : "la colonne",
                chosen_size(be), chosen_size(be) > 1 ? "s" : "");
        widget_fit(app, text, (float [4]){1080, 176, 20, 700},
            &(sfColor){255, 110, 110, 255});
    } else if (problem_text(be, text))
        widget_fit(app, text, (float [4]){1080, 176, 20, 700},
            &(sfColor){255, 110, 110, 255});
}

void tour_bedit_view(app_t *app)
{
    bedit_t *be = &app->tourscene->bedit;
    int *place = NULL;

    if (!be->fmt)
        return;
    preview(be);
    place = custom_places_new(be->fmt);
    if (!place)
        return;
    if (be->right) {
        canvas(app, be, place);
        free(place);
        return;
    }
    if (be->sel >= be->fmt->nb_matches)
        be->sel = -1;
    if (be->col_edit >= 0 && name_field(app, be, col_x(be, be->col_edit))) {
        free(place);
        return;
    }
    tour_format_save(app, be->fmt, (float [4]){1360, 36, 420, 56});
    top(app, be);
    columns(app, be);
    tour_bedit_panel(app, place);
    if (app->wg->mode != WG_IDLE)
        canvas(app, be, place);
    free(place);
    if (app->tourscene->mode == TOUR_BEDIT && widget_back(app))
        tour_bedit_close(app);
}
