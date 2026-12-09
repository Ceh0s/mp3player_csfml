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
** preview / preview_song : song listened to in a battle (counts nothing)
** resume : 1 if the music was playing before the preview (goes on after)
** drag : 1 while the cursor of its bar is held (listen_bar.c), was_down :
** the left button at the last drawing (to see it being pressed);
** vol_drag / vol_was_down : the same for the volume bar (volume_bar.c)
*/
typedef struct player_s {
    sfMusic *music;
    song_t *song;
    song_t **queue;
    int nb;
    int playlist_id;
    char filter[NAME_LEN];
    int index;
    long session_ms;
    long carry_us;
    sfMusic *preview;
    song_t *preview_song;
    int resume;
    int drag;
    int was_down;
    int vol_drag;
    int vol_was_down;
} player_t;

#endif
