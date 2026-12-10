/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** what gives the seeds of a planned phase, under its settings: the
** standings of the phase before, its results by group, or a list made by
** hand; this list: for each seed the result that takes it (another one
** chosen swaps them) and its first match
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

    #define PLACE_X 1000
    #define PLACE_TOP 350
    #define PLACE_ROW_H 56

/*
** the origin of this seed (0 = the first), written in buf (32 bytes) and
** 1 returned if it is known, else buf is not changed
*/
int tour_seed_text(origins_t const *origins, int seed, char *buf)
{
    char text[32];

    if (seed < 0 || seed >= origins->nb)
        return 0;
    origin_text(&origins->list[seed], origins->blocks, text);
    if (text[0] == '\0')
        return 0;
    memcpy(buf, text, sizeof(text));
    return 1;
}

/*
** who the seeds of this phase of plan will be (out->list is to free);
** returns 84 if the players of the phase before are not known
*/
int tour_plan_origins(tplan_t const *plan, int phase, origins_t *out)
{
    int *players = malloc((2 * plan->nb_phases + 1) * sizeof(int));
    int ret = 84;

    if (players && phase > 0) {
        plan_sizes(plan, players, players + plan->nb_phases);
        ret = placement_expected(&plan->phases[phase],
            &plan->phases[phase - 1].fmt, players[phase - 1], out);
    }
    free(players);
    return ret;
}

/*
** the list starts from the results by group
*/
static void start_hand(tplan_t const *plan, int phase)
{
    plan_phase_t *ph = &plan->phases[phase];
    origins_t origins = {NULL, 0, 0};

    ph->placement = PLACE_GROUP;
    if (tour_plan_origins(plan, phase, &origins) == 0 && origins.nb > 0
        && placement_set(ph, origins.list, origins.nb) == 0)
        ph->placement = PLACE_HAND;
    free(origins.list);
}

/*
** "Par groupe" only after groups or parts; the list is not offered while
** the players of the phase before are not known
*/
void tour_placement_row(app_t *app, plan_edit_t const *edit, float y)
{
    plan_phase_t *ph = &edit->plan->phases[*edit->open];
    origins_t origins = {NULL, 0, 0};
    int known = tour_plan_origins(edit->plan, *edit->open, &origins) == 0;

    free(origins.list);
    widget_text(app, "Placement", (float [3]){PLACE_X, y + 12, 24}, &gray);
    if (tour_choice(app, (float [4]){PLACE_X + 200, y, 170, 52},
            "Classement", ph->placement == PLACE_RANK))
        ph->placement = PLACE_RANK;
    if ((origins.blocks > 1 || ph->placement == PLACE_GROUP)
        && tour_choice(app, (float [4]){PLACE_X + 390, y, 170, 52},
            "Par groupe", ph->placement == PLACE_GROUP))
        ph->placement = PLACE_GROUP;
    if ((!known && ph->placement != PLACE_HAND) || !tour_choice(app,
            (float [4]){PLACE_X + 580, y, 170, 52}, "À la main",
            ph->placement == PLACE_HAND))
        return;
    if (ph->placement != PLACE_HAND)
        start_hand(edit->plan, *edit->open);
    app->tourscene->place_open = ph->placement == PLACE_HAND;
    scroll_jump(&app->tourscene->list, 0);
}

static void place_name(app_t *app, int index, char *buf)
{
    char text[32] = "-";

    tour_seed_text(app->tourscene->place_edit, index, text);
    snprintf(buf, PICK_NAME, "%s", text);
}

/*
** first[seed] : its first match drawn in st, -1 if none
*/
static int *first_matches(stage_t const *st)
{
    int *first = malloc((st->nb_players + 1) * sizeof(int));
    int seed = 0;

    for (int i = 0; first && i < st->nb_players; i++)
        first[i] = -1;
    for (int i = 0; first && i < st->nb; i++)
        for (int s = 0; s < 2 && !stage_hidden(st, i); s++) {
            seed = st->m[i].seeds[s];
            if (seed >= 0 && (first[seed] < 0
                    || st->m[i].col < st->m[first[seed]].col))
                first[seed] = i;
        }
    return first;
}

