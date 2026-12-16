/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** panel under the preview of a free bracket: the match chosen (its
** games, moved up / down or to another column, removed, the source of
** each side by < >, the places of those who go nowhere after it), or
** "Partir de..." : a single or double elimination of N players made in
** its place (in two clicks when it is not empty), some of them starting
** in the lower bracket if wanted; a match can be played
** only if the side 2 of an earlier one wins it
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

/*
** 1 if no other side than the side s of the match i comes from it
*/
static int source_free(format_t const *fmt, int i, int s,
    source_kind_t kind, int value)
{
    bmatch_t const *m = NULL;

    if (kind == SRC_NONE)
        return 1;
    for (int k = 0; k < fmt->nb_matches; k++) {
        m = &fmt->matches[k];
        for (int side = 0; side < 2; side++)
            if ((k != i || side != s) && m->kind[side] == kind
                && m->value[side] == value)
                return 0;
    }
    return 1;
}

/*
** the option k of a side of the match i: nothing, the seeds (as
** many as tour_bedit_seeds), then the winner and the loser of each earlier
** match
*/
static void option_at(int seeds, int k, source_kind_t *kind, int *value)
{
    *kind = SRC_NONE;
    *value = 0;
    if (k >= 1 && k <= seeds) {
        *kind = SRC_SEED;
        *value = k;
    } else if (k > seeds) {
        *kind = (k - seeds - 1) % 2 == 0 ? SRC_WIN : SRC_LOSE;
        *value = (k - seeds - 1) / 2;
    }
}

/*
** the next free option after (step 1) or before (-1) the current one
*/
static void step_source(bedit_t *be, int s, int step)
{
    format_t *fmt = be->fmt;
    int i = be->sel;
    bmatch_t const *m = &fmt->matches[i];
    int seeds = tour_bedit_seeds(be);
    int nb = 0;
    int k = 0;
    source_kind_t kind = SRC_NONE;
    int value = 0;

    nb = 1 + seeds + 2 * i;
    for (int j = 0; j < nb; j++) {
        option_at(seeds, j, &kind, &value);
        if (kind == m->kind[s] && (kind == SRC_NONE || value == m->value[s]))
            k = j;
    }
    for (int tries = 0; tries < nb; tries++) {
        k = (k + step + nb) % nb;
        option_at(seeds, k, &kind, &value);
        if (source_free(fmt, i, s, kind, value)) {
            custom_link(fmt, i, s, kind, value);
            return;
        }
    }
}

/*
** the options of the side waiting (be->pick_side) that are free, in the
** order of step_source; returns their number, the index-th one in kind
** and value
*/
static int free_options(bedit_t const *be, int s, int index,
    source_kind_t *kind, int *value)
{
    format_t const *fmt = be->fmt;
    int i = be->sel;
    int seeds = tour_bedit_seeds(be);
    int nb = 0;
    int found = 0;
    source_kind_t k = SRC_NONE;
    int v = 0;

    nb = 1 + seeds + 2 * i;
    for (int j = 0; j < nb; j++) {
        option_at(seeds, j, &k, &v);
        if (!source_free(fmt, i, s, k, v)
            && !(k == fmt->matches[i].kind[s] && v == fmt->matches[i].value[s]))
            continue;
        if (found == index) {
            *kind = k;
            *value = v;
        }
        found++;
    }
    return found;
}

static void source_name(app_t *app, int index, char *buf)
{
    bedit_t *be = &app->tourscene->bedit;
    source_kind_t kind = SRC_NONE;
    int value = 0;
    char text[48];

    free_options(be, be->pick_side, index, &kind, &value);
    tour_source_text(be, kind, value, text);
    snprintf(buf, PICK_NAME, "%s", text);
}

static void source_pick(app_t *app, bedit_t *be, int s, float const *rect)
{
    bmatch_t const *m = &be->fmt->matches[be->sel];
    pick_t pick = {0, 0, &source_name};
    source_kind_t kind = SRC_NONE;
    int value = 0;
    char text[48];
    int chosen = 0;

    be->pick_side = s;
    pick.nb = free_options(be, s, -1, &kind, &value);
    for (int k = 0; k < pick.nb; k++) {
        free_options(be, s, k, &kind, &value);
        if (kind == m->kind[s] && (kind == SRC_NONE || value == m->value[s]))
            pick.current = k;
    }
    tour_source_text(be, m->kind[s], m->value[s], text);
    chosen = widget_pick_list(app, rect, text, &pick);
    if (chosen < 0)
        return;
    free_options(be, s, chosen, &kind, &value);
    custom_link(be->fmt, be->sel, s, kind, value);
}

