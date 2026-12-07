/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** stats of a song or an artist in a window over its page: one bar from
** 0 to 100 per stat shown (its rank in the ranking chosen in the battle
** and rankings screens, app->arena.board, elo_percent, also chosen in
** the header),
** red to green (the other way for a flaw); "Choisir les stats" shows them
** all with a box, choice saved for every page (categories.tsv). The stats
** set by hand (songs only) are set by a click on their bar.
*/

#include "mp3player.h"

static const sfColor gray = {190, 190, 190, 255};

    #define PANEL_ROW 46
    #define BAR_X 790
    #define BAR_W 540

static float row_y(int row)
{
    return 240 + row * PANEL_ROW;
}

/*
** value of each stat of a song or an artist (resolved song): its rank in
** the ranking board (that of the arena, or of a tournament), the value
** set by hand, -2 = not for it
*/
void stat_values_read(app_t *app, int board, rank_t const *subject,
    int *values)
{
    library_t *lib = app->lib;
    arena_t arena = {subject->song ? KIND_SONG : KIND_ARTIST, board, 0};

    for (int i = 0; i < NB_STATS; i++) {
        arena.category = i;
        if (!stat_exists(lib, i))
            values[i] = -2;
        else if (i < MAX_CATEGORIES)
            values[i] = elo_percent(lib, &arena, rank_id(subject));
        else if (subject->song)
            values[i] = manual_get(lib, subject->song, i);
        else
            values[i] = -2;
    }
}

/*
** values are read once, when the window opens
*/
void stat_panel_open(app_t *app, statpanel_t *panel, rank_t const *subject)
{
    panel->open = 1;
    panel->subject = *subject;
    if (subject->song)
        panel->subject.song = song_resolve(app->lib, subject->song);
    stat_values_read(app, app->arena.board, &panel->subject,
        panel->values);
}

/*
** red -> yellow -> green as good goes from 0 to 1
*/
static sfColor bar_color(float good)
{
    float up = good * 2 - 1;

    if (good < 0.5)
        return (sfColor){220 + 20 * good, 60 + 280 * good, 60, 255};
    return (sfColor){230 - 160 * up, 200 - 10 * up, 60 + 30 * up, 255};
}

/*
** rect = {x, y, w, h} of the track, the value written at its right;
** board : ranking the value was read in (a flaw there is shown the
** other way)
*/
void stat_bar(app_t *app, int board, int stat, int value,
    float const *rect)
{
    float track[4] = {rect[0], rect[1], rect[2], rect[3]};
    sfColor back = {255, 255, 255, 40};
    sfColor fill = {0};
    float good = value / 100.0;
    float size = rect[3] + 8;
    char text[8];

    widget_rect(app, track, &back);
    snprintf(text, sizeof(text), "-");
    if (value >= 0) {
        if (category_flaw(app->lib, board, stat))
            good = 1 - good;
        fill = bar_color(good);
        track[2] = rect[2] * value / 100.0;
        widget_rect(app, track, &fill);
        snprintf(text, sizeof(text), "%d", value);
    }
    widget_text(app, text, (float [3]){rect[0] + rect[2] + 24, rect[1] - 8,
        size}, &sfWhite);
}

static void draw_bar(app_t *app, int stat, int value, float y)
{
    stat_bar(app, app->arena.board, stat, value,
        (float [4]){BAR_X, y + 14, BAR_W, 18});
}

/*
** a stat set by hand: a click on its bar sets it (steps of 5), the
** cross clears it
*/
static void manual_row(app_t *app, statpanel_t *panel, int stat, float y)
{
    float track[4] = {BAR_X, y + 4, BAR_W, 38};
    float clear[4] = {BAR_X + BAR_W + 90, y + 2, 40, 40};
    int value = 0;

    if (panel->values[stat] >= 0 && widget_icon_tip(app, clear, ICON_CLOSE,
            "Effacer"))
        value = -1;
    else if (app->wg->mode == WG_CLICK && mouse_in_rect(app, track)) {
        value = (int)((app->mouse.x - BAR_X) * 20 / BAR_W + 0.5) * 5;
        app->wg->mode = WG_IDLE;
    } else
        return;
    manual_set(app->lib, panel->subject.song->id, stat, value);
    db_save_manual(app->lib);
    panel->values[stat] = value;
}

