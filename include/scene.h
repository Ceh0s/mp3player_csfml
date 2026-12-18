/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** scenes (screens) of the application
*/

#ifndef SCENE_H_
    #define SCENE_H_

    #include <SFML/Graphics.h>
    #include "ui.h"
    #include "song.h"
    #include "download.h"

    #define EDIT_ARTISTS 6
    #define EDIT_TRAIL 8
    #define EDIT_SUGGEST 5
    #define EDIT_RESULTS 10
    #define EDIT_WARNINGS 4
    #define BOARD_RESULTS 6

typedef struct app_s app_t;

typedef enum scene_id_e {
    HOME,
    LIBRARY,
    EDIT,
    BATTLE,
    RANKING,
    PLAYLIST,
    BOARDS,
    DOWNLOAD,
    DUPLICATES,
    SETTINGS,
    STATS,
    TOURNAMENT,
    NOW_PLAYING,
    ALBUMS,
    NB_SCENES
} scene_id_t;

typedef struct scene_s {
    scene_id_t id;
    int (*init)(app_t *app);
    void (*event)(app_t *app, sfEvent *event);
    void (*update)(app_t *app);
    void (*draw)(app_t *app);
    void (*layout)(app_t *app);
    void (*destroy)(app_t *app);
} scene_t;

/*
** search field shared by the screens with a long list (one at a time,
** emptied when the screen changes): text typed, focus : 1 while it
** receives the keys, shown : 1 if the screen drew it at the last frame,
** rect : where, changed : 1 after a change (cleared by the screen);
** find : 1 if the field drawn finds the next result with Enter (it keeps
** the keys), step : +1 (Enter) or -1 (Shift + Enter) not read yet
*/
typedef struct search_s {
    char text[NAME_LEN];
    int focus;
    int shown;
    float rect[4];
    int changed;
    int find;
    int step;
} search_t;

/*
** wait_key : 1 + the shortcut clicked, until a key is pressed (0 =
** none); taken : the shortcut that has the key refused (-1 = none)
*/
typedef struct setscene_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    sfRectangleShape *panel;
    int wait_key;
    int taken;
} setscene_t;

/*
** "En écoute": its background, the bar at the bottom, the scroll of the
** queue; jumped : 1 once the song playing was shown in it;
** hover : the song under the mouse
*/
typedef struct nowscene_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    sfRectangleShape *bar;
    scroll_t list;
    int jumped;
    rank_t hover;
} nowscene_t;

/*
** "Albums" (from the library): the albums found in the tags (albums.c)
** as covers, or the songs of the one open (app->album_open);
** list : scroll of the covers or of the songs, view / nb_view : the
** songs of the album open, hover : the song under the mouse
*/
    #define ALBUM_X 130
    #define ALBUM_TOP 120
    #define ALBUM_COLS 6
    #define ALBUM_CARD_W 280
    #define ALBUM_CARD_H 330
    #define ALBUM_LIST_X 640
    #define ALBUM_ROW 64

/*
** a line of an open album: a song, its track on YouTube Music if known;
** song NULL = a track missing from the library (album_page.c)
*/
typedef struct album_row_s {
    song_t *song;
    album_track_t const *track;
} album_row_t;

/*
** view : songs of the album open, rows : its lines (tracks in their
** order, missing ones included, then the songs not on its page); pick :
** the track whose song is chosen (its line, -1 = none, album_pick.c),
** cands / nb_cands : the present songs proposed for it, pick_list : their
** scroll
*/
typedef struct albumscene_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    scroll_t list;
    song_t **view;
    int nb_view;
    album_row_t *rows;
    int nb_rows;
    rank_t hover;
    int pick;
    song_t **cands;
    int nb_cands;
    scroll_t pick_list;
} albumscene_t;

typedef struct home_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    ui_t *ui;
} home_t;

/*
** selection mode of the library: ids : the songs checked (resolved
** ids), nb of them, last : row clicked last (for Shift + click, -1 if
** none); open : 1 while the actions window is over the list
** playlist : playlist chosen for "Ajouter" / "Retirer", text : what is
** inserted in the titles, where : SEL_START / SEL_END / SEL_AFTER (after
** the number of characters typed in after), image : path of an image
** for all, focus : field receiving the keys (SEL_FOCUS_...), confirm :
** SEL_EXCLUDE or SEL_DELETE once clicked (a second click confirms),
** msg : result of the last action
*/
    #define SEL_START 0
    #define SEL_END 1
    #define SEL_AFTER 2
    #define SEL_FOCUS_NONE 0
    #define SEL_FOCUS_TEXT 1
    #define SEL_FOCUS_AFTER 2
    #define SEL_FOCUS_IMAGE 3
    #define SEL_EXCLUDE 1
    #define SEL_DELETE 2

