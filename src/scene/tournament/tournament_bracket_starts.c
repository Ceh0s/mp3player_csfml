/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the players who start in a free bracket, in the panel of its editor:
** "À placer", a button for each one no side takes yet (A1, B2... or the
** number of its seed); a click puts it in the side chosen, or in the
** first empty one, and the next empty side waits; what gives these
** players (standings or by group) when the bracket is the one of a
** planned phase
*/

#include "mp3player.h"

    #define START_X 680
    #define START_END 1790

static const sfColor gray = {180, 180, 180, 255};

/*
** seeds that can be chosen: those taken plus one for each empty side, or
** all the players of the phase when they are known
*/
int tour_bedit_seeds(bedit_t const *be)
{
    format_t const *fmt = be->fmt;
    int seeds = 0;

    for (int i = 0; i < 2 * fmt->nb_matches; i++)
        seeds += fmt->matches[i / 2].kind[i % 2] == SRC_SEED
            || fmt->matches[i / 2].kind[i % 2] == SRC_NONE;
    if (custom_seeds(fmt) > seeds)
        seeds = custom_seeds(fmt);
    return be->origins.nb > seeds ? be->origins.nb : seeds;
}

/*
** the first empty side from the side number from (2 * match + side), in a
** loop; -1 if there is none
*/
static int empty_side(format_t const *fmt, int from)
{
    int nb = 2 * fmt->nb_matches;
    int at = 0;

    for (int k = 0; k < nb; k++) {
        at = (from + k) % nb;
        if (fmt->matches[at / 2].kind[at % 2] == SRC_NONE)
            return at;
    }
    return -1;
}

/*
** 1 if the row under the preview is used while no match is chosen:
** players to place, or what gives them
*/
int tour_bedit_has_starts(bedit_t const *be)
{
    return empty_side(be->fmt, 0) >= 0 || (be->plan
        && be->origins.blocks > 1);
}

/*
** the match chosen is brought in sight (its panel makes the preview
** smaller)
*/
void tour_bedit_follow(app_t *app)
{
    bedit_t *be = &app->tourscene->bedit;
    float x = be->fmt->matches[be->sel].col * BEDIT_COL_W;
    float height = tour_bedit_bottom(app) - BEDIT_TOP;
    float y = be->stage.m[be->sel].y - be->list.pos;

    if (x < be->x)
        be->x = x;
    if (x + BEDIT_COL_W - 1660 > be->x)
        be->x = x + BEDIT_COL_W - 1660;
    if (y >= TOUR_BOX_H / 2 && y <= height - TOUR_BOX_H / 2)
        return;
    be->list.area[3] = height;
    scroll_jump(&be->list, be->stage.m[be->sel].y - height / 2);
}

static void put(app_t *app, int seed)
{
    bedit_t *be = &app->tourscene->bedit;
    int at = be->sel >= 0 && be->side >= 0 ? 2 * be->sel + be->side
        : empty_side(be->fmt, 0);

    if (at < 0)
        return;
    custom_link(be->fmt, at / 2, at % 2, SRC_SEED, seed);
    be->sel = at / 2;
    be->side = -1;
    be->col_sel = -1;
    be->del_ask = 0;
    at = empty_side(be->fmt, at + 1);
    if (at >= 0) {
        be->sel = at / 2;
        be->side = at % 2;
    }
    tour_bedit_follow(app);
}

/*
** taken[seed] = 1 if a side has this seed (1 = the first; to free)
*/
static char *taken_seeds(format_t const *fmt, int seeds)
{
    char *taken = calloc(seeds + 1, 1);
    bmatch_t const *m = NULL;

    for (int i = 0; taken && i < 2 * fmt->nb_matches; i++) {
        m = &fmt->matches[i / 2];
        if (m->kind[i % 2] == SRC_SEED && m->value[i % 2] <= seeds)
            taken[m->value[i % 2]] = 1;
    }
    return taken;
}

/*
** as many as the row can hold: the others come when these are placed
*/
void tour_bedit_starts(app_t *app, bedit_t *be)
{
    float rect[4] = {START_X + 120, BEDIT_PANEL + app->extra_h
        + BEDIT_LAST_ROW, 0, 52};
    int seeds = be->origins.nb > 0 ? be->origins.nb : tour_bedit_seeds(be);
    char *taken = NULL;
    char text[32];
    int shown = 0;

    if (empty_side(be->fmt, 0) < 0)
        return;
    taken = taken_seeds(be->fmt, seeds);
    for (int seed = 1; taken && seed <= seeds; seed++) {
        if (taken[seed])
            continue;
        snprintf(text, sizeof(text), "%d", seed);
        tour_seed_text(&be->origins, seed - 1, text);
        rect[2] = widget_text_width(app, text, 24) + 36;
        if (rect[0] + rect[2] > START_END)
            break;
        if (widget_button(app, rect, text)) {
            put(app, seed);
            break;
        }
        rect[0] += rect[2] + 8;
        shown++;
    }
    free(taken);
    if (shown > 0)
        widget_text(app, "À placer", (float [3]){START_X, rect[1] + 12, 22},
            &gray);
}

/*
** the players of the planned phase, read again
*/
static void read_origins(app_t *app, bedit_t *be)
{
    origins_t origins = {NULL, 0, 0};

    tour_bedit_origins(app, tour_plan_origins(be->plan, be->plan_phase,
        &origins) == 0 ? &origins : NULL);
    free(origins.list);
}

/*
** the editor was just opened on the bracket of this phase of plan; with
** nobody in it yet, its players are given by group when there are groups
*/
void tour_bedit_planned(app_t *app, tplan_t *plan, int phase)
{
    bedit_t *be = &app->tourscene->bedit;

    if (phase < 1)
        return;
    be->plan = plan;
    be->plan_phase = phase;
    read_origins(app, be);
    if (custom_seeds(be->fmt) > 0 || be->origins.blocks < 2
        || plan->phases[phase].placement != PLACE_RANK)
        return;
    plan->phases[phase].placement = PLACE_GROUP;
    read_origins(app, be);
}

void tour_bedit_placement(app_t *app, bedit_t *be)
{
    float y = BEDIT_PANEL + app->extra_h + BEDIT_LAST_ROW;
    placement_t *placement = NULL;

    if (!be->plan || be->origins.blocks < 2)
        return;
    placement = &be->plan->phases[be->plan_phase].placement;
    widget_text(app, "Placement", (float [3]){130, y + 12, 22}, &gray);
    if (tour_choice(app, (float [4]){260, y, 190, 52}, "Classement",
            *placement == PLACE_RANK)) {
        *placement = PLACE_RANK;
        read_origins(app, be);
    }
    if (tour_choice(app, (float [4]){460, y, 190, 52}, "Par groupe",
            *placement == PLACE_GROUP)) {
        *placement = PLACE_GROUP;
        read_origins(app, be);
    }
}
