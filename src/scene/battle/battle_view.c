/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** content of the battle screen: ranking, category, the two cards,
** buttons (called to draw it and to handle a click, see widgets.c)
*/

#include "mp3player.h"
#include <math.h>

static const sfColor gray = {180, 180, 180, 255};

/*
** shared rank, as the leaderboard: 1 + the members of the pool with a
** higher rounded Elo (the pool is scored in the category in play at
** every draw, elo_pick_pair)
*/
static int card_place(battle_t const *battle, double rating)
{
    long mine = lround(rating);
    int above = 0;

    for (int i = 0; i < battle->pool.nb; i++)
        above += lround(battle->pool.items[i].rating) > mine;
    return above + 1;
}

static void card_stats(app_t *app, rank_t const *rank, float x)
{
    rank_t score = *rank;
    char line[200];
    int percent = 0;
    int place = 0;

    elo_score(app->lib, &app->arena, &score);
    if (score.battles > 0)
        percent = score.wins * 100 / score.battles;
    place = card_place(app->battle, score.rating);
    snprintf(line, sizeof(line), "%d%s / %d   -   Elo %.0f en %s   -   "
        "%d battle%s   -   %d %%", place, place == 1 ? "er" : "e",
        app->battle->pool.nb, score.rating,
        category_name(app->lib, app->arena.category), score.battles,
        score.battles > 1 ? "s" : "", percent);
    widget_fit(app, line, (float [4]){x, BATTLE_CARD_Y + 326, 22, 700},
        &gray);
}

/*
** artists of a song, or listening time of an artist
*/
static void card_detail(app_t *app, rank_t const *rank, float x)
{
    char line[64];
    char time[16];
    long ms = 0;

    if (rank->song) {
        widget_text(app, rank->song->artists ? rank->song->artists
            : "Artiste inconnu", (float [3]){x, BATTLE_CARD_Y + 288, 24},
            &gray);
        return;
    }
    ms = artist_listen_ms(app->lib, rank->artist->id);
    format_time(time, sizeof(time), ms);
    snprintf(line, sizeof(line), "%s d'écoute", time);
    widget_text(app, line, (float [3]){x, BATTLE_CARD_Y + 288, 24}, &gray);
}

/*
** the whole card is a button: a click on it is a vote (but not on its
** likes, tested first; the listening is under it); the big image is
** centered at its top (round for an artist)
*/
static int card(app_t *app, rank_t const *rank, float x)
{
    float picture[4] = {x + 270, BATTLE_CARD_Y + 16, 220, 220};
    float name[4] = {x + 30, BATTLE_CARD_Y + 246, 32, 700};
    int clicked = 0;

    if (app->wg->mode == WG_CLICK && (battle_likes(app, rank, x)
            || battle_listen(app, rank, x)))
        return 0;
    clicked = widget_button(app,
        (float [4]){x, BATTLE_CARD_Y, 760, BATTLE_CARD_H}, "");
    widget_image(app, image_get(app, rank, 0), picture, rank->artist != NULL);
    widget_fit(app, rank_name(rank), name, &sfWhite);
    card_detail(app, rank, x + 30);
    card_stats(app, rank, x + 30);
    if (app->wg->mode == WG_DRAW) {
        battle_likes(app, rank, x);
        battle_listen(app, rank, x);
    }
    return clicked;
}

static void cards(app_t *app, battle_t *battle)
{
    float middle = BATTLE_CARD_Y + BATTLE_CARD_H / 2 - 30;

    widget_text(app, "VS", (float [3]){930, middle, 48}, &sfWhite);
    if (card(app, &battle->pair[0], 130)) {
        battle_vote(app, 0);
        return;
    }
    if (card(app, &battle->pair[1], 1030)) {
        battle_vote(app, 1);
        return;
    }
    if (battle->focus >= 0)
        battle_frame(app, battle->focus == 0 ? 130 : 1030);
}

/*
** the category in play, centered under the cards: its name, then its
** description (useful when it was drawn by "Catégorie aléatoire"); also
** under the cards of a match of a tournament
*/
void battle_category(app_t *app, int category)
{
    char const *name = category_name(app->lib, category);
    char const *desc = category < CAT_TOTAL
        ? app->lib->cats[category].desc : "Somme des catégories cochées.";
    float y = BATTLE_LISTEN_Y + 52;
    float width = widget_text_width(app, name, 30);

    widget_text(app, name, (float [3]){960 - width / 2, y, 30}, &sfWhite);
    width = widget_text_width(app, desc, 22);
    if (width > 1650)
        width = 1650;
    widget_fit(app, desc, (float [4]){960 - width / 2, y + 40, 22, 1650},
        &gray);
}

static void bottom(app_t *app, battle_t *battle)
{
    float y = 840 + app->extra_h;
    float skip[4] = {1530, y, 260, 56};
    float match[4] = {1090, y, 420, 56};
    float history[4] = {130, y, 260, 56};
    int *on = &app->lib->settings.battle_match;

    if (widget_back(app))
        scene_back(app);
    if (battle->has_pair && app->arena.kind == KIND_SONG)
        widget_text(app, "Clic droit : page de la musique",
            (float [3]){410, y + 16, 22}, &gray);
    if (widget_icon_button(app, history, ICON_CLOCK, "Historique")) {
        battle_open_history(app);
        return;
    }
    widget_help(app, match, "Équilibrées : peu de battles, Elo proche");
    if (widget_button(app, match, *on ? "Rencontres : équilibrées"
            : "Rencontres : au hasard")) {
        *on = !*on;
        db_save_settings(app->lib);
        battle_next(app);
        return;
    }
    if (app->arena.kind == KIND_SONG)
        volume_bar(app, (float [4]){760, y, 320, 56});
    if (battle->has_pair && widget_icon_button(app, skip, ICON_SKIP,
            "Passer"))
        battle_next(app);
}

/*
** the list of the categories is above the screen: it takes the clicks
** first and is drawn last
*/
void battle_view(app_t *app)
{
    battle_t *battle = app->battle;
    int *category = &app->arena.category;
    int chosen = 0;

    if (app->wg->mode == WG_CLICK)
        chosen = category_overlay(app, category, 0);
    if (chosen == 1) {
        app->lib->settings.battle_random = 0;
        db_save_settings(app->lib);
    }
    if (chosen == 1 || chosen == 3) {
        battle_next(app);
        return;
    }
    widget_text(app, "Battle", (float [3]){130, 115, 40}, &sfWhite);
    if (board_bar(app, &app->arena, NULL))
        battle_reload(app);
    if (category_bar(app, &app->arena.category, 1))
        battle_next(app);
    if (battle->has_pair) {
        battle_category(app, app->arena.category);
        cards(app, battle);
    } else
        widget_text(app, app->arena.kind == KIND_SONG ? "Pas assez de "
            "musiques pour une battle." : "Pas assez d'artistes pour une "
            "battle.",
            (float [3]){130, CONTENT_Y, 30}, &sfWhite);
    bottom(app, battle);
    if (app->wg->mode == WG_DRAW)
        category_overlay(app, category, 0);
}