typedef struct selection_s {
    int *ids;
    int nb;
    int last;
    int open;
    int playlist;
    char text[NAME_LEN];
    int where;
    char after[8];
    char image[NAME_LEN];
    int focus;
    int confirm;
    char msg[96];
} selection_t;

/*
** playlist_id : tab shown (0 = "Tous les titres"), view / nb_view : its
** present songs (rows drawn with widget_song)
** shown : song written in the bottom bar (has_shown = 0 before the 1st)
** drag_row : row held by the mouse in the custom order (-1 if none),
** press : where it was pressed, dragging : 1 once the mouse moved
** list : its scroll in pixels and its slider (scroll.c, library_scroll.c);
** height : pixels of the list on the screen
** selecting : 1 in the selection mode (a click checks a song), sel : it
** sort_open : 1 while the list of the sort criteria is open
*/
typedef struct libscene_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    ui_t *ui;
    sfRectangleShape *panel;
    sfRectangleShape *bar;
    sfRectangleShape *progress_bg;
    sfRectangleShape *progress;
    int playlist_id;
    song_t **view;
    int nb_view;
    int nb_total;
    sfText *now_title;
    sfText *now_artist;
    sfText *time;
    sfText *hint;
    scroll_t list;
    int height;
    song_t *shown;
    int has_shown;
    int drag_row;
    sfVector2f press;
    int dragging;
    int selecting;
    selection_t sel;
    int sort_open;
} libscene_t;

/*
** what the library shows again when coming back from another screen, if
** its tab (playlist_id) is the same: place in the list and search
*/
typedef struct library_keep_s {
    int playlist_id;
    float scroll;
    char search[NAME_LEN];
} library_keep_t;

/*
** stats of a song or an artist, in a window over its page (stat_panel.c):
** open : 1 while shown, choose : 1 to show every stat with its box,
** subject : whose stats (song resolved), values : of each stat (0 to 100,
** -1 = none, -2 = not for this kind), rows / nb : stats drawn at the
** last frame, in their order
*/
typedef struct statpanel_s {
    int open;
    int choose;
    rank_t subject;
    int values[NB_STATS];
    int rows[NB_STATS];
    int nb;
} statpanel_t;

typedef enum edit_mode_e {
    EDIT_MAIN,
    EDIT_SEARCH,
    EDIT_CONFIRM,
    EDIT_ARTIST,
    EDIT_TITLES,
    EDIT_NOTES
} edit_mode_t;

typedef enum edit_focus_e {
    FOCUS_TITLE,
    FOCUS_ARTIST,
    FOCUS_SEARCH,
    FOCUS_IMAGE,
    FOCUS_RENAME,
    FOCUS_FOUND,
    FOCUS_FOUND_DATE,
    FOCUS_PERIOD
} edit_focus_t;

/*
** field where the path of an image is pasted, and the result of the
** last import
*/
typedef struct image_input_s {
    char path[NAME_LEN];
    char msg[96];
    int focused;
} image_input_t;

/*
** working copy of the page "Découverte" (edit_notes.c), saved with
** "Enregistrer"; found / date : the two free fields
** rows : the stays of the song in all the playlists: old : as they were
** (old.song = 0 for a new one), from / to : dates typed, first : see
** period_t (the one of each playlist is on all its rows), removed : 1
** once "Retirer" was clicked
** playlist : the one whose stays are shown; lists / periods : scroll of
** the playlists and of its stays (scroll.c); row / side : date field receiving the
** keys (side 0 = from, 1 = to); msg : why it was not saved
*/
    #define PERIOD_ROWS 64
    #define PERIOD_DATE_LEN 11

typedef struct period_row_s {
    period_t old;
    int playlist;
    char from[PERIOD_DATE_LEN];
    char to[PERIOD_DATE_LEN];
    int removed;
} period_row_t;

typedef struct notes_edit_s {
    char found[NAME_LEN];
    char date[NAME_LEN];
    period_row_t rows[PERIOD_ROWS];
    int nb;
    int playlist;
    scroll_t lists;
    scroll_t periods;
    int row;
    int side;
    char msg[96];
} notes_edit_t;

