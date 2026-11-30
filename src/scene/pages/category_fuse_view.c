/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** the window of a category gives its battles to another one: chosen with
** "<" ">" in the order shown, copied (the source keeps them) or moved
** ("Vider la source"), the source removed or not ("Supprimer la source",
** which empties it: its battles left in the logs would come back with a
** category of the same name); three clicks on the button
*/

#include "mp3player.h"

static const sfColor gray = {190, 190, 190, 255};

/*
** the battle category shown at the place after (step 1) or before (step
** -1) the one of dest, never the source
*/
static int next_dest(library_t const *lib, int src, int dest, int step)
{
    int pos = 0;

    while (pos < lib->nb_cats && stat_at(lib, pos) != dest)
        pos++;
    for (int i = 0; i < lib->nb_cats; i++) {
        pos = (pos + step + lib->nb_cats) % lib->nb_cats;
        if (stat_at(lib, pos) != src)
            return stat_at(lib, pos);
    }
    return dest;
}

void catfuse_open(app_t *app)
{
    catlist_t *list = &app->catlist;
    int src = list->edit - 1;

    list->merge = 1;
    list->dest = next_dest(app->lib, src, src, 1);
    list->move = 0;
    list->drop = 0;
    list->confirm = 0;
}

/*
** a screen on the source goes to the destination if the source is
** removed, the others follow the indices that moved back
*/
static int follow(int category, int src, int dest)
{
    if (category == src)
        return dest > src ? dest - 1 : dest;
    return category_after_remove(category, src);
}

/*
** returns 3 (the screens read their Elo again)
*/
static int merge(app_t *app)
{
    catlist_t *list = &app->catlist;
    int src = list->edit - 1;
    int *elo = &app->stats_opt.elo;

    category_merge_battles(app->lib, src, list->dest, list->move);
    if (list->drop && category_remove(app->lib, src) == 0) {
        app->arena.category = follow(app->arena.category, src, list->dest);
        if (*elo > 0)
            *elo = follow(*elo - 1, src, list->dest) + 1;
    }
    list->merge = 0;
    list->edit = 0;
    return 3;
}

static void dest_picker(app_t *app)
{
    catlist_t *list = &app->catlist;
    int src = list->edit - 1;

    widget_text(app, "Vers", (float [3]){590, 384, 20}, &gray);
    if (widget_button(app, (float [4]){660, 372, 52, 52}, "<")) {
        list->dest = next_dest(app->lib, src, list->dest, -1);
        list->confirm = 0;
    }
    if (widget_button(app, (float [4]){720, 372, 52, 52}, ">")) {
        list->dest = next_dest(app->lib, src, list->dest, 1);
        list->confirm = 0;
    }
    widget_fit(app, category_name(app->lib, list->dest),
        (float [4]){790, 378, 30, 540}, &sfWhite);
}

/*
** removing the source empties it
*/
static void toggles(app_t *app)
{
    catlist_t *list = &app->catlist;

    if (widget_button(app, (float [4]){590, 446, 380, 52}, list->move
            || list->drop ? "Vider la source : oui"
            : "Vider la source : non") && !list->drop) {
        list->move = !list->move;
        list->confirm = 0;
    }
    if (widget_button(app, (float [4]){590, 506, 380, 52}, list->drop
            ? "Supprimer la source : oui" : "Supprimer la source : non")) {
        list->drop = !list->drop;
        list->move = list->move || list->drop;
        list->confirm = 0;
    }
}

/*
** returns 3 once merged
*/
int catfuse_view(app_t *app)
{
    catlist_t *list = &app->catlist;
    char title[CAT_NAME_LEN + 32];
    char const *labels[3] = {"Fusionner", "Confirmer la fusion",
        "Confirmer encore"};

    snprintf(title, sizeof(title), "Fusionner « %s »",
        category_name(app->lib, list->edit - 1));
    widget_fit(app, title, (float [4]){590, 312, 32, 740}, &sfWhite);
    dest_picker(app);
    toggles(app);
    if (!widget_icon_button(app, (float [4]){590, 580, 380, 56}, ICON_CHECK,
            labels[list->confirm]))
        return 0;
    if (list->confirm < 2) {
        list->confirm++;
        return 0;
    }
    return merge(app);
}
