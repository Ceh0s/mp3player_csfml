/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** no gap between two songs (songs of an album that run into each other):
** the next song is opened NEXT_OPEN_MS before the end and primed (its
** first buffers decoded, paused at its start), then started at the very
** end of the current one. Opening a file and saving the data took a few
** dozen milliseconds between the two
*/

#include "mp3player.h"

void player_next_drop(app_t *app)
{
    player_t *player = app->player;

    if (player->next)
        sfMusic_destroy(player->next);
    player->next = NULL;
    player->next_song = NULL;
    player->next_index = -1;
}

/*
** the song prepared is still the one that comes next (the queue, the
** repeat or the random order may have changed since)
*/
static int still_next(app_t *app)
{
    player_t *player = app->player;
    int index = player->next_index;

    return index >= 0 && index < player->nb
        && index == player_next_index(app, player->index)
        && player->queue[index] == player->next_song;
}

static long left_us(sfMusic *music)
{
    return sfTime_asMicroseconds(sfMusic_getDuration(music))
        - sfTime_asMicroseconds(sfMusic_getPlayingOffset(music));
}

/*
** played silent then paused at once: SFML decodes its first buffers, so
** sfMusic_play only has to start it
*/
static void prime(sfMusic *music)
{
    sfMusic_setVolume(music, 0);
    sfMusic_play(music);
    sfMusic_pause(music);
    sfMusic_setPlayingOffset(music, sfMilliseconds(0));
}

/*
** a file that cannot be opened keeps next_song without next: the normal
** way (player_update) takes it at the end
*/
void player_next_prepare(app_t *app)
{
    player_t *player = app->player;
    int index = 0;

    if (player->next_song && !still_next(app))
        player_next_drop(app);
    if (player->next_song || !player->music || player->preview
        || sfMusic_getStatus(player->music) != sfPlaying
        || left_us(player->music) > NEXT_OPEN_MS * 1000L)
        return;
    index = player_next_index(app, player->index);
    if (index < 0 || index >= player->nb)
        return;
    player->next_song = player->queue[index];
    player->next_index = index;
    player->next = sfMusic_createFromFile(player->next_song->path);
    if (!player->next)
        return;
    prime(player->next);
    player_volume_apply(app);
}

/*
** the playing offset only moves once per period of the sound card (about
** 10 ms): it is read just after it moved, so it is exact
*/
static void wait_edge(sfMusic *music)
{
    long first = sfTime_asMicroseconds(sfMusic_getPlayingOffset(music));

    for (int i = 0; i < NEXT_EDGE_MS; i++) {
        if (sfMusic_getStatus(music) != sfPlaying
            || sfTime_asMicroseconds(sfMusic_getPlayingOffset(music)) != first)
            return;
        sfSleep(sfMilliseconds(1));
    }
}

/*
** the next song becomes the current one; the one that ended plays its
** last milliseconds (ending), then its listening is logged and the data
** saved, after the next one started
*/
static void hand_over(app_t *app)
{
    player_t *player = app->player;
    song_t *old = player->song;
    long ms = player->session_ms;

    if (player->ending)
        sfMusic_destroy(player->ending);
    player->ending = player->music;
    player->music = player->next;
    player_set_current(player, player->next_song, player->next_index);
    player->song->play_count++;
    player->song->duration_ms = sfTime_asMilliseconds(
        sfMusic_getDuration(player->music));
    player->next = NULL;
    player->next_song = NULL;
    player->next_index = -1;
    listen_log(old, ms, END_COMPLETE);
    db_save_all(app->lib);
}

/*
** returns 1 if the next song was started; the loop waits for the end of
** the current one (NEXT_JUNCTION_MS at most, once a song)
*/
int player_next_junction(app_t *app)
{
    player_t *player = app->player;
    long left = 0;

    if (!player->next || left_us(player->music) > NEXT_JUNCTION_MS * 1000L)
        return 0;
    if (!still_next(app)) {
        player_next_drop(app);
        return 0;
    }
    wait_edge(player->music);
    left = left_us(player->music);
    if (left > 0)
        sfSleep(sfMicroseconds(left));
    sfMusic_play(player->next);
    hand_over(app);
    return 1;
}