/*
** title / artists / nb_artists : working copy, saved with "Enregistrer"
** input : "add an artist" field, suggest : existing artists matching it
** show_hidden : 1 to list the hidden suggestions too (EDIT_TITLES page)
** search / results / target : choice of the song to merge into
** artist : artist shown by the artist page, titles : scroll of its songs
** stats : window of the stats of the song or of the artist shown
** image : import of an image for the song or the artist shown
** exclude : EDIT_ASK_EXCLUDE or EDIT_ASK_DELETE once "Exclure" or
** "Supprimer du lecteur" was clicked (a second click confirms), 0 if none
** trail : the artist pages left for one of their songs (trail_len of them)
** leaving : 1 once leaving the page is asked, done after the event
*/
    #define EDIT_ASK_EXCLUDE 1
    #define EDIT_ASK_DELETE 2

/*
** a step of the way back in the edit screen (edit_trail.c): the page of
** an artist left for one of its songs; song_id : the song edited then (0
** for an artist page opened alone), its working copy (title, artists),
** artist_id and scroll of its songs
*/
typedef struct edit_trail_s {
    int song_id;
    char title[NAME_LEN];
    artist_role_t artists[EDIT_ARTISTS];
    int nb_artists;
    int artist_id;
    float scroll;
} edit_trail_t;

typedef struct edit_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    sfRectangleShape *panel;
    song_t *song;
    edit_mode_t mode;
    edit_focus_t focus;
    char title[NAME_LEN];
    artist_role_t artists[EDIT_ARTISTS];
    int nb_artists;
    char input[NAME_LEN];
    artist_t *suggest[EDIT_SUGGEST];
    int nb_suggest;
    int show_hidden;
    char search[NAME_LEN];
    song_t *results[EDIT_RESULTS];
    int nb_results;
    song_t *target;
    artist_t *artist;
    image_input_t image;
    int exclude;
    char rename[NAME_LEN];
    artist_t *renamed;
    scroll_t titles;
    statpanel_t stats;
    int stat_values[NB_STATS];
    int stat_board;
    scroll_t summary;
    notes_edit_t notes;
    edit_trail_t trail[EDIT_TRAIL];
    int trail_len;
    int leaving;
} edit_t;

/*
** pool : songs or artists of the arena (app->arena), rebuilt when the
** ranking or the kind changes; pair : the two shown, has_pair : 0 if
** the pool holds fewer than two; focus : side chosen with the arrows
** (-1 = none), voted with Enter
*/
typedef struct battle_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    sfRectangleShape *panel;
    pool_t pool;
    rank_t pair[2];
    int has_pair;
    int focus;
} battle_t;

typedef enum ranking_tab_e {
    TAB_TIERS,
    TAB_BOARD,
    TAB_TIES,
    TAB_HISTORY
} ranking_tab_t;

/*
** ranks : the songs or artists of the arena (app->arena), best first
** (rebuilt when the arena changes), nb of them; tiers : tier of each
** one; order : the same in the order chosen between ex aequo
** ("Départage" tab, drag_row : row held, -1 if none)
** reset : 1 while the reset window is open, confirm : what is typed in it
** open_tier : tier shown alone on the whole table (-1 = all of them)
** list : scroll of the tab shown (scroll.c; leaderboard, ties, history,
** tier shown alone)
** hover : song or artist under the mouse at the last drawing (both NULL
** if none), opened by a right click (ranking_open.c)
** undo_left : battles of the history that may still be undone, undo_ask :
** 1 once "Annuler" was clicked (a second click does it)
*/
typedef struct ranking_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    sfRectangleShape *panel;
    ranking_tab_t tab;
    rank_t *ranks;
    rank_t *order;
    int *tiers;
    int nb;
    scroll_t list;
    int drag_row;
    int dragging;
    sfVector2f press;
    int reset;
    char confirm[16];
    int open_tier;
    rank_t hover;
    history_t history;
    int history_dirty;
    int undo_left;
    int undo_ask;
} ranking_t;

/*
** what the rankings screen shows again when coming back from the page
** of a song or an artist (active = 1 then)
*/
/*
** list of the categories opened by the category bar (category_list.c),
** shared by the battle and ranking screens: open : 1 while it is shown,
** nb : its rows at the last drawing, total : 1 if TOTAL is one of them;
** edit : stat + 1 shown in the window of a category (category_edit.c; 0
** if none, CAT_NEW for a new one, also opened from the stats of a page),
** name / text / flaw : its working copy, field : 1 if the name gets the
** keys (else the description), confirm : 1 once "Supprimer" was clicked
** (or the number of clicks on "Fusionner"), refused : 1 if the name typed
** is empty or taken; merge : 1 while the window gives the battles of the
** category to another one (category_fuse_view.c): dest : that one, move :
** 1 to empty the source, drop : 1 to remove it
*/
typedef struct catlist_s {
    int open;
    int nb;
    int total;
    int edit;
    char name[CAT_NAME_LEN];
    char text[DESC_LEN];
    int flaw;
    int board_flaw;
    int drag;
    int field;
    int confirm;
    int refused;
    int merge;
    int dest;
    int move;
    int drop;
} catlist_t;