static void stat_row(app_t *app, statpanel_t *panel, int stat, float y)
{
    cat_opt_t *opt = &app->lib->cats[stat];
    float name[4] = {450, y, 320, PANEL_ROW - 4};
    float box[4] = {396, y + 2, 38, 38};

    if (panel->choose && widget_icon(app, box, ICON_CHECK,
            opt->shown ? ICON_FILLED : ICON_DIM)) {
        opt->shown = !opt->shown;
        db_save_categories(app->lib);
    }
    widget_tip(app, name, opt->desc);
    widget_fit(app, stat_name(app->lib, stat), (float [4]){450, y + 6, 24, 320},
        &sfWhite);
    draw_bar(app, stat, panel->values[stat], y);
    if (stat >= MAX_CATEGORIES)
        manual_row(app, panel, stat, y);
}

/*
** the stats shown (every one while choosing), those of the songs only
** left out for an artist
*/
static void rows(app_t *app, statpanel_t *panel)
{
    int stat = 0;

    panel->nb = 0;
    for (int i = 0; i < NB_STATS; i++) {
        stat = stat_at(app->lib, i);
        if (stat < 0 || panel->values[stat] == -2
            || (!panel->choose && !app->lib->cats[stat].shown))
            continue;
        stat_row(app, panel, stat, row_y(panel->nb));
        panel->rows[panel->nb] = stat;
        panel->nb++;
    }
    if (panel->nb == 0)
        widget_text(app, "Aucune stat choisie.",
            (float [3]){450, row_y(0) + 6, 24}, &gray);
}

/*
** the name of the song or artist, then the ranking the bars are measured
** in, changed there (values read again)
*/
static void header(app_t *app, statpanel_t *panel)
{
    float choose[4] = {1440, 170, 48, 48};

    widget_text(app, "Stats", (float [3]){400, 165, 36}, &sfWhite);
    widget_fit(app, rank_name(&panel->subject),
        (float [4]){540, 178, 24, 440}, &gray);
    if (board_picker(app, 1000, 174, (float [2]){24, 340}))
        stat_values_read(app, app->arena.board, &panel->subject,
        panel->values);
    widget_tip(app, choose, "Choisir les stats");
    if (widget_icon(app, choose, ICON_SLIDERS, panel->choose ? ICON_FILLED
            : ICON_OUTLINE))
        panel->choose = !panel->choose;
    if (widget_icon_tip(app, (float [4]){1572, 150, 48, 48}, ICON_CLOSE,
            "Fermer"))
        panel->open = 0;
}

/*
** the window takes every click while it is open; called first when
** clicking, last when drawing
*/
void stat_panel(app_t *app, statpanel_t *panel)
{
    sfFloatRect view = app->view_rect;
    sfColor shade = {0, 0, 0, 170};
    sfColor back = {30, 30, 30, 245};
    char const *help = panel->subject.song
        ? "Clic sur la barre de « Biais de récence » : régler    |    "
        "Clic droit : description" : "Clic droit : description";

    if (!panel->open)
        return;
    widget_rect(app, (float [4]){view.left, view.top, view.width,
        view.height}, &shade);
    widget_rect(app, (float [4]){360, 150, 1200, 790}, &back);
    header(app, panel);
    rows(app, panel);
    widget_text(app, help, (float [3]){400, 900, 20}, &gray);
    if (app->wg->mode == WG_CLICK)
        app->wg->mode = WG_IDLE;
}

/*
** a right click on a row opens the window of its description
*/
void stat_panel_right(app_t *app, statpanel_t *panel)
{
    float rect[4] = {390, 0, 1150, PANEL_ROW - 4};

    for (int row = 0; row < panel->nb; row++) {
        rect[1] = row_y(row);
        if (mouse_in_rect(app, rect))
            catdesc_open(app, panel->rows[row]);
    }
}