/*
** "Quarts de finale : contre B3", the name of the group in groups (the
** round alone while the opponent comes from a match)
*/
static void match_text(app_t *app, stage_t const *st, int const *at,
    float y)
{
    tmatch_t const *m = &st->m[at[1]];
    int other = m->seeds[0] == at[0] ? m->seeds[1] : m->seeds[0];
    char round[64];
    char name[32];
    char text[128];

    stage_round_name(st, at[1], round);
    if (st->fmt.type == FMT_GROUPS) {
        group_name(m->round, round);
        snprintf(text, sizeof(text), "%s", round);
    } else if (tour_seed_text(app->tourscene->place_edit, other, name))
        snprintf(text, sizeof(text), "%s : contre %s", round, name);
    else
        snprintf(text, sizeof(text), "%s", round);
    widget_fit(app, text, (float [4]){PLACE_X + 300, y + 12, 22, 450},
        &gray);
}

/*
** returns 1 if two seeds were swapped
*/
static int row(app_t *app, int i, float y)
{
    origins_t *edit = app->tourscene->place_edit;
    pick_t pick = {edit->nb, i, &place_name};
    origin_t tmp = edit->list[i];
    float rect[4] = {PLACE_X + 80, y, 200, 48};
    char text[32] = "-";
    int chosen = 0;

    snprintf(text, sizeof(text), "%d", i + 1);
    widget_text(app, text, (float [3]){PLACE_X + 10, y + 12, 22}, &gray);
    tour_seed_text(edit, i, text);
    if (app->wg->mode == WG_DRAW)
        widget_box(app, rect, 0);
    chosen = widget_pick_list(app, rect, text, &pick);
    if (chosen < 0 || chosen >= edit->nb || chosen == i)
        return 0;
    edit->list[i] = edit->list[chosen];
    edit->list[chosen] = tmp;
    return 1;
}

static int rows(app_t *app, stage_t const *st, int const *first)
{
    tourscene_t *scene = app->tourscene;
    int changed = 0;
    float y = 0;

    scroll_frame(&scene->list, (float [4]){PLACE_X - 10, PLACE_TOP, 790,
        CONTENT_BOTTOM + app->extra_h - PLACE_TOP}, scene->place_edit->nb
        * PLACE_ROW_H);
    scroll_bar_draw(app, &scene->list);
    if (!scroll_rows_begin(app, &scene->list))
        return 0;
    for (int i = 0; i < scene->place_edit->nb && !changed; i++) {
        y = scroll_y(&scene->list, i * PLACE_ROW_H);
        if (!scroll_seen(&scene->list, y, 48))
            continue;
        changed = row(app, i, y);
        if (app->wg->mode == WG_DRAW && first && i < st->nb_players
            && first[i] >= 0)
            match_text(app, st, (int [2]){i, first[i]}, y);
    }
    scroll_rows_end(app);
    return changed;
}

void tour_placement_view(app_t *app, plan_edit_t const *edit)
{
    tourscene_t *scene = app->tourscene;
    plan_phase_t *ph = &edit->plan->phases[*edit->open];
    origins_t origins = {NULL, 0, 0};
    stage_t st = {0};
    int *first = NULL;

    if (tour_plan_origins(edit->plan, *edit->open, &origins) == 84)
        origins.nb = 0;
    if (origins.nb == 0)
        widget_text(app, "Joueurs de la phase d'avant inconnus",
            (float [3]){PLACE_X, PLACE_TOP, 22}, &gray);
    scene->place_edit = &origins;
    if (app->wg->mode == WG_DRAW && origins.nb > 0) {
        tour_stage_empty(&ph->fmt, origins.nb, 0, &st);
        first = first_matches(&st);
    }
    if (rows(app, &st, first))
        placement_set(ph, origins.list, origins.nb);
    scene->place_edit = NULL;
    free(first);
    free(origins.list);
    stage_free(&st);
}