typedef struct ranking_keep_s {
    int active;
    int tab;
    float scroll;
    int open_tier;
} ranking_keep_t;

/*
** place of the albums screen kept until the app closes (albums_scene.c):
** grid : scrolling of the covers, page : that of the album open,
** active : 1 when a page was opened from it (taken back at its return)
*/
typedef struct album_keep_s {
    float grid;
    float page;
    int active;
} album_keep_t;

/*
** edition of a playlist (app->edit_playlist, NULL = a new one)
** found : present songs matching the search, each one can be checked
** confirm : 1 while asking before removing the playlist
** takeout : path of a Takeout file (dates of the songs), takeout_msg :
** result of its import, takeout_ask : 1 once it was refused because most
** of its videos are not in the playlist (a second click imports it)
** focus : field receiving the keys (0 name, 1 search, 2 takeout)
*/
typedef struct pledit_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    sfRectangleShape *panel;
    playlist_t *playlist;
    char name[NAME_LEN];
    char search[NAME_LEN];
    int focus;
    int confirm;
    song_t **found;
    int nb_found;
    scroll_t list;
    char takeout[NAME_LEN];
    char takeout_msg[160];
    int takeout_ask;
} pledit_t;

typedef enum boards_mode_e {
    BOARDS_LIST,
    BOARDS_EDIT,
    BOARDS_CONFIRM
} boards_mode_t;

/*
** management of the rankings: list, then edition of one (board)
** name : name being typed, applied when leaving the edition
** results : rules that can be added for what is typed in search
** members : number of songs in the ranking
** list : scroll of the rankings, or of the rules of the one edited
*/
typedef struct boards_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    sfRectangleShape *panel;
    boards_mode_t mode;
    board_t *board;
    char name[NAME_LEN];
    char search[NAME_LEN];
    int focus;
    rule_t results[BOARD_RESULTS];
    int nb_results;
    int members;
    scroll_t list;
} boards_t;

/*
** url : addresses being typed, separated by ; (the download itself is
** app->download), URLS_LEN leaves room for about 90 links
** min / max : allowed duration typed ("m:ss" or minutes, empty = no
** limit), focus : field receiving the keys (DL_FIELD_...)
** targets : local playlists chosen to receive the songs
** link / absent : options of a single playlist (dl_options_t)
** popup : list shown over the screen (DL_POPUP_...), list : scroll of its
** rows (scroll.c), nb_rows : rows of it counted at the last drawing,
** confirm : song whose files are about to be removed
** (asked a second time), 0 if none
** archived : 1 to show the archived rows of "Refusés" / "Exclus",
** clear : 1 once "Vider la liste" was clicked (asked a second time),
** forget : row + 1 of the excluded song about to be forgotten, 0 if none
*/
    #define URLS_LEN 4096
    #define DURATION_LEN 10

typedef enum dl_field_e {
    DL_FIELD_URL,
    DL_FIELD_MIN,
    DL_FIELD_MAX
} dl_field_t;

typedef enum dl_popup_e {
    DL_POPUP_NONE,
    DL_POPUP_FLAGGED,
    DL_POPUP_REFUSED,
    DL_POPUP_ABSENT,
    DL_POPUP_EXCLUDED,
    DL_POPUP_REPORT,
    DL_POPUP_UNAVAILABLE,
    DL_POPUP_SPLITS
} dl_popup_t;

typedef struct dlscene_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    sfRectangleShape *panel;
    char url[URLS_LEN];
    char min[DURATION_LEN];
    char max[DURATION_LEN];
    dl_field_t focus;
    int targets[DL_TARGETS];
    int nb_targets;
    int link;
    int absent;
    dl_popup_t popup;
    scroll_t list;
    int nb_rows;
    int confirm;
    int archived;
    int clear;
    int forget;
} dlscene_t;

/*
** possible duplicates: the groups found by dup_find (list), then the
** sound of the songs in them is read, one song per tick (todo, done:
** the window keeps being drawn); ready once every group is compared
** auto_merged : songs merged on their own (dup_merge.c)
** rows : scroll of the items (the files of identical sound, then the
** groups; scroll.c), confirm : file of identical sound about to be removed + 1
** (asked a second time), 0 if none
*/
typedef struct dupscene_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    sfRectangleShape *panel;
    dup_list_t list;
    song_t **todo;
    int nb_todo;
    int done;
    int ready;
    int auto_merged;
    scroll_t rows;
    int confirm;
} dupscene_t;

