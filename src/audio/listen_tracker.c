/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** counts the real time spent listening (pauses excluded)
** and logs every listening session in data/listens.log
*/

#include "mp3player.h"

void listen_log(song_t const *song, long ms, end_reason_t reason)
{
    char const *names[3] = {"complete", "skip", "quit"};
    char line[128];

    snprintf(line, sizeof(line), "%d\t%ld\t%s", song->id, ms,
        names[reason]);
    log_line(LISTENS_LOG, LISTENS_COLUMNS, line);
}

static void count_time(app_t *app, song_t *song)
{
    player_t *player = app->player;
    long ms = 0;

    player->carry_us += app->delta_us;
    ms = player->carry_us / 1000;
    player->carry_us %= 1000;
    player->session_ms += ms;
    song->listen_ms += ms;
}

/*
** the song after index that can be known before the end, without
** changing the queue: the same one (REPEAT_ONE), the next one, the first
** one after the last (REPEAT_QUEUE); -1 for none, or when another random
** order is to be drawn
*/
int player_next_index(app_t *app, int index)
{
    player_t *player = app->player;
    settings_t const *settings = &app->lib->settings;

    if (settings->repeat == REPEAT_ONE)
        return index;
    if (player->single && settings->repeat == REPEAT_OFF)
        return -1;
    if (index + 1 < player->nb)
        return index + 1;
    if (settings->shuffle)
        return -1;
    return settings->repeat == REPEAT_QUEUE ? 0 : -1;
}

/*
** the song after index once one ended: player_next_index, else another
** order drawn after it if random (repeated or not), or nb (none: the end
** of the queue, or of a song played alone from its page)
*/
static int next_song(app_t *app, int index)
{
    player_t *player = app->player;
    settings_t const *settings = &app->lib->settings;
    int next = player_next_index(app, index);

    if (next >= 0)
        return next;
    if (player->single && settings->repeat == REPEAT_OFF)
        return player->nb;
    if (settings->shuffle && (player->nb > 1
            || settings->repeat == REPEAT_QUEUE))
        return queue_draw_again(player, index);
    return player->nb;
}

/*
** A music that stops on its own reached its end: the next one starts.
** The next one is opened before (player_next.c) and started at the very
** end, with no gap; this path stays for the other cases (random order
** drawn again, paused just before the end...)
*/
void player_update(app_t *app)
{
    player_t *player = app->player;
    sfSoundStatus status = sfStopped;
    int index = player->index;

    preview_update(app);
    if (player->ending && sfMusic_getStatus(player->ending) == sfStopped) {
        sfMusic_destroy(player->ending);
        player->ending = NULL;
    }
    if (!player->music)
        return;
    status = sfMusic_getStatus(player->music);
    if (status == sfPlaying)
        count_time(app, player->song);
    player_next_prepare(app);
    if (status == sfPlaying && player_next_junction(app))
        return;
    if (status != sfStopped)
        return;
    player_stop(app, END_COMPLETE);
    index = next_song(app, index);
    if (index < player->nb)
        player_play(app, index);
}