static void side_row(app_t *app, bedit_t *be, int s, float x)
{
    float y = (BEDIT_PANEL + app->extra_h) + 64;
    char text[48];

    snprintf(text, sizeof(text), "Côté %d", s + 1);
    widget_text(app, text, (float [3]){x, y + 12, 22}, &gray);
    if (widget_button(app, (float [4]){x + 100, y, 52, 52}, "<"))
        step_source(be, s, -1);
    source_pick(app, be, s, (float [4]){x + 158, y, 316, 52});
    if (widget_button(app, (float [4]){x + 480, y, 52, 52}, ">"))
        step_source(be, s, 1);
}

/*
** place of the winner (out 0) or the loser (out 1) going nowhere: by
** hand with - and +, "Auto" gives back the automatic one; a loser can be
** qualified for the next phase
*/
static void place_row(app_t *app, int const *place, int out, float x)
{
    bedit_t *be = &app->tourscene->bedit;
    int *manual = &be->fmt->matches[be->sel].place[out];
    int *pass = &be->fmt->matches[be->sel].pass;
    float y = (BEDIT_PANEL + app->extra_h) + 128;
    int shown = place[2 * be->sel + out];
    char text[48];
    char range[16];

    if (shown <= 0)
        return;
    widget_text(app, out == 0 ? "Vainqueur" : "Perdant", (float [3]){x,
        y + 12, 22}, &gray);
    if (widget_button(app, (float [4]){x + 140, y, 52, 52}, "-") && shown > 1)
        *manual = shown - 1;
    tour_bedit_place(place, be->fmt->nb_matches, shown, range);
    snprintf(text, sizeof(text), "Place %s", range);
    widget_text(app, text, (float [3]){x + 206, y + 12, 22}, &sfWhite);
    if (widget_button(app, (float [4]){x + 360, y, 52, 52}, "+")
        && shown < 2 * be->fmt->nb_matches)
        *manual = shown + 1;
    if (*manual > 0 && widget_button(app, (float [4]){x + 430, y, 120, 52},
            "Auto"))
        *manual = 0;
    if (out == 1 && widget_button(app, (float [4]){x + 570, y, 240, 52},
            *pass ? "Qualifié : oui" : "Qualifié : non"))
        *pass = !*pass;
}

/*
** the next condition (step 1) or the one before (-1): always (-1), then
** each earlier match, in a loop
*/
static int step_cond(int cond, int step, int sel)
{
    cond += step;
    if (cond < -1)
        return sel - 1;
    if (cond >= sel)
        return -1;
    return cond;
}

static void cond_name(app_t *app, int index, char *buf)
{
    if (index == 0)
        snprintf(buf, PICK_NAME, "Toujours");
    else
        snprintf(buf, PICK_NAME, "Si le côté 2 gagne M%d", index);
    (void)app;
}

/*
** always played, or only if the side 2 of an earlier match wins it
*/
static void cond_row(app_t *app, bedit_t *be)
{
    int *cond = &be->fmt->matches[be->sel].cond;
    float y = BEDIT_PANEL + app->extra_h + BEDIT_LAST_ROW;
    char text[48];
    pick_t pick;
    int chosen = 0;

    widget_text(app, "Joué", (float [3]){130, y + 12, 22}, &gray);
    if (widget_button(app, (float [4]){230, y, 52, 52}, "<"))
        *cond = step_cond(*cond, -1, be->sel);
    if (*cond >= 0)
        snprintf(text, sizeof(text), "Si le côté 2 gagne M%d", *cond + 1);
    else
        snprintf(text, sizeof(text), "Toujours");
    pick = (pick_t){be->sel + 1, *cond + 1, &cond_name};
    chosen = widget_pick_list(app, (float [4]){288, y, 316, 52}, text, &pick);
    if (chosen >= 0)
        *cond = chosen - 1;
    if (widget_button(app, (float [4]){610, y, 52, 52}, ">"))
        *cond = step_cond(*cond, 1, be->sel);
}

/*
** its games, up / down, to the column before / after, removal
*/
static int match_row(app_t *app, bedit_t *be)
{
    bmatch_t *m = &be->fmt->matches[be->sel];
    float y = (BEDIT_PANEL + app->extra_h);
    int values[3] = {1, 3, 5};
    char text[32];

    snprintf(text, sizeof(text), "M%d", be->sel + 1);
    widget_text(app, text, (float [3]){130, y + 10, 28}, &sfWhite);
    for (int i = 0; i < 3; i++) {
        snprintf(text, sizeof(text), "BO%d", values[i]);
        if (tour_choice(app, (float [4]){230 + i * 130, y, 120, 52}, text,
                m->bo == values[i]))
            m->bo = values[i];
    }
    if (widget_button(app, (float [4]){640, y, 170, 52}, "Monter"))
        be->sel = custom_move(be->fmt, be->sel, -1, 0);
    if (widget_button(app, (float [4]){820, y, 200, 52}, "Descendre"))
        be->sel = custom_move(be->fmt, be->sel, 1, 0);
    if (widget_button(app, (float [4]){1040, y, 230, 52}, "< Colonne"))
        be->sel = custom_move(be->fmt, be->sel, -1, 1);
    if (widget_button(app, (float [4]){1280, y, 230, 52}, "Colonne >"))
        be->sel = custom_move(be->fmt, be->sel, 1, 1);
    if (m->y > 0 && widget_button(app, (float [4]){1590, y, 200, 52},
            "Hauteur auto"))
        m->y = 0;
    if (!widget_icon_tip(app, (float [4]){1530, y + 4, 44, 44}, ICON_TRASH,
            "Supprimer"))
        return 0;
    custom_remove(be->fmt, be->sel);
    be->sel = -1;
    be->side = -1;
    return 1;
}