/*
** a listening session of listens.log: date (seconds), raw id of the
** song, time really listened (ms), skip : 1 if it was skipped
*/
typedef struct listen_s {
    long date;
    int song_id;
    long ms;
    int skip;
} listen_t;

/*
** a row of the statistics: a song or an artist (the sum of its songs),
** time listened, sessions, skips, and its Elo in the category chosen;
** length : duration of the song, or of the songs of the artist shown;
** songs : number of these songs (artists only)
*/
typedef struct stat_row_s {
    song_t *song;
    artist_t *artist;
    long ms;
    long length;
    int songs;
    int plays;
    int skips;
    double elo;
} stat_row_t;

/*
** choices of the statistics screen, kept during the session
** (app->stats_opt): playlist_id : 0 = every present song, artists : 1
** for the artists (sorted by length when chosen), elo : 0 = no Elo
** column, else category + 1 (TOTAL included), sort : STAT_SORT_..., ascending : 1 for the smallest first,
** from / to : dates typed (AAAA-MM-JJ, empty = no limit)
** scroll : first row shown again when coming back from a page
*/
    #define STAT_SORT_TIME 0
    #define STAT_SORT_PLAYS 1
    #define STAT_SORT_SKIPS 2
    #define STAT_SORT_ELO 3
    #define STAT_SORT_NAME 4
    #define STAT_SORT_LENGTH 5
    #define STAT_SORT_SONGS 6
    #define NB_STAT_SORTS 7
    #define STAT_DATE_LEN 11

typedef struct stats_opt_s {
    int playlist_id;
    int artists;
    int elo;
    int sort;
    int ascending;
    char from[STAT_DATE_LEN];
    char to[STAT_DATE_LEN];
    float scroll;
} stats_opt_t;

/*
** statistics screen: log : listens.log read when the screen opens (nb_log
** sessions), rows : the leaderboard (nb of them), rebuilt when a choice
** changes (dirty), list : their scroll (scroll.c), focus : 0, or the date field
** receiving the keys (1 = from, 2 = to); hover : song or artist under
** the mouse at the last drawing, opened by a right click (page_open.c)
*/
typedef struct statscene_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    sfRectangleShape *panel;
    listen_t *log;
    int nb_log;
    stat_row_t *rows;
    int nb;
    scroll_t list;
    int focus;
    int dirty;
    rank_t hover;
} statscene_t;

typedef enum tour_mode_e {
    TOUR_LIST,
    TOUR_CREATE,
    TOUR_BRACKET,
    TOUR_MATCH,
    TOUR_PHASE,
    TOUR_FORMAT,
    TOUR_VRS,
    TOUR_BEDIT
} tour_mode_t;

/*
** editor of a free bracket (TOUR_BEDIT): fmt : the format changed (the
** one of the page of the formats, of a phase of a template or of the
** phase being added), from : screen to go back to; stage : its preview
** (no player), list / x : its scroll in height and in width; sel : match
** chosen (-1 = none), side : its side waiting for a source (-1 = none),
** right : 1 while a right click is read; gen : 1 while "Partir de..."
** is shown, gen_double (0 or the defeats that put out) / gen_size /
** gen_third / gen_reset : its choices, gen_multi : the last gen_double,
** gen_ask : 1 once "Remplacer" was clicked; col_edit : column being
** named (-1 = none), col_text : the name typed; col_sel : column chosen
** by a click on its name (-1 = none), col_low : lower bracket it is of (or
** the one named), 0 = the whole column; low : lower brackets shown, even
** empty, level : the one "Tour du bas" fills; del_ask : 1 once Delete was
** pressed on a column that has matches; drag : match held (-1 = none),
** drag_moved : 1 once it moved, press : where the mouse was pressed,
** drag_y : its height then, drag_dy : how far it is drawn from it,
** drag_col / drag_low : column and block under the mouse (nothing changes
** in the format until it is let go);
** was_down : the left button was down at the last tick; zone : 1 while
** a zone is drawn from an empty place of the preview (from press), 2
** once it is big enough to be drawn (its matches are grouped when it is
** let go)
*/
/*
** where the lines of a phase are drawn (tournament_links.c): its stage,
** its scroll, left of its first column, width of a column and of a box
*/
typedef struct link_geo_s {
    stage_t const *stage;
    scroll_t const *list;
    float col0;
    float col_w;
    float box_w;
} link_geo_t;

