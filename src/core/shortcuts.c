/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** keyboard shortcuts, each one changed in the settings (settings.tsv):
** those of the player work on every screen where nothing is typed (keys
** of YouTube Music by default); the action key, Delete and the simulation
** only in the tournaments. The key of the simulation may be one of the
** player too (S): on the page of a tournament, it only simulates
*/

#include "mp3player.h"

static const shortcut_t table[NB_SHORTCUTS] = {
    {"key_play", "Lecture / pause", sfKeySpace, 1},
    {"key_next", "Titre suivant", sfKeyJ, 1},
    {"key_previous", "Titre précédent", sfKeyK, 1},
    {"key_back", "Reculer de 10 s", sfKeyH, 1},
    {"key_forward", "Avancer de 10 s", sfKeyL, 1},
    {"key_start", "Revenir au début", sfKeyNum0, 1},
    {"key_volume_up", "Monter le volume", sfKeyEqual, 1},
    {"key_volume_down", "Baisser le volume", sfKeyHyphen, 1},
    {"key_mute", "Muet", sfKeyM, 1},
    {"key_shuffle", "Lecture aléatoire", sfKeyS, 1},
    {"key_repeat", "Boucle", sfKeyR, 1},
    {"key_now", "En écoute", sfKeyQ, 1},
    {"action_key", "Tournois : choisir un match", sfKeyTab, 0},
    {"key_delete", "Bracket libre : retirer", sfKeyDelete, 0},
    {"key_simulate", "Tournois : simuler", sfKeyS, 0}
};

shortcut_t const *shortcut_get(int index)
{
    if (index < 0 || index >= NB_SHORTCUTS)
        return NULL;
    return &table[index];
}

/*
** the shortcut of the key code (the one of the player if it has two), -1
** if none
*/
int shortcut_of(app_t *app, int code)
{
    for (int i = 0; i < NB_SHORTCUTS; i++)
        if (app->lib->settings.keys[i] == code)
            return i;
    return -1;
}

/*
** another shortcut that keeps the key code from being given to this one,
** -1 if none
*/
int shortcut_taken(app_t *app, int index, int code)
{
    for (int i = 0; i < NB_SHORTCUTS; i++) {
        if (i == index || app->lib->settings.keys[i] != code)
            continue;
        if ((index == SC_SIMULATE && table[i].global)
            || (i == SC_SIMULATE && table[index].global))
            continue;
        return i;
    }
    return -1;
}

/*
** "En écoute" is not opened over a screen whose work would be lost when
** it is left (a bracket or a format being edited, the duplicates being
** read); the pair of a battle is kept
*/
static void open_now(app_t *app)
{
    tour_mode_t mode = app->tourscene ? app->tourscene->mode : TOUR_LIST;

    if (app->scene == NOW_PLAYING) {
        scene_back(app);
        return;
    }
    if (app->scene == DUPLICATES || (app->scene == TOURNAMENT
        && mode != TOUR_LIST && mode != TOUR_BRACKET && mode != TOUR_MATCH
        && mode != TOUR_VRS))
        return;
    if (app->scene == BATTLE)
        battle_keep_pair(app);
    scene_open(app, NOW_PLAYING);
}

static void player_shortcut(app_t *app, int shortcut)
{
    if (shortcut == SC_PLAY)
        player_toggle(app);
    if (shortcut == SC_NEXT || shortcut == SC_PREVIOUS)
        player_skip(app, shortcut == SC_NEXT ? 1 : -1);
    if (shortcut == SC_BACK || shortcut == SC_FORWARD)
        player_seek(app, shortcut == SC_FORWARD ? SEEK_MS : -SEEK_MS);
    if (shortcut == SC_START && app->player->music)
        sfMusic_setPlayingOffset(app->player->music, sfMilliseconds(0));
    if (shortcut == SC_VOLUME_UP || shortcut == SC_VOLUME_DOWN)
        player_volume_step(app, shortcut == SC_VOLUME_UP ? VOLUME_STEP
            : -VOLUME_STEP);
    if (shortcut == SC_MUTE)
        player_mute_toggle(app);
    if (shortcut == SC_SHUFFLE)
        player_shuffle_toggle(app);
    if (shortcut == SC_REPEAT)
        player_repeat_next(app);
    if (shortcut == SC_NOW)
        open_now(app);
}

/*
** a key pressed where nothing is typed
*/
void shortcut_run(app_t *app, int code)
{
    int shortcut = shortcut_of(app, code);

    if (app->scene == TOURNAMENT && app->tourscene
        && app->tourscene->mode == TOUR_BRACKET
        && code == app->lib->settings.keys[SC_SIMULATE])
        return;
    if (shortcut >= 0 && table[shortcut].global)
        player_shortcut(app, shortcut);
}
