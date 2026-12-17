/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** list of the tournaments (the last created first): name, players and
** where it stands, its prize pool; a click opens its page; buttons: new tournament,
** formats, VRS
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

/*
** where it stands: the round of its next match, its winner, or the end
** of its last phase (the next one is not added yet); state : NAME_LEN + 16
*/
static void state_of(app_t *app, tournament_t const *tour, char *state)
{
    stage_t *st = &app->tourscene->stage;
    char round[64];
    rank_t rank;

    snprintf(state, NAME_LEN + 16, "Aucune phase");
    if (tour->nb_phases == 0
        || stage_build(tour, tour->nb_phases - 1, st) == 84)
        return;
    if (st->done && tournament_nb_waiting(tour) == 0 && st->nb_players > 0
        && tournament_planned_left(tour) == 0 && st->nb_parts == 0) {
        tour_rank_of(app->lib, tour->kind, st->rank[0].id, &rank);
        snprintf(state, NAME_LEN + 16, "Vainqueur : %s", rank_name(&rank));
        return;
    }
    if (st->done) {
        snprintf(state, NAME_LEN + 16, "Phase %d terminée", tour->nb_phases);
        return;
    }
    stage_round_name(st, stage_next(st), round);
    if (tour->nb_phases > 1)
        snprintf(state, NAME_LEN + 16, "Phase %d : %s", tour->nb_phases,
            round);
    else
        snprintf(state, NAME_LEN + 16, "%s", round);
}

/*
** "16 musiques - Élimination directe - Quarts de finale"
*/
static void status(app_t *app, tournament_t const *tour, char *line)
{
    char state[NAME_LEN + 16];

    state_of(app, tour, state);
    snprintf(line, NAME_LEN + 64, "%s%d %s   -   %s", tier_prefix(tour->tier),
        tour->nb_players, tour->kind == KIND_SONG ? "musiques" : "artistes",
        state);
}

static int row(app_t *app, tournament_t *tour, float y)
{
    char line[NAME_LEN + 64];
    char money[32];
    float width = 0;

    if (widget_button(app, (float [4]){130, y, 1100, 52}, ""))
        return tour_open(app, tour) == 0;
    if (app->wg->mode != WG_DRAW)
        return 0;
    widget_fit(app, tour->name, (float [4]){150, y + 10, 26, 480},
        &sfWhite);
    status(app, tour, line);
    widget_fit(app, line, (float [4]){650, y + 15, 20, 420}, &gray);
    money_text(tournament_prize_pool(tour), money, sizeof(money));
    width = widget_text_width(app, money, 22);
    widget_text(app, money, (float [3]){1210 - width, y + 13, 22}, &gray);
    return 0;
}

static void rows(app_t *app)
{
    scroll_t *list = &app->tourscene->list;
    float area[4] = {120, TOUR_ROWS_Y, 1120,
        CONTENT_BOTTOM + app->extra_h - TOUR_ROWS_Y};
    int nb = 0;
    float y = 0;

    for (tournament_t *tour = app->lib->tournaments; tour; tour = tour->next)
        nb++;
    scroll_frame(list, area, nb * 62);
    scroll_bar_draw(app, list);
    if (!scroll_rows_begin(app, list))
        return;
    nb = 0;
    for (tournament_t *tour = app->lib->tournaments; tour; tour = tour->next) {
        y = scroll_y(list, nb * 62);
        nb++;
        if (scroll_seen(list, y, 52) && row(app, tour, y))
            break;
    }
    scroll_rows_end(app);
}

void tour_list_view(app_t *app)
{
    widget_text(app, "Tournois", (float [3]){130, 115, 40}, &sfWhite);
    if (!app->lib->tournaments)
        widget_text(app, "Aucun tournoi.", (float [3]){130, TOUR_ROWS_Y, 26},
            &gray);
    else
        rows(app);
    if (widget_icon_button(app, (float [4]){1300, TOUR_ROWS_Y, 480, 56},
            ICON_PLUS, "Nouveau tournoi")) {
        tour_create_start(app);
        return;
    }
    if (widget_icon_button(app, (float [4]){1300, TOUR_ROWS_Y + 72, 480, 56},
            ICON_SLIDERS, "Formats")) {
        tour_formats_open(app, 0, TOUR_LIST);
        return;
    }
    if (widget_icon_button(app, (float [4]){1300, TOUR_ROWS_Y + 144, 480, 56},
            ICON_TROPHY, "Classement VRS")) {
        tour_vrs_open(app);
        return;
    }
    if (widget_back(app))
        scene_back(app);
}