typedef struct bedit_s {
    format_t *fmt;
    tour_mode_t from;
    stage_t stage;
    scroll_t list;
    float x;
    int sel;
    int side;
    int right;
    int gen;
    int gen_double;
    int gen_multi;
    int gen_size;
    int gen_third;
    int gen_reset;
    /* players who start in the lower bracket, crossed semi-finals */
    int gen_low;
    int gen_cross;
    int gen_ask;
    int col_edit;
    char col_text[COLUMN_NAME];
    int col_sel;
    int col_low;
    int low;
    int level;
    int del_ask;
    int drag;
    int drag_moved;
    float press[2];
    float drag_y;
    float drag_dy;
    int drag_col;
    int drag_low;
    int was_down;
    int pick_side;
    int zone;
    /* who the seeds are when its phase is planned (none: no list) */
    origins_t origins;
    /* the planned phase it belongs to (plan : NULL if none) */
    tplan_t *plan;
    int plan_phase;
} bedit_t;

/*
** what the page of a tournament shows under its tabs: the phase of the
** tab, its players or its final standings
*/
/*
** how far the simulation goes: the match chosen, the column chosen,
** the end of the phase, the end of the tournament (the next phases of
** its template added)
*/
typedef enum sim_scope_e {
    SIM_MATCH,
    SIM_UPTO,
    SIM_PHASE,
    SIM_TOURNEY
} sim_scope_t;

/*
** last column and part (PART_ALL...) chosen to simulate, for this phase
** of this tournament only
*/
typedef struct sim_keep_s {
    int tour;
    int phase;
    int col;
    int part;
} sim_keep_t;

typedef enum tour_page_e {
    TOUR_PAGE_PHASE,
    TOUR_PAGE_PLAYERS,
    TOUR_PAGE_STANDINGS
} tour_page_t;

/*
** "Classement VRS" as it was left
*/
typedef struct vrs_keep_s {
    int kind;
    int board;
    int view;
    int peak_by;
    float scroll;
} vrs_keep_t;

/*
** the tournament screen as it was left (tournament_keep.c), shown again
** when coming back from a page: mode (TOUR_LIST : nothing to show), id
** of the tournament, what was shown of it; unfold / card_tab : of its
** nb players (allocated)
*/
typedef struct tour_keep_s {
    int mode;
    int tour;
    int page;
    int tab;
    float scroll;
    float x;
    int nb;
    int unfold_all;
    char *unfold;
    char *card_tab;
    vrs_keep_t vrs;
} tour_keep_t;

/*
** a song or an artist that may play in the tournament being created or
** in the phase being added; note : where it comes from (phase); vrs :
** its index in the VRS when the players come from it, else -1; entry :
** phase planned it was drawn for by "Selon le tier" (1 = the first), 0
** if none: those of a later phase are seeded before; strength : where it
** stands for the tiers (VRS points over TIER_VRS_FIRST, else its rating);
** luck : its part of chance in the last draw (tournament_draw.c);
** place : its place in the VRS (0 = not in it, -1 = there is no VRS yet);
** origin : its result in the phase before, standing : its place in their
** order (phase being added), line : the same, the planned players first
*/
typedef enum vrs_view_e {
    VRS_NOW,
    VRS_HISTORY,
    VRS_PEAK,
    VRS_STATS
} vrs_view_t;

typedef struct tour_cand_s {
    rank_t rank;
    int checked;
    char note[48];
    int vrs;
    int entry;
    double strength;
    double luck;
    int place;
    origin_t origin;
    int standing;
    int line;
} tour_cand_t;

/*
** how the players of a tournament being created were chosen: by default
** (the first ones or those invited by the VRS), drawn by "Selon le tier",
** or by hand (the phases planned never change them then)
*/
typedef enum picked_e {
    PICKED_AUTO,
    PICKED_TIER,
    PICKED_HAND
} picked_t;

/*
** a creation left before its launch (tournament_draft.c): set : 1 if there
** is one; draft : its settings (the pool and the seeding by names), plan :
** its phases, cands : its nb players in their order, of these ids
*/
typedef struct tour_draft_s {
    int set;
    tournament_t draft;
    tplan_t plan;
    tour_cand_t *cands;
    int *ids;
    int nb;
    char prize[16];
    int prize_typed;
    int regions[MAX_REGIONS];
    int nb_regions;
    int quick;
    picked_t picked;
    int first_n;
    int drawn_tier;
} tour_draft_t;

