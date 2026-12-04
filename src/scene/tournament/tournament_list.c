/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** list of the tournaments (the last created first): name, players,
** format and where it stands; a click opens its bracket
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

/*
** "16 musiques - BO3 - Quarts de finale" or "... - Vainqueur : X"
*/
static void status(app_t *app, tournament_t const *tour, char *line)
{
    bracket_t *b = &app->tourscene->bracket;
    char state[NAME_LEN + 16];
    rank_t rank;
    int champion = 0;
    int round = 0;
    int match = 0;

    if (bracket_build(tour, b) == 84) {
        snprintf(line, NAME_LEN + 64, "%s", "");
        return;
    }
    champion = bracket_champion(b);
    if (champion != TOURNEY_TBD) {
        tour_rank_of(app->lib, tour->kind, champion, &rank);
        snprintf(state, sizeof(state), "Vainqueur : %s", rank_name(&rank));
    } else {
        bracket_place(b, bracket_next(b), &round, &match);
        bracket_round_name(b, round, match, state);
    }
    snprintf(line, NAME_LEN + 64, "%d %s   -   BO%d   -   %s",
        tour->nb_players, tour->kind == KIND_SONG ? "musiques" : "artistes",
        tour->bo, state);
}

static int row(app_t *app, tournament_t *tour, float y)
{
    char line[NAME_LEN + 64];

    if (widget_button(app, (float [4]){130, y, 1100, 52}, ""))
        return tour_open(app, tour) == 0;
    if (app->wg->mode != WG_DRAW)
        return 0;
    widget_fit(app, tour->name, (float [4]){150, y + 10, 26, 480},
        &sfWhite);
    status(app, tour, line);
    widget_fit(app, line, (float [4]){650, y + 15, 20, 570}, &gray);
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
    if (widget_back(app))
        scene_back(app);
}
