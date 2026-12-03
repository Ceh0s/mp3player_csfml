/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** creation of a tournament, left column: name, songs or artists, where
** the players come from, games of a match, category of the games,
** seeding, match for the third place
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};

void tour_create_start(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    tournament_t *draft = &scene->draft;

    memset(draft, 0, sizeof(tournament_t));
    snprintf(draft->name, TOURNEY_NAME, "Tournoi %d",
        app->lib->next_tournament > 0 ? app->lib->next_tournament : 1);
    draft->kind = app->arena.kind;
    draft->board = app->arena.board;
    draft->bo = 1;
    draft->drawn = 1;
    draft->seeding = 1;
    scene->seed_cat = CAT_ALL;
    scene->mode = TOUR_CREATE;
    tour_candidates(app);
}

/*
** a button showing its choice as "> name <"
*/
static int choice(app_t *app, float const *rect, char const *name, int on)
{
    char label[64];

    snprintf(label, sizeof(label), on ? "> %s <" : "%s", name);
    return widget_button(app, rect, label);
}

static void label(app_t *app, char const *text, float y)
{
    widget_text(app, text, (float [3]){130, y, 24}, &sfWhite);
}

/*
** kind and source change the players: the list is made again
*/
static void players(app_t *app, tournament_t *draft)
{
    board_t *board = board_by_id(app->lib, draft->board);
    int old[2] = {draft->kind, draft->board};

    label(app, "Participants", 280);
    if (choice(app, (float [4]){130, 312, 240, 52}, "Musiques",
            draft->kind == KIND_SONG))
        draft->kind = KIND_SONG;
    if (choice(app, (float [4]){390, 312, 240, 52}, "Artistes",
            draft->kind == KIND_ARTIST))
        draft->kind = KIND_ARTIST;
    label(app, "Tirés de", 390);
    if (widget_button(app, (float [4]){130, 422, 52, 52}, "<"))
        draft->board = previous_board(app->lib, board);
    widget_fit(app, board ? board->name : "?", (float [4]){200, 430, 26,
        620}, &sfWhite);
    if (widget_button(app, (float [4]){838, 422, 52, 52}, ">"))
        draft->board = next_board(app->lib, board);
    if (old[0] != (int)draft->kind || old[1] != draft->board)
        tour_candidates(app);
}

static void games(app_t *app, tournament_t *draft)
{
    int bo[3] = {1, 3, 5};
    char name[8];

    label(app, "Matchs", 500);
    for (int i = 0; i < 3; i++) {
        snprintf(name, sizeof(name), "BO%d", bo[i]);
        if (choice(app, (float [4]){130 + i * 180, 532, 160, 52}, name,
                draft->bo == bo[i]))
            draft->bo = bo[i];
    }
    label(app, "Catégorie des manches", 610);
    if (choice(app, (float [4]){130, 642, 340, 52}, "Tirée au hasard",
            draft->drawn))
        draft->drawn = 1;
    if (choice(app, (float [4]){490, 642, 340, 52}, "Tout confondu",
            !draft->drawn))
        draft->drawn = 0;
}

/*
** the categories in their order, then TOTAL
*/
static int next_category(library_t const *lib, int category, int step)
{
    int nb = lib->nb_cats + 1;
    int pos = lib->nb_cats;

    for (int i = 0; i < lib->nb_cats; i++)
        if (stat_at(lib, i) == category)
            pos = i;
    pos = (pos + step + nb) % nb;
    return pos == lib->nb_cats ? CAT_TOTAL : stat_at(lib, pos);
}

static void seeding(app_t *app, tourscene_t *scene)
{
    int old[2] = {scene->draft.seeding, scene->seed_cat};

    label(app, "Têtes de série", 720);
    if (choice(app, (float [4]){130, 752, 140, 52}, "Elo",
            scene->draft.seeding))
        scene->draft.seeding = 1;
    if (choice(app, (float [4]){290, 752, 200, 52}, "Au hasard",
            !scene->draft.seeding))
        scene->draft.seeding = 0;
    if (scene->draft.seeding) {
        if (widget_button(app, (float [4]){520, 752, 52, 52}, "<"))
            scene->seed_cat = next_category(app->lib, scene->seed_cat, -1);
        widget_fit(app, category_name(app->lib, scene->seed_cat),
            (float [4]){585, 762, 22, 240}, &sfWhite);
        if (widget_button(app, (float [4]){838, 752, 52, 52}, ">"))
            scene->seed_cat = next_category(app->lib, scene->seed_cat, 1);
    }
    if (old[0] != scene->draft.seeding || old[1] != scene->seed_cat)
        tour_candidates(app);
}

static void bottom(app_t *app, tourscene_t *scene)
{
    float y = 840 + app->extra_h;
    float create[4] = {1430, y, 350, 56};
    int nb = tour_checked(scene);

    if (choice(app, (float [4]){130, y, 480, 56}, scene->draft.third
            ? "Match pour la 3e place : oui" : "Match pour la 3e place : non",
            0))
        scene->draft.third = !scene->draft.third;
    if (nb > TOURNEY_MAX)
        widget_text(app, "256 participants au plus",
            (float [3]){1030, y + 16, 22}, &gray);
    if (nb < 2 || nb > TOURNEY_MAX) {
        if (app->wg->mode == WG_DRAW)
            widget_icon(app, (float [4]){create[0] + 8, y + 4, 48, 48},
                ICON_CHECK, ICON_DIM);
        widget_text(app, "Créer le tournoi", (float [3]){create[0] + 70,
            y + 14, 24}, &gray);
        return;
    }
    if (widget_icon_button(app, create, ICON_CHECK, "Créer le tournoi"))
        tour_create_done(app);
}

void tour_create_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;

    widget_text(app, "Nouveau tournoi", (float [3]){130, 115, 40},
        &sfWhite);
    label(app, "Nom", 180);
    widget_field(app, (float [4]){130, 212, 760, 52}, scene->draft.name,
        !app->search.focus);
    players(app, &scene->draft);
    games(app, &scene->draft);
    seeding(app, scene);
    tour_players_view(app);
    bottom(app, scene);
    if (app->tourscene->mode == TOUR_CREATE && widget_back(app))
        tour_back_to_list(app);
}