/*
** filters and sort of the statistics of the VRS, kept until the app closes
** (app->rec_opt); kind : what they are about (the ids chosen by hand are
** forgotten when it changes), from / to : dates typed; tours / who /
** versus : what is kept of the tournaments, the players shown and their
** opponents (REC_TOP : tier of the tournaments, top of the players), top :
** the one whose time is shown, duel : player whose opponents are shown (0
** = none); keys : the columns sorted by, the first one before the others
** (Shift + click adds one), asc : 1 if this one goes up, nb_keys : their
** number
*/
typedef enum rec_pick_e {
    REC_ALL,
    REC_TOP,
    REC_HAND
} rec_pick_t;

typedef struct rec_choice_s {
    rec_pick_t pick;
    int top;
    int *ids;
    int nb;
} rec_choice_t;

typedef enum rec_sort_e {
    REC_PRIZE,
    REC_WON,
    REC_MATCHES,
    REC_RATIO,
    REC_TIME,
    REC_TOURS
} rec_sort_t;

typedef struct rec_opt_s {
    int kind;
    char from[12];
    char to[12];
    rec_choice_t tours;
    rec_choice_t who;
    rec_choice_t versus;
    int top;
    rec_sort_t keys[REC_KEYS];
    int asc[REC_KEYS];
    int nb_keys;
    int duel;
} rec_opt_t;

/*
** list of a filter open instead of the statistics
*/
typedef enum rec_panel_e {
    RPANEL_NONE,
    RPANEL_TOURS,
    RPANEL_WHO,
    RPANEL_VERSUS
} rec_panel_t;

/*
** a result of the search of a tournament (Ctrl+F): where it is in the
** list that scrolls (y, h), key : what is drawn there (match, row, seed),
** col : column of a match (-1 in a list)
*/
typedef struct find_hit_s {
    float y;
    float h;
    int key;
    int col;
} find_hit_t;

/*
** tournaments screen: list, creation, bracket of one, match in play
** draft : settings of the tournament being created (players unused),
** seed_cat : category of its seeding (CAT_TOTAL allowed)
** cands : who may play, in the order of the seeds; swap : candidate
** whose seed was clicked first (two clicks swap them), -1 if none
** tour / bracket / ranks : tournament shown, its bracket played again,
** ranks[i] = its player of seed i + 1
** match : index in the bracket of the match in play, category : the
** one of its game, focus : side chosen with the arrows (-1 = none)
** remove_ask : 1 once "Supprimer le tournoi" was clicked
** hover : song or artist under the mouse at the last drawing (right
** click = its page)
** list : scroll of the tournaments, the candidates or the bracket
** x_pos / x_to : scroll of the bracket in width, shown / aimed at
** cursor : match of the bracket framed (-1 = none); navigate : 1 while
** the arrows move it (action key), keep_navigate : 1 if they did until
** the last match of the phase (kept for the next one), blink : time of its blinking (us)
** renaming : 1 while the name is typed in rename
** tab : phase shown (stage : it played again); champion : raw id of the
** winner once the tournament is over, TOURNEY_TBD before; last_done : 1
** when its last phase is played (or it has none): a phase may be added
** pool : categories checked for the games of the tournament created,
** pool_open : 1 while they are shown instead of its players
** fmt : format of the phase being added, fmt_edit : format opened in
** the page of the formats (fmt_open : 1 while it is shown, fmt_from :
** screen the page goes back to), plan_edit : template opened instead
** (its own phases; plan_open : 1 while it is shown, plan_phase : its
** phase whose settings are shown, -1 = its list, plan_ask : template
** whose removal was asked), plan_rows : scroll of the phases of the
** template or of the creation, plan_seen : the phases drawn by the last
** image (NULL = none), plan_drag : phase held + 1 (0 = none), plan_drop :
** place where it was let go + 1, moved at the next image
** (tournament_plan_drag.c), flist : scroll of the list of the formats,
** fmt_pick : id of the format of the list it comes from, fmt_saving :
** format whose name is typed to keep it in the list (NULL = none),
** save_name : this name, save_rect : where it is typed
** (tournament_format_save.c), fmt_ask : format
** whose removal was asked (two clicks), quick : N of "Les N premiers",
** anchor : last row checked (Shift + click checks the rows between)
** page : phase, players or final standings under the tabs; final : the
** standings (tournament_final), finished : 1 once it is over
** unfold : 1 per player (by seed) whose stats are shown, stat_vals :
** its stats (NB_STATS per player, -3 = not read yet), unfold_all :
** state of the switch "Tout déplier", card_tab : tab of each card (0 =
** stats, 1 = artists of a song or songs of an artist), list_count :
** number of rows of that second tab (-1 = not counted yet)
*/
/*
** phases edited (tournament_plan_edit.c): plan, open = the one whose
** settings are shown (-1 = none), least = phases never removed, first =
** entrants of a first phase added
*/
typedef struct plan_edit_s {
    tplan_t *plan;
    int *open;
    int least;
    int first;
} plan_edit_t;

