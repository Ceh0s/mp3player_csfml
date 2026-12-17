/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** final standings of a tournament (tournament_final.c), as on the pages
** of the competitions: the players at the same place in one block (its
** place and its prize money written once, in the middle), blocks on
** alternate backgrounds, the first three with a badge, a bar on the left
** and a tinted background (place and prize kept in the middle of the
** part of a long block in sight); for each player: image, name, phase where it
** stopped, VRS points now (vrs.c, built when the tab is opened); the
** prize money once the place is known and paid (tournament_prize.c);
** "provisoire" while it goes on; the prize pool of the tournament above
*/

#include "mp3player.h"

static const sfColor gray = {180, 180, 180, 255};
/* badge and bar of the first three, then their tinted backgrounds */
static const sfColor medals[3] = {
    {176, 140, 0, 255},
    {96, 125, 139, 255},
    {125, 100, 55, 255}
};
static const sfColor medal_bg[3] = {
    {52, 48, 26, 255},
    {38, 44, 48, 255},
    {42, 38, 30, 255}
};
static const sfColor block_bg[2] = {
    {30, 30, 30, 255},
    {24, 24, 24, 255}
};

    #define ROW_H 64
    #define BLOCK_PAD 6
    #define BLOCK_X 240
    #define BLOCK_W 1530

static void header(app_t *app)
{
    tourscene_t const *scene = app->tourscene;
    char money[32];
    char text[64];

    money_text(tournament_prize_pool(scene->tour), money, sizeof(money));
    snprintf(text, sizeof(text), "Dotation : %s", money);
    widget_text(app, text, (float [3]){800, 268, 22}, &sfWhite);
    if (!scene->finished)
        widget_text(app, "Classement provisoire",
            (float [3]){496, 268, 22}, &gray);
    widget_text(app, "Place", (float [3]){270, 270, 20}, &gray);
    widget_text(app, "Phase", (float [3]){1160, 270, 20}, &gray);
    widget_text(app, "Récompense", (float [3]){1400, 270, 20}, &gray);
    widget_text(app, "Points VRS actuels", (float [3]){1600, 270, 20}, &gray);
}

/*
** number of players from final[i] at the same known place (1 for a place
** not known yet)
*/
static int block_size(tourscene_t const *scene, int i)
{
    tfinal_t const *f = &scene->final[i];
    int nb = 1;

    if (f->place <= 0)
        return 1;
    while (i + nb < scene->tour->nb_players
        && scene->final[i + nb].place == f->place
        && scene->final[i + nb].last == f->last)
        nb++;
    return nb;
}

static float block_h(int nb)
{
    return nb * ROW_H + 2 * BLOCK_PAD;
}

/*
** 0, 1 or 2 for the first three (a place not shared), else -1
*/
static int medal_of(tfinal_t const *f)
{
    if (f->place >= 1 && f->place <= 3 && f->last == f->place)
        return f->place - 1;
    return -1;
}

/*
** one player of a block: image, name, phase, VRS
*/
static void player(app_t *app, tfinal_t const *f, float y)
{
    tourscene_t *scene = app->tourscene;
    rank_t const *rank = &scene->ranks[f->seed];
    char text[32];

    if (mouse_in_rect(app, (float [4]){BLOCK_X, y, BLOCK_W, ROW_H})
        && (rank->song || rank->artist))
        scene->hover = *rank;
    tour_find_fill(app, rank, (float [4]){400, y, BLOCK_W + BLOCK_X - 400,
        ROW_H});
    tour_find_frame(app, f - scene->final, (float [4]){400, y,
        BLOCK_W + BLOCK_X - 400, ROW_H});
    if (rank->song || rank->artist) {
        widget_image(app, image_get(app, rank, 1), (float [4]){420, y + 4,
            56, 56}, rank->artist != NULL);
        widget_rank(app, rank, (float [4]){496, y + 6, 640, 52}, &sfWhite);
    }
    if (f->phase < 0)
        snprintf(text, sizeof(text), "Qualifié d'office");
    else
        snprintf(text, sizeof(text), "Phase %d", f->phase + 1);
    widget_fit(app, text, (float [4]){1160, y + 18, 22, 220}, &gray);
    vrs_points_text(scene->vrs, scene->nb_vrs, subject_resolve(app->lib,
        scene->tour->kind, f->id), text, sizeof(text));
    widget_text(app, text, (float [3]){1600, y + 18, 22}, &sfWhite);
}

