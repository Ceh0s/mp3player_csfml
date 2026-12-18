/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** audio player struct
*/

#ifndef PLAYER_H_
    #define PLAYER_H_

    #include <SFML/Audio.h>
    #include "song.h"

typedef enum end_reason_e {
    END_COMPLETE,
    END_SKIP,
    END_QUIT
} end_reason_t;

/*
** queue : the songs played one after the other, those of the playlist
** playlist_id (0 = every present song), rebuilt when the library changes,
** filter : text searched in the library when the queue was chosen
** index : position of the current song in the queue (-1 if none)
** single : 1 if the song was played alone from its page (nothing after
** it, unless repeated)
** preview / preview_song : song listened to in a battle (counts nothing)
** resume : 1 if the music was playing before the preview (goes on after)
** drag : 1 while the cursor of its bar is held (listen_bar.c), was_down :
** the left button at the last drawing (to see it being pressed);
** vol_drag / vol_was_down : the same for the volume bar (volume_bar.c);
** loud : the loudness being measured
** next / next_song / next_index : the song after the current one, opened
** and primed before the end (player_next.c: no gap between two songs);
** ending : the song that just ended, playing its last milliseconds
*/
/*
** loudness measured by ffmpeg in a child process (loudness.c): pid and
** pipe of the one running (pid 0 = none), what it wrote, the fingerprint
** measured (its hash); ffmpeg : 0 not looked for yet, 1 found, -1
** missing (for the session); rest_us : time before looking again for a
** file to measure, once all of them are
*/
typedef struct loud_job_s {
    int pid;
    int fd;
    char out[LOUD_OUT];
    int len;
    char *hash;
    int ffmpeg;
    long rest_us;
} loud_job_t;

typedef struct player_s {
    sfMusic *music;
    song_t *song;
    song_t **queue;
    int nb;
    int playlist_id;
    char filter[NAME_LEN];
    int index;
    int single;
    long session_ms;
    long carry_us;
    sfMusic *preview;
    song_t *preview_song;
    int resume;
    int drag;
    int was_down;
    int vol_drag;
    int vol_was_down;
    loud_job_t loud;
    sfMusic *next;
    song_t *next_song;
    int next_index;
    sfMusic *ending;
} player_t;

#endif