/*
** the players who start in the lower bracket: none, or half of those of
** the upper one, doubled by +
*/
static void gen_lower(app_t *app, bedit_t *be, float y)
{
    int half = be->gen_size / 2;
    char text[48];

    if (be->gen_low > 0 && !custom_hybrid_ok(be->gen_size, be->gen_low, 0))
        be->gen_low = half;
    if (widget_button(app, (float [4]){530, y, 52, 52}, "-"))
        be->gen_low = be->gen_low > half ? be->gen_low / 2 : 0;
    snprintf(text, sizeof(text), "%d en bas au départ", be->gen_low);
    widget_text(app, text, (float [3]){600, y + 12, 24}, &sfWhite);
    if (widget_button(app, (float [4]){858, y, 52, 52}, "+")
        && custom_hybrid_ok(be->gen_size, be->gen_low > 0 ? 2 * be->gen_low
            : half, 0))
        be->gen_low = be->gen_low > 0 ? 2 * be->gen_low : half;
}

/*
** a double elimination: its end (crossed semi-finals need two winners in
** the lower bracket: 8 players if nobody starts there); with more lower
** brackets, only the reset of its finals
*/
static void gen_end(app_t *app, bedit_t *be, float y)
{
    char text[48];

    if (be->gen_double > 2)
        be->gen_cross = 0;
    if (be->gen_double == 2 && tour_choice(app, (float [4]){930, y, 300, 52}, "Grande finale",
            !be->gen_cross))
        be->gen_cross = 0;
    if (be->gen_double == 2
        && custom_hybrid_ok(be->gen_size, be->gen_low, 1)) {
        if (tour_choice(app, (float [4]){1250, y, 420, 52},
                "Demi-finales croisées", be->gen_cross))
            be->gen_cross = 1;
    } else
        be->gen_cross = 0;
    snprintf(text, sizeof(text), "Reset : %s", be->gen_reset ? "oui"
        : "non");
    if (!be->gen_cross && widget_button(app, (float [4]){930, y + 64, 300,
            52}, text))
        be->gen_reset = !be->gen_reset;
}

static void gen_size(app_t *app, bedit_t *be, float y)
{
    int least = custom_multi_least(be->gen_double);
    char text[48];

    if (be->gen_size > BRACKET_GEN_MAX)
        be->gen_size = BRACKET_GEN_MAX;
    if (be->gen_size < least)
        be->gen_size = least;
    if (widget_button(app, (float [4]){130, y, 52, 52}, "-")
        && be->gen_size > least)
        be->gen_size /= 2;
    snprintf(text, sizeof(text), be->gen_double == 2 && be->gen_low > 0
        ? "%d en haut" : "%d joueurs", be->gen_size);
    widget_text(app, text, (float [3]){200, y + 12, 24}, &sfWhite);
    if (widget_button(app, (float [4]){458, y, 52, 52}, "+")
        && be->gen_size < BRACKET_GEN_MAX)
        be->gen_size *= 2;
}

/*
** "X élimination": out after X defeats, with X - 1 lower brackets
*/
static void multi_name(app_t *app, int index, char *buf)
{
    (void)app;
    snprintf(buf, PICK_NAME, "%d élimination", index + 2);
}

/*
** the one chosen, framed as the other choices: a click lists them
*/
static int gen_multi_pick(app_t *app, pick_t const *pick, float y,
    int chosen)
{
    char name[PICK_NAME];
    char shown[PICK_NAME + 8];
    int picked = 0;

    multi_name(app, pick->current, name);
    snprintf(shown, sizeof(shown), "> %s <", name);
    picked = widget_pick_list(app, (float [4]){588, y, 264, 52}, shown, pick);
    return picked >= 0 ? picked : chosen;
}

