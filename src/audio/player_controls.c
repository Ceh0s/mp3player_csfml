/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** buttons of the player bar besides play / pause / skip: go back or
** forward by SEEK_MS, stop (back to the start, paused), and the volume
** of the player and of the battle previews (kept in settings.tsv)
*/

#include <math.h>
#include "mp3player.h"

/*
** delta : milliseconds to move (negative to go back), kept in the song
*/
void player_seek(app_t *app, long delta)
{
    sfMusic *music = app->player->music;
    long now = 0;
    long total = 0;

    if (!music)
        return;
    now = sfTime_asMilliseconds(sfMusic_getPlayingOffset(music)) + delta;
    total = sfTime_asMilliseconds(sfMusic_getDuration(music));
    if (now < 0)
        now = 0;
    if (now > total - 500)
        now = total - 500;
    sfMusic_setPlayingOffset(music, sfMilliseconds(now));
}

/*
** the song stays the current one (its listening goes on counting when
** it plays again)
*/
void player_halt(app_t *app)
{
    sfMusic *music = app->player->music;

    if (!music)
        return;
    sfMusic_pause(music);
    sfMusic_setPlayingOffset(music, sfMilliseconds(0));
}

/*
** the volume of SFML (0 to 100) for a value of the settings: a scale in
** decibels, as the ear hears it (each step of the bar sounds the same):
** VOLUME_DB_RANGE dB below the file at 1, no sound at 0
*/
float player_volume_level(int volume)
{
    if (volume <= 0)
        return 0;
    return 100 * powf(10, (volume - 100) * VOLUME_DB_RANGE / 100.0f / 20);
}

/*
** the value of the scale in decibels that sounds as a linear volume
** (that of the settings before it), 0 to 100
*/
int player_volume_from_linear(int linear)
{
    float db = 0;
    int volume = 0;

    if (linear <= 0)
        return 0;
    if (linear >= 100)
        return 100;
    db = 20 * log10f(linear / 100.0f);
    volume = lroundf(100 + db * 100 / VOLUME_DB_RANGE);
    return volume < 1 ? 1 : volume;
}

/*
** the volume of the settings is given to the musics that are open, each
** one lower if its file is loud (loudness.c)
*/
void player_volume_apply(app_t *app)
{
    settings_t const *set = &app->lib->settings;
    player_t *player = app->player;
    float volume = set->mute ? 0 : player_volume_level(set->volume);

    if (player->music)
        sfMusic_setVolume(player->music, volume
            * loudness_gain(app->lib, player->song));
    if (player->next)
        sfMusic_setVolume(player->next, volume
            * loudness_gain(app->lib, player->next_song));
    if (player->preview)
        sfMusic_setVolume(player->preview, volume
            * loudness_gain(app->lib, player->preview_song));
}

/*
** step : VOLUME_STEP or -VOLUME_STEP; a change of volume ends the mute
*/
void player_volume_step(app_t *app, int step)
{
    settings_t *set = &app->lib->settings;

    set->volume += step;
    if (set->volume > 100)
        set->volume = 100;
    if (set->volume < 0)
        set->volume = 0;
    set->mute = 0;
    player_volume_apply(app);
    db_save_settings(app->lib);
}

void player_mute_toggle(app_t *app)
{
    app->lib->settings.mute = !app->lib->settings.mute;
    player_volume_apply(app);
    db_save_settings(app->lib);
}