typedef struct tourscene_s {
    sfTexture *bg_texture;
    sfSprite *bg;
    sfRectangleShape *panel;
    tour_mode_t mode;
    tournament_t draft;
    int seed_cat;
    tour_cand_t *cands;
    int nb_cands;
    int swap;
    tournament_t *tour;
    stage_t stage;
    int tab;
    int champion;
    int last_done;
    rank_t *ranks;
    int match;
    int category;
    int focus;
    int remove_ask;
    rank_t hover;
    scroll_t list;
    float x_pos;
    float x_to;
    int cursor;
    int navigate;
    int keep_navigate;
    long blink;
    int renaming;
    char rename[TOURNEY_NAME];
    int pool[MAX_CATEGORIES];
    int pool_open;
    format_t fmt;
    format_t fmt_edit;
    int fmt_open;
    tplan_t plan_edit;
    int plan_open;
    int plan_phase;
    int plan_ask;
    scroll_t plan_rows;
    tplan_t *plan_seen;
    int plan_drag;
    int plan_drop;
    tour_mode_t fmt_from;
    bedit_t bedit;
    scroll_t flist;
    int fmt_pick;
    format_t *fmt_saving;
    char save_name[TOURNEY_NAME];
    float save_rect[4];
    int fmt_ask;
    int quick;
    int anchor;
    tour_page_t page;
    tfinal_t *final;
    int finished;
    char *unfold;
    int *stat_vals;
    int unfold_all;
    char *card_tab;
    int *list_count;
    char prize[16];
    int prize_focus;
    int prize_typed;
    vrs_t *vrs;
    int nb_vrs;
    int vrs_kind;
    int vrs_board;
    /* "Classement VRS": VRS_NOW (VRS or mixed), VRS_HISTORY, VRS_PEAK
    (peak_by : what its records are of) */
    int vrs_view;
    peak_by_t peak_by;
    /* "Stats" (tournament_records.c): everything read once, the rows shown
    (of players, or of the opponents of one), every player for the lists of
    the filters, the filter open, the date typed in (1 or 2), dirty : 1 to
    make the rows again */
    vrs_hist_t hist;
    vrs_rec_t *recs;
    int nb_recs;
    vrs_rec_t *rec_all;
    int nb_rec_all;
    rec_panel_t rec_panel;
    int rec_focus;
    int rec_dirty;
    float rec_scroll;
    int *vrs_rows;
    int nb_vrs_rows;
    int regions[MAX_REGIONS];
    int quotas[MAX_REGIONS];
    int nb_regions;
    int regions_open;
    char *invited;
    int *region_of;
    int sim_open;
    int sim_scope;
    int sim_running;
    int sim_round;
    int sim_match;
    int sim_count;
    int sim_tour;
    int sim_before[2];
    int sim_after[2];
    int info;
    /* picked : see picked_t, drawn_tier : tier of the last draw,
    first_n : 1 when the phases planned checked the first players (they
    are drawn by the tier when the tournament is created) */
    picked_t picked;
    int first_n;
    int drawn_tier;
    tplan_t draft_plan;
    /* creating : 1 while the draft is the one shown (its format editor
    included), reset_ask : 1 once "Réinitialiser" was clicked */
    int creating;
    int reset_ask;
    int phases_open;
    int draft_phase;
    /* origins : who the seeds of the planned phase shown will be (empty
    for a phase launched), place_open : 1 while the list of the seeds of a
    phase is shown instead of its settings, place_edit : this list while it
    is drawn, cand_blocks : groups or parts of the phase before the one
    being added; find_open : 1 while the search (Ctrl+F) is shown, find_cur
    : its result framed (find_key : what it is), find_count : the number of
    results at the last drawing, find_jump : 1 when the list must go to it,
    find_sig : what was shown when the results were found (another tab or
    view starts again from the first), hits : the results (tournament_find.c) */
    origins_t origins;
    int place_open;
    origins_t *place_edit;
    int cand_blocks;
    int find_open;
    int find_cur;
    int find_key;
    int find_count;
    int find_jump;
    int find_sig;
    find_hit_t *hits;
    int nb_hits;
    int hits_cap;
} tourscene_t;

#endif