static void gen_multi(app_t *app, bedit_t *be, float y)
{
    pick_t pick = {LOWER_MAX, be->gen_multi - 2, &multi_name};
    char name[PICK_NAME];
    int chosen = -1;

    if (widget_button(app, (float [4]){530, y, 52, 52}, "<"))
        chosen = be->gen_multi > 2 ? be->gen_multi - 3 : 0;
    multi_name(app, pick.current, name);
    if (!be->gen_double && tour_choice(app, (float [4]){588, y, 264, 52},
            name, 0))
        be->gen_double = be->gen_multi;
    else if (be->gen_double)
        chosen = gen_multi_pick(app, &pick, y, chosen);
    if (widget_button(app, (float [4]){858, y, 52, 52}, ">"))
        chosen = be->gen_multi <= LOWER_MAX ? be->gen_multi - 1
            : LOWER_MAX - 1;
    if (chosen < 0)
        return;
    be->gen_multi = chosen + 2;
    be->gen_double = be->gen_multi;
}

/*
** single or X elimination, players (a power of 2), third place; those
** who start in the lower bracket (double elimination) and its end
*/
static void gen_choices(app_t *app, bedit_t *be)
{
    float y = BEDIT_PANEL + app->extra_h;

    if (tour_choice(app, (float [4]){130, y, 380, 52},
            "Élimination directe", !be->gen_double))
        be->gen_double = 0;
    gen_multi(app, be, y);
    gen_size(app, be, y + 64);
    if (be->gen_double) {
        if (be->gen_double == 2)
            gen_lower(app, be, y + 64);
        gen_end(app, be, y);
    } else if (widget_button(app, (float [4]){530, y + 64, 380, 52},
            be->gen_third ? "3e place : oui" : "3e place : non"))
        be->gen_third = !be->gen_third;
}

static void generator(app_t *app, bedit_t *be)
{
    int ask = be->fmt->nb_matches > 0 && !be->gen_ask;

    gen_choices(app, be);
    if (!widget_icon_button(app, (float [4]){130, (BEDIT_PANEL + app->extra_h) + 128, 460,
            56}, ICON_BRACKET, be->gen_ask ? "Remplacer le bracket"
            : "Générer"))
        return;
    if (ask) {
        be->gen_ask = 1;
        return;
    }
    be->fmt->bo = custom_bo(be->fmt);
    if (be->gen_double == 2 && (be->gen_low > 0 || be->gen_cross))
        custom_from_hybrid(be->fmt, be->gen_size, be->gen_low,
            (int [2]){be->gen_cross, be->gen_reset});
    else if (be->gen_double)
        custom_from_multi(be->fmt, be->gen_size, be->gen_double,
            be->gen_reset);
    else
        custom_from_single(be->fmt, be->gen_size, be->gen_third);
    be->gen = 0;
    be->low = custom_lowers(be->fmt);
    be->level = 1;
    be->gen_ask = 0;
    be->sel = -1;
    be->side = -1;
    be->x = 0;
    scroll_jump(&be->list, 0);
}

/*
** bottom of the preview: over the panel of the match chosen or of
** "Partir de...", over a single row (matches grouped, players to place),
** or that of the screen when there is nothing to show under it
*/
float tour_bedit_bottom(app_t *app)
{
    bedit_t const *be = &app->tourscene->bedit;
    float bottom = BEDIT_BOTTOM + app->extra_h;

    if (be->gen || (be->sel >= 0 && !tour_bedit_grouping(be)))
        return bottom;
    if (tour_bedit_grouping(be) || tour_bedit_has_starts(be))
        return bottom + BEDIT_LAST_ROW;
    return bottom + BEDIT_LAST_ROW + 68;
}

/*
** matches grouped: their number (they are moved by the mouse or the
** arrows) and their removal in two clicks
*/
static void group_row(app_t *app, bedit_t *be)
{
    float y = BEDIT_PANEL + app->extra_h + BEDIT_LAST_ROW;
    char text[48];

    snprintf(text, sizeof(text), "%d matchs groupés",
        custom_group_count(be->fmt));
    widget_text(app, text, (float [3]){130, y + 10, 28}, &sfWhite);
    if (widget_icon_button(app, (float [4]){480, y, 420, 52}, ICON_TRASH,
            be->del_ask ? "Confirmer la suppression" : "Supprimer"))
        tour_bedit_delete(app);
}

void tour_bedit_panel(app_t *app, int const *place)
{
    bedit_t *be = &app->tourscene->bedit;

    if (be->gen) {
        generator(app, be);
        return;
    }
    if (tour_bedit_grouping(be)) {
        group_row(app, be);
        return;
    }
    if (be->sel < 0 || be->sel >= be->fmt->nb_matches) {
        tour_bedit_placement(app, be);
        tour_bedit_starts(app, be);
        return;
    }
    if (match_row(app, be))
        return;
    side_row(app, be, 0, 130);
    side_row(app, be, 1, 820);
    place_row(app, place, 0, 130);
    place_row(app, place, 1, 820);
    cond_row(app, be);
    tour_bedit_starts(app, be);
}