/*
** the place in the middle of the block: in a badge for the first three
*/
static void place_cell(app_t *app, tfinal_t const *f, float middle)
{
    int medal = medal_of(f);
    tplace_t place = {0};
    char text[32];
    float width = 0;

    place.place = f->place;
    place.last = f->last;
    place_text(&place, text);
    width = widget_text_width(app, text, 22);
    if (medal >= 0) {
        widget_rect(app, (float [4]){270, middle - 22, 44, 44},
            &medals[medal]);
        widget_text(app, text, (float [3]){292 - width / 2, middle - 14, 22},
            &sfWhite);
        return;
    }
    widget_text(app, text, (float [3]){292 - width / 2, middle - 14, 22},
        f->place > 0 ? &sfWhite : &gray);
}

/*
** middle of the part of the block seen in the list (its place and its
** prize stay in sight in a long block)
*/
static float seen_middle(scroll_t const *list, float y, float height)
{
    float top = y > list->area[1] ? y : list->area[1];
    float bottom = y + height;

    if (bottom > list->area[1] + list->area[3])
        bottom = list->area[1] + list->area[3];
    if (bottom - top < ROW_H)
        return y + height / 2;
    return (top + bottom) / 2;
}

/*
** the block of the nb players from final[i], drawn from y; even : its
** background among the two that alternate
*/
static void block(app_t *app, int i, int nb, float y, int even)
{
    tourscene_t *scene = app->tourscene;
    tfinal_t const *f = &scene->final[i];
    int medal = medal_of(f);
    float middle = seen_middle(&scene->list, y, block_h(nb));
    long prize = f->place > 0 ? tournament_prize(scene->tour, f->place,
        f->last) : 0;
    char text[32];

    widget_rect(app, (float [4]){BLOCK_X, y, BLOCK_W, block_h(nb) - 2},
        medal >= 0 ? &medal_bg[medal] : &block_bg[even]);
    if (medal >= 0)
        widget_rect(app, (float [4]){BLOCK_X, y, 6, block_h(nb) - 2},
            &medals[medal]);
    place_cell(app, f, middle);
    for (int k = 0; k < nb; k++)
        player(app, &scene->final[i + k], y + BLOCK_PAD + k * ROW_H);
    if (prize > 0)
        money_text(prize, text, sizeof(text));
    else
        snprintf(text, sizeof(text), "-");
    widget_text(app, text, (float [3]){1400, middle - 13, 22},
        prize > 0 ? &sfWhite : &gray);
}

void tour_standings_view(app_t *app)
{
    tourscene_t *scene = app->tourscene;
    int nb = scene->tour->nb_players;
    float height = 0;
    float y = 0;
    int size = 0;

    if (app->wg->mode != WG_DRAW)
        return;
    header(app);
    for (int i = 0; i < nb; i += block_size(scene, i))
        height += block_h(block_size(scene, i));
    tour_list_area(app, height);
    if (!scroll_rows_begin(app, &scene->list))
        return;
    height = 0;
    for (int i = 0, k = 0; i < nb; i += size, k++) {
        size = block_size(scene, i);
        for (int p = 0; p < size; p++)
            tour_find_add(app, &scene->ranks[scene->final[i + p].seed],
                (float [2]){height + BLOCK_PAD + p * ROW_H, ROW_H}, i + p);
        y = scroll_y(&scene->list, height);
        if (scroll_seen(&scene->list, y, block_h(size)))
            block(app, i, size, y, k % 2);
        height += block_h(size);
    }
    scroll_rows_end(app);
}
