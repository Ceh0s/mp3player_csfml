/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** main struct pointing to all the others
*/

#ifndef APP_H_
    #define APP_H_

    #include <SFML/Graphics.h>
    #include "scene.h"
    #include "song.h"
    #include "player.h"
    #include "download.h"

    /* fallback fonts for the characters missing from font.ttf */
    #define NB_FALLBACK 2

/*
** window asking before closing (quit_ask.c): its cursor
*/
typedef enum quit_ask_e {
    QUIT_NO,
    QUIT_CANCEL,
    QUIT_CLOSE
} quit_ask_t;

/*
** key read as a notch of the wheel: an arrow (PAGE_NO), Page Up / Page
** Down, Home / End (scroll_wheel)
*/
typedef enum page_key_e {
    PAGE_NO,
    PAGE_STEP,
    PAGE_END
} page_key_t;

/*
** arena : ranking, kind and category chosen in the battle and rankings
** screens, kept when going from one to the other
** sync_playlist : playlist whose address the download screen downloads
** again when it opens ("Synchroniser"), 0 if none
** dup_since : the duplicates screen only looks at the songs seen since
** then (0 = all of them)
** held / key_repeat : keys held down, and 1 if the last KeyPressed was
** the repeat of a held key (see keys.c)
** search : search field of the screen shown (search_field.c)
** battle_keep : ids of the two songs of the battle while one of them is
** edited (right click), shown again when coming back (0 = none)
** ranking_keep : the same for the rankings screen
** ranking_mean : 1 if the rankings screen shows the artists by the mean
** of their songs (elo_mean.c, only when arena.kind is KIND_ARTIST)
** catlist : list of the categories and window of their description
** library_keep : place and search of the library when it was left
** album_open : id of the album shown by the albums screen, shown again
** when coming back from a page (0 = every album); album_job : search
** of an album on YouTube Music running (album_fetch.c); album_keep :
** place of the albums screen (covers, album open)
** now_scroll / now_kept : place of the queue of "En écoute" when a page
** was opened from it (now_kept = 1 until it is taken back)
** edit_artist : artist whose page the edit scene opens on (no song)
** dl_range : duration range typed last on the download screen (seconds,
** -1 = no limit), kept until the app closes
** stats_opt / rec_opt : choices of the statistics screen and of those of
** the VRS, kept until the app closes
** tourney_open : id of the tournament whose bracket is shown, shown again
** when coming back from a page (0 = the list)
** tour_keep : the tournament screen as it was left, tour_draft : the
** tournament being created (not launched yet)
** sim_keep : choices of the window of the simulation, kept until the app
** closes
*/
struct app_s {
    sfRenderWindow *window;
    sfView *view;
    sfFloatRect view_rect;
    float extra_h;
    int relayout;
    int fullscreen;
    int toggle_fullscreen;
    quit_ask_t quit_ask;
    long quit_blink;
    sfFont *font;
    sfFont *fallback[NB_FALLBACK];
    sfText *run_text;
    sfTexture *atlas;
    sfTexture *no_cover;
    sfTexture *no_cover_dark;
    image_t *images;
    int show_images;
    sfVector2f mouse;
    char held[sfKeyCount];
    int key_repeat;
    sfClock *ticks;
    sfClock *delta;
    long delta_us;
    long save_us;
    long tick_loop;
    int scroll_held;
    /* left button held, as the events say (loop.c) */
    int left_down;
    int arrow_key;
    page_key_t page_key;
    scene_id_t scene;
    scene_id_t next_scene;
    scene_id_t path[NB_SCENES];
    int path_len;
    home_t *home;
    libscene_t *libscene;
    edit_t *edit;
    battle_t *battle;
    ranking_t *ranking;
    pledit_t *pledit;
    boards_t *boards;
    dlscene_t *dlscene;
    dupscene_t *dupscene;
    setscene_t *settings;
    nowscene_t *now;
    albumscene_t *albums;
    statscene_t *stats;
    tourscene_t *tourscene;
    int tourney_open;
    sim_keep_t sim_keep;
    tour_keep_t tour_keep;
    tour_draft_t tour_draft;
    song_t *edit_song;
    int battle_keep[2];
    ranking_keep_t ranking_keep;
    int ranking_mean;
    catlist_t catlist;
    picker_t picker;
    focus_t focus;
    artist_t *edit_artist;
    int dl_range[2];
    playlist_t *edit_playlist;
    int sync_playlist;
    long dup_since;
    int library_tab;
    library_keep_t library_keep;
    int album_open;
    album_keep_t album_keep;
    album_job_t album_job;
    float now_scroll;
    int now_kept;
    arena_t arena;
    search_t search;
    stats_opt_t stats_opt;
    rec_opt_t rec_opt;
    widgets_t *wg;
    library_t *lib;
    player_t *player;
    download_t download;
};

#endif
