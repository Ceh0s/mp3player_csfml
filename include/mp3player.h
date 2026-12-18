/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** main header: constants and prototypes
*/

#ifndef MP3PLAYER_H_
    #define MP3PLAYER_H_

    #define WINDOW_TITLE "MP3 Player"
    #define VIEW_W 1920
    #define VIEW_H 1080
    #define WINDOWED_W 1280
    #define WINDOWED_H 720
    #define TICK_MS 33
    #define TICK_SMOOTH 16
    #define AUTOSAVE_US 30000000

    #define FONT_PATH "assets/font.ttf"
    #define FONT_JP_PATH "assets/font_jp.otf"
    #define FONT_SERIF_PATH "assets/font_serif.otf"
    #define ATLAS_PATH "assets/atlas.png"
    #define BG_PATH "assets/background.jpg"
    #define BG_BLUR_PATH "assets/background_blurred.jpg"
    #define NO_COVER_PATH "assets/no_cover.png"
    #define BACK_X 24
    #define ATLAS_CELL 256
    #define ATLAS_COLS 10
    #define ICON_CELL(icon, filled) ((icon) + (filled) * NB_ICONS)
    #define ICON_TX(icon, filled) (ICON_CELL(icon, filled) % ATLAS_COLS)
    #define ICON_TY(icon, filled) (ICON_CELL(icon, filled) / ATLAS_COLS)
    #define ICON_X(icon, filled) (ICON_TX(icon, filled) * ATLAS_CELL)
    #define ICON_Y(icon, filled) (ICON_TY(icon, filled) * ATLAS_CELL)
    #define VOLUME_STEP 10
    /* the volume bar goes from VOLUME_DB_RANGE dB below the file to it */
    #define VOLUME_DB_RANGE 50.0f
    #define SEEK_MS 10000
    /* past it, "titre précédent" starts the song again */
    #define PREV_RESTART_MS 3000
    #define NEXT_OPEN_MS 10000
    #define NEXT_JUNCTION_MS 80
    #define NEXT_EDGE_MS 15

    #define MUSIC_DIR "music"
    #define DATA_DIR "data"
    #define TRASH_DIR "data/trash"
    #define TRASH_DAYS 30
    #define LOCK_PATH "data/.lock"
    #define SONGS_DB "data/songs.tsv"
    #define FPRINTS_DB "data/fingerprints.tsv"
    #define ARTISTS_DB "data/artists.tsv"
    #define LINKS_DB "data/song_artists.tsv"
    #define LISTENS_LOG "data/listens.log"
    #define EDITS_LOG "data/edits.log"
    #define MERGES_LOG "data/merges.log"
    #define ELO_DB "data/elo.tsv"
    #define BATTLES_LOG "data/battles.log"
    #define BATTLES_UNDONE "data/battles_undone.log"
    #define IMAGES_DIR "data/images"
    #define IMAGE_BIG 400
    #define IMAGE_SMALL 120
    #define COVER_CHECKED IMAGES_DIR "/.covers_checked"
    #define COVER_SAME 8
    #define PATH_LEN 256
    #define PLAYLISTS_DB "data/playlists.tsv"
    #define PLAYLIST_SONGS_DB "data/playlist_songs.tsv"
    #define SORTS_DB "data/playlist_sorts.tsv"
    #define CUSTOM_DB "data/custom_orders.tsv"
    #define TIES_DB "data/tie_orders.tsv"
    #define LIKES_DB "data/likes.tsv"
    #define EXCLUDED_DB "data/excluded.tsv"
    #define UNAVAILABLE_DB "data/unavailable.tsv"
    #define SUGGEST_DB "data/suggestions.tsv"
    #define SPLITS_DB "data/artist_splits.tsv"
    #define SPLITS_COLUMNS "name\tchoice"
    #define NOTES_DB "data/song_notes.tsv"
    #define CATEGORIES_DB "data/categories.tsv"
    #define MANUAL_DB "data/manual_stats.tsv"
    #define BOARD_FLAWS_DB "data/board_flaws.tsv"
    #define NOTES_COLUMNS "song_id\tfound\tdate"
    #define PERIODS_DB "data/playlist_history.tsv"
    #define PERIODS_COLS_1 "playlist_id\tsong_id\tstart\tend"
    #define PERIODS_COLUMNS PERIODS_COLS_1 "\torigin\tfirst"
    #define ALIASES_DB "data/video_aliases.tsv"
    #define ALIASES_COLUMNS "video_id\tplayed_id"
    #define SONG_IDS 32
    #define ALIAS_HOPS 4
    #define TAKEOUT_MAX 5000
    #define SPLIT_MAX 8
    #define LINK_SORT_MAX 64
    #define SETTINGS_DB "data/settings.tsv"
    #define DOWNLOADS_LOG "data/downloads.log"
    #define BOARDS_DB "data/boards.tsv"
    #define RULES_DB "data/board_rules.tsv"
    #define REJECTED_DB "data/rejected.tsv"
    #define SOURCES_DB "data/playlist_sources.tsv"
    #define ENVELOPES_DB "data/envelopes.tsv"
    #define LOUDNESS_DB "data/loudness.tsv"
    #define ALBUM_TRACKS_DB "data/album_tracks.tsv"
    #define ALBUM_PAGE_FILE "data/ytm_album.json"
    #define ALBUM_LINKS_DB "data/album_links.tsv"
    #define NOT_DUPS_DB "data/not_duplicates.tsv"
    #define TOURNEYS_DB "data/tournaments.tsv"
    #define TOURNEY_PLAYERS_DB "data/tournament_players.tsv"
    #define TOURNEY_GAMES_DB "data/tournament_games.tsv"
    #define TOURNEY_PHASES_DB "data/tournament_phases.tsv"
    #define TOURNEY_PHASE_PLAYERS_DB "data/tournament_phase_players.tsv"
    #define FORMATS_DB "data/tournament_formats.tsv"
    #define PLANS_DB "data/tournament_plans.tsv"
    #define PLAN_PHASES_DB "data/tournament_plan_phases.tsv"
    #define PLANNED_DB "data/tournament_planned.tsv"
    #define SONGS_COLS_1 "id\tmerged_into\tfile\ttitle\talbum\tgenre\tyear"
    #define SONGS_COLS_2 "\tsrc_title\tsrc_artists\tduration_ms\tfirst_seen"
    #define SONGS_COLS_3 "\tlast_seen\tpresent\tlisten_ms\tplay_count"
    #define SONGS_COLS_4 "\tskip_count"
    #define SONGS_COLUMNS SONGS_COLS_1 SONGS_COLS_2 SONGS_COLS_3 SONGS_COLS_4
    #define FPRINTS_COLUMNS "hash\tsong_id"
    #define ARTISTS_COLUMNS "id\tname"
    #define LINKS_COLUMNS "song_id\tartist_id\trole"
    #define LISTENS_COLUMNS "timestamp\tsong_id\tlisten_ms\tend"
    #define EDITS_COLUMNS "timestamp\tsong_id\tfield\tbefore\tafter"
    #define MERGES_COLUMNS "timestamp\taction\tsource_id\ttarget_id"
    #define ELO_COLS_1 "kind\tboard\tsubject\tcategory"
    #define ELO_COLUMNS ELO_COLS_1 "\trating\tbattles\twins"
    #define BATTLES_COLS_1 "timestamp\tkind\tboard\tcategory\twinner\tloser"
    #define BATTLES_COLUMNS BATTLES_COLS_1 "\twinner_before\tloser_before"
    #define PLAYLISTS_COLUMNS "id\tname\tauto"
    #define LIKES_COLUMNS "kind\tid\tvalue"
    #define CATEGORIES_COLUMNS "name\ttotal\tshown\tmeasure\tdescription\torigin\tdefault"
    #define MANUAL_COLUMNS "song_id\tstat\tvalue"
    #define BOARD_FLAWS_COLUMNS "board\tcategory\tmeasure"
    #define EXCLUDED_COLUMNS "video_id\ttimestamp\ttitle\tarchived"
    #define UNAVAILABLE_COLUMNS "video_id\ttimestamp\ttitle\treason\tarchived"
    #define SUGGEST_COLUMNS "song_id\trule\tremoved\tstate"
    #define SETTINGS_COLUMNS "key\tvalue"
    #define DOWNLOADS_COLUMNS "timestamp\tstatus\ttitle\tdetail"
    #define PLAYLIST_SONGS_COLUMNS "playlist_id\tsong_id\tposition"
    #define SORTS_COLUMNS "playlist_id\tkey\tdirection"
    #define CUSTOM_COLUMNS "playlist_id\tsong_id\tposition"
    #define BOARDS_COLUMNS "id\tname"
    #define RULES_COLUMNS "board_id\tmode\ttype\ttarget"
    #define REJECTED_COLUMNS_1 "video_id\tduration_s\ttimestamp\ttitle"
    #define REJECTED_COLUMNS_2 "\tin_range\tarchived"
    #define REJECTED_COLUMNS REJECTED_COLUMNS_1 REJECTED_COLUMNS_2
    #define SOURCES_COLUMNS "playlist_id\turl\tmin_s\tmax_s\treport_absent"
    #define ENVELOPES_COLUMNS "hash\tenvelope"
    #define LOUDNESS_COLUMNS "hash\tlufs"
    #define ALBUM_LINKS_COLUMNS "album\tartist\ttrack_video\ttrack_title\tsong"
    #define ALBUM_TRACKS_COLUMNS "kind\talbum\tartist\tpage_or_video\tyear_or_title\tdate"
    #define NOT_DUPS_COLUMNS "song_a\tsong_b"
    #define TIES_COLUMNS "board\tkind\tid\tposition"
    #define TOURNEYS_COLS_1 "id\tname\tkind\tboard\tdraw\tseeding"
    #define TOURNEYS_COLUMNS TOURNEYS_COLS_1 "\tseed_category\tcreated\tpool" \
        "\tplan\tprize\ttier"
    #define TOURNEY_PLAYERS_COLUMNS "tournament\tseed\tid\tentry\tregion"
    #define TOURNEY_GAMES_COLS_1 "tournament\ttimestamp\tround\tmatch"
    #define TOURNEY_GAMES_COLUMNS TOURNEY_GAMES_COLS_1 "\tcategory\twinner" \
        "\tloser\tphase\tsim"
    #define FORMAT_FIELDS 13
    /* all the columns of a format, those added later included */
    #define FORMAT_ALL_FIELDS 17
    #define FORMAT_COLS_1 "name\ttype\tbo\tbo_final\tthird\treset\tgroup_size"
    #define FORMAT_COLUMNS FORMAT_COLS_1 "\tnb_groups\tadvance\twins\tlosses" \
        "\tmodulable\ttiebreaks\tbracket\tcolumns\tpairing\tqualify"
    /* split comes last (after the tier of a planned phase) */
    #define FORMATS_COLUMNS "id\t" FORMAT_COLUMNS "\tsplit"
    #define TOURNEY_PHASES_COLUMNS "tournament\tphase\t" FORMAT_COLUMNS \
        "\tsplit"
    #define TOURNEY_PHASE_PLAYERS_COLUMNS "tournament\tphase\tseed\tid"
    #define PLANS_COLUMNS "id\tname"
    #define PLAN_PHASES_COLUMNS "plan\tphase\tentrants\t" FORMAT_COLUMNS \
        "\ttier\tsplit\tplacement"
    #define PLANNED_COLUMNS "tournament\tphase\tentrants\t" FORMAT_COLUMNS \
        "\ttier\tsplit\tplacement"
    /* field of the placement in the lines of the planned phases */
    #define PLACEMENT_FIELD (5 + FORMAT_ALL_FIELDS)
    #define TSV_MAX_FIELDS 24
    #define V1_FIELDS 14
    #define V2_FIELDS 16
    #define FPRINT_BYTES 262144
    #define DUP_MAX_DIFF_MS 15000
    #define ENV_SHIFT 160
    #define ENV_MIN 100
    #define ENV_MAX_FILE_MS 1200000
    #define DUP_SURE 70
    #define DUP_DIFFERENT 40
    #define DUP_AUTO 99

    #define LIST_X 130
    #define LIST_Y 258
    #define SORT_Y 190
    #define TABS_Y 124
    #define TABS_RIGHT 1530
    #define LIST_STEP 64
    #define LIST_THUMB 56
    #define LIST_TEXT_X (LIST_X + LIST_THUMB + 18)
    #define LIST_LIKES_X 1556
    #define LIST_RIGHT 1830
    #define SCROLL_US 70000.0
    #define DRAG_SPEED 600
    #define PLAN_X 1000
    #define PLAN_TOP 330
    #define PLAN_ROW 60
    #define PLAN_HANDLE_W 95
    #define PANEL_X 87
    #define PANEL_W 1745
    #define SLIDER_X 1846
    #define SLIDER_W 14
    #define SLIDER_MIN 40
    #define FIT_LEN 1024
    #define BAR_TEXT_W 460
    #define PANEL_H 790
    #define BOARD_BAR_Y 190
    #define CAT_BAR_Y 260
    #define CONTENT_Y 350
    #define BATTLE_CARD_Y 340
    #define BATTLE_CARD_H 360
    #define CAT_NEW (NB_STATS + 1)
    #define BATTLE_LISTEN_Y (BATTLE_CARD_Y + BATTLE_CARD_H + 12)
    #define FIELD_SHOWN 400
    #define STATS_Y 330
    #define CONTENT_BOTTOM 820
    #define BOARD_STEP 56
    #define TILES_X 250
    #define TILES_RIGHT 1700
    #define TILE_MAX 96
    #define TILE_MIN 40
    #define TILE_GAP 8
    #define THUMB 48
    #define HISTORY_STEP 100
    #define PL_ROWS_Y 330
    #define PL_ROW_STEP 60
    #define PL_ROWS_BOTTOM 760
    #define BOARDS_ROWS_Y 330
    #define DUP_ROWS_Y 250
    #define DUP_HEAD_H 44
    #define DUP_ROW_H 76
    #define TOUR_ROWS_Y 200
    #define TOUR_TOP 310
    #define TOUR_UNIT 80
    #define TOUR_BOX_H 64
    /* box of a player qualified by a bracket */
    #define QUALIFIED_H 34
    #define QUALIFIED_GAP 6
    #define LINK_ENTRY(y, side) ((y) - TOUR_BOX_H / 4 + (side) * TOUR_BOX_H / 2)
    #define LINK_LANES 4
    #define LINK_LOOK 12
    /* room over a match played only on a result (its condition) */
    #define CUSTOM_COND_H 26
    /* room between the two brackets of a free one, for the names */
    #define CUSTOM_LOWER_GAP 70
    /* editor of a free bracket: columns, boxes, top and bottom of its
    preview, top of its panel */
    #define BEDIT_COL_W 340
    #define BEDIT_BOX_W 260
    #define BEDIT_TOP 270
    #define BEDIT_BOTTOM 700
    #define BEDIT_PANEL 716
    #define BEDIT_LAST_ROW 192
    #define DUP_TEXT_W 610
    #define DUP_SAME_H 56
    #define DLPOPUP_ROWS_Y 290
    #define DLPOPUP_STEP 54

    #include "app.h"
    #include <stdlib.h>
    #include <unistd.h>
    #include <stddef.h>
    #include <string.h>
    #include <stdio.h>
    #include <time.h>
    #include <SFML/Graphics.h>
    #include <SFML/System.h>
    #include <SFML/Window.h>
    #include <SFML/Audio.h>

extern const scene_t scenes[NB_SCENES];

// src/core : app, main loop, window, view, signals
app_t *app_create(void);
int app_destroy(app_t *app, int rtn_value);
int loop_run(app_t *app);
void app_quit(app_t *app);
int quit_event(app_t *app, sfEvent const *event);
void quit_draw(app_t *app);
int key_repeated(app_t *app, sfEvent const *event);
void arrow_scroll(app_t *app, sfEvent *event);
int window_create(app_t *app);
void window_apply_toggle(app_t *app);
int view_create(app_t *app);
void view_update(app_t *app);
void view_mouse(app_t *app);
int signals_block(void);
int instance_lock(void);
int signals_pending(void);
int signals_unblock(void);

// src/scene
int scene_switch(app_t *app);
void scene_open(app_t *app, scene_id_t id);
void scene_back(app_t *app);

// src/scene/home
void battle_keep_pair(app_t *app);
int now_init(app_t *app);
void now_event(app_t *app, sfEvent *event);
void now_update(app_t *app);
void now_draw(app_t *app);
void now_layout(app_t *app);
void now_destroy(app_t *app);
int albums_init(app_t *app);
void albums_event(app_t *app, sfEvent *event);
void albums_update(app_t *app);
void albums_draw(app_t *app);
void albums_layout(app_t *app);
void albums_destroy(app_t *app);
void albums_grid(app_t *app);
void album_page(app_t *app);
int album_show(app_t *app, int id);
void album_rows(app_t *app);
void album_count_text(album_t const *album, int nb, char *out, int size);
void album_pick_open(app_t *app, int row);
void album_pick(app_t *app);
int album_pick_event(app_t *app, sfEvent const *event);
int settings_init(app_t *app);
void settings_event(app_t *app, sfEvent *event);
void settings_draw(app_t *app);
void settings_layout(app_t *app);
void settings_destroy(app_t *app);
int home_init(app_t *app);
void home_event(app_t *app, sfEvent *event);
void home_draw(app_t *app);
void home_layout(app_t *app);
void home_destroy(app_t *app);

// src/scene/library
int libscene_init(app_t *app);
void libscene_event(app_t *app, sfEvent *event);
void libscene_update(app_t *app);
void libscene_draw(app_t *app);
void libscene_layout(app_t *app);
void libscene_destroy(app_t *app);
int list_create(app_t *app);
int list_refresh(app_t *app);
int list_click(app_t *app);
void list_play(app_t *app, int row);
void list_scroll(app_t *app, float pixels);
void list_scroll_update(app_t *app);
void library_keep(app_t *app);
void library_restore_search(app_t *app);
void library_restore_scroll(app_t *app);
float list_row_y(libscene_t const *scene, int row);
void list_shown(libscene_t const *scene, int *first, int *last);
void list_area(libscene_t const *scene, float *rect);
int list_row_at(app_t *app);
void list_likes(app_t *app);
void list_draw(app_t *app);
int bar_create(app_t *app);
int bar_seek(app_t *app);
void bar_cover(app_t *app);
int bar_hit(app_t *app);
void bar_open_song(app_t *app);
void bar_update(app_t *app);
void bar_draw(app_t *app);
void bar_layout(app_t *app);
void list_free(app_t *app);
void library_likes(app_t *app);
void library_tabs(app_t *app);
void library_sort_bar(app_t *app);
int select_has(selection_t const *sel, int id);
song_t *select_song(app_t *app, int i);
int select_row(app_t *app);
void select_click(app_t *app, int row);
void select_all(app_t *app, int all);
void library_select_toggle(app_t *app);
void library_select_boxes(app_t *app);
void library_select_bar(app_t *app);
void library_actions(app_t *app);
void library_insert_rows(app_t *app, float y);
void library_image_row(app_t *app, float y);
void library_actions_key(app_t *app, sfUint32 code);
void insert_title(selection_t const *sel, char const *title, char *out);
void bulk_insert(app_t *app);
void bulk_suggest(app_t *app);
void bulk_like(app_t *app, int value);
void bulk_playlist(app_t *app, int add);
void bulk_images(app_t *app, int from_cover);
void bulk_remove(app_t *app, int exclude);
void library_reorder(app_t *app, int keep_scroll);
void list_values(app_t *app);
void drag_press(app_t *app);
void drag_update(app_t *app);
int drag_release(app_t *app);
void drag_draw(app_t *app);

// src/scene/edit
int edit_init(app_t *app);
void edit_event(app_t *app, sfEvent *event);
void edit_draw(app_t *app);
void edit_layout(app_t *app);
void edit_destroy(app_t *app);
void edit_remove_buttons(app_t *app, edit_t *edit, float y);
void edit_main(app_t *app);
void edit_search(app_t *app);
void edit_confirm(app_t *app);
void edit_artist(app_t *app);
void edit_load(app_t *app, song_t *song);
void edit_open_song(app_t *app, song_t *song);
void edit_leave(app_t *app);
void edit_leave_now(app_t *app);
void edit_artist_row(app_t *app, edit_t *edit, int i);
void edit_summary_read(app_t *app);
void edit_summary(app_t *app, edit_t *edit);
void edit_text_entered(app_t *app, sfUint32 code);
void edit_add_artist(app_t *app, char const *name, role_t role);
void edit_refresh_lists(app_t *app);
void edit_suggest_line(app_t *app, edit_t *edit);
void edit_titles(app_t *app);
void edit_notes_open(app_t *app);
void edit_notes(app_t *app);
void edit_notes_scroll(app_t *app, float delta);
void edit_notes_update(app_t *app);
void edit_update(app_t *app);
void edit_periods_load(app_t *app);
int edit_periods_check(app_t *app);
void edit_periods_save(app_t *app);
void edit_periods(app_t *app);
int edit_period_shown(notes_edit_t const *notes, int i);

// src/scene/battle
int battle_init(app_t *app);
void battle_event(app_t *app, sfEvent *event);
void battle_draw(app_t *app);
void battle_layout(app_t *app);
void battle_destroy(app_t *app);
void battle_view(app_t *app);
void battle_next(app_t *app);
void battle_vote(app_t *app, int side);
int battle_likes(app_t *app, rank_t const *rank, float x);
int battle_listen(app_t *app, rank_t const *rank, float x);
void battle_frame(app_t *app, float x);
void battle_category(app_t *app, int category);
int tour_init(app_t *app);
void tour_event(app_t *app, sfEvent *event);
void tour_update(app_t *app);
void tour_draw(app_t *app);
void tour_layout(app_t *app);
void tour_destroy(app_t *app);
void tour_list_view(app_t *app);
void tour_create_view(app_t *app);
void tour_bracket_view(app_t *app);
void tour_bedit_open(app_t *app, format_t *fmt);
void tour_bedit_close(app_t *app);
void tour_bedit_wheel_x(app_t *app, float delta);
void tour_bedit_name_end(app_t *app, int save);
void tour_bedit_type(app_t *app, sfUint32 code);
int tour_bedit_deselect(app_t *app);
void tour_bedit_delete(app_t *app);
float tour_bedit_col_x(bedit_t const *be, int col);
void tour_bedit_drag(app_t *app);
int tour_bedit_arrow(app_t *app, sfKeyCode code);
int tour_bedit_grouping(bedit_t const *be);
void tour_bedit_held(bedit_t *be);
int tour_bedit_drawn_col(bedit_t const *be, int i);
void tour_bedit_zone_rect(app_t *app, bedit_t const *be, float *rect);
void tour_links_draw(app_t *app, link_geo_t const *g);
void tour_source_text(bedit_t const *be, source_kind_t kind, int value,
    char *buf);
void tour_bedit_origins(app_t *app, origins_t const *origins);
int tour_bedit_seeds(bedit_t const *be);
int tour_bedit_has_starts(bedit_t const *be);
void tour_bedit_starts(app_t *app, bedit_t *be);
void tour_bedit_follow(app_t *app);
float tour_bedit_bottom(app_t *app);
void tour_bedit_planned(app_t *app, tplan_t *plan, int phase);
void tour_bedit_placement(app_t *app, bedit_t *be);
int tour_seed_text(origins_t const *origins, int seed, char *buf);
int tour_plan_origins(tplan_t const *plan, int phase, origins_t *out);
void tour_placement_row(app_t *app, plan_edit_t const *edit, float y);
void tour_placement_view(app_t *app, plan_edit_t const *edit);
void tour_stage_empty(format_t const *fmt, int nb, int left, stage_t *st);
void tour_cands_results(tourscene_t *scene, int group);
void tour_bedit_place(int const *place, int nb, int value, char *buf);
void tour_bedit_view(app_t *app);
void tour_bedit_panel(app_t *app, int const *place);
void tour_match_view(app_t *app);
void tour_bracket_rounds(app_t *app);
void tour_players_view(app_t *app);
void tour_pool_view(app_t *app);
void tour_cands_order(tourscene_t *scene, int elo);
void tour_cands_by_entry(tourscene_t *scene);
void tour_cands_no_entry(tourscene_t *scene);
int tour_has_tier(tourscene_t const *scene);
void tour_tier_fit(tourscene_t *scene);
void tour_check_tier(app_t *app, tourscene_t *scene);
void tour_create_start(app_t *app);
void tour_create_done(app_t *app);
void tour_candidates(app_t *app);
void tour_candidates_again(app_t *app);
void tour_create_back(app_t *app);
int tour_checked(tourscene_t const *scene);
int tour_count(tourscene_t const *scene);
void tour_count_row(app_t *app, float const *rect);
void tour_plan_checks(app_t *app);
int tour_open(app_t *app, tournament_t *tour);
void tour_create_text(app_t *app, sfUint32 code);
int tour_category_pick(app_t *app, float const *rect, int cat);
int tour_next_category(library_t const *lib, int category, int step);
int tour_vrs_load(app_t *app, elo_kind_t kind);
void tour_vrs_mix(app_t *app, int board);
int tour_elo_board(app_t *app, tournament_t const *tour);
void tour_vrs_restore(app_t *app, vrs_keep_t const *keep);
void tour_draft_drop(app_t *app);
void tour_draft_keep(app_t *app);
int tour_draft_last(app_t *app);
int tour_draft_back(app_t *app);
void tour_source_seeding(app_t *app);
void tour_keep_save(app_t *app);
void tour_keep_restore(app_t *app);
void tour_cands_places(app_t *app, elo_kind_t kind);
void tour_vrs_candidates(app_t *app);
void tour_vrs_invite(app_t *app);
void tour_regions_view(app_t *app);
int tour_sim_ready(tourscene_t const *scene);
void tour_sim_open(app_t *app);
int tour_sim_key(app_t *app, sfKeyCode code);
void tour_sim_panel(app_t *app);
void tour_sim_update(app_t *app);
void tour_sim_stop(app_t *app);
int tour_sim_undoable(tourscene_t const *scene);
void tour_sim_undo(app_t *app);
void tour_vrs_open(app_t *app);
void tour_vrs_view(app_t *app);
int *tour_region_members(app_t *app, elo_kind_t kind, int board, int *nb);
void tour_records_load(app_t *app);
void tour_records_build(app_t *app);
void tour_records_free(tourscene_t *scene);
void tour_records_view(app_t *app);
int tour_records_back(app_t *app);
void tour_records_type(app_t *app, sfUint32 code);
void tour_records_filters(app_t *app);
void tour_records_panel(app_t *app);
void rec_opt_clear(rec_opt_t *opt);
void vrs_points_text(vrs_t const *vrs, int nb, int id, char *buf,
    size_t size);
void tour_show_phase(app_t *app, int phase);
void tour_refresh(app_t *app);
int tour_tabs(app_t *app);
void tour_phase_view(app_t *app);
void tour_format_view(app_t *app);
void tour_phase_start(app_t *app);
int tour_plan_launch(app_t *app);
int tour_plan_left(app_t *app);
int tour_can_follow(app_t *app);
void tour_phase_follow(app_t *app);
void tour_preview(app_t *app, int phase);
void tour_phase_leave(app_t *app);
void tour_format_save(app_t *app, format_t *fmt, float const *rect);
void tour_format_save_end(app_t *app);
void tour_format_save_click(app_t *app);
void tour_phase_candidates(app_t *app);
void tour_format_settings(app_t *app, format_t *fmt, float x, float y);
int tour_choice(app_t *app, float const *rect, char const *name, int on);
void tour_formats_open(app_t *app, int id, tour_mode_t from);
void tour_format_close(app_t *app, int save);
void tour_formats_leave(app_t *app);
void tour_plan_open(app_t *app, tplan_t const *plan);
void tour_plan_close(app_t *app, int save);
void tour_plan_back(app_t *app);
void tour_draft_plan_set(tourscene_t *scene, tplan_t const *plan);
void tour_create_phases_view(app_t *app);
void tour_plan_phases(app_t *app, plan_edit_t const *edit);
void tour_plan_view(app_t *app);
int tour_plan_row(app_t *app, tplan_t const *plan, float y);
format_t const *format_at(library_t const *lib, int index);
int format_count(library_t const *lib);
float tour_column_x(app_t *app, int col);
void tour_back_to_list(app_t *app);
void tour_rank_of(library_t *lib, elo_kind_t kind, int id, rank_t *rank);
int tour_seed(tournament_t const *tour, int id);
rank_t const *tour_rank(tourscene_t const *scene, int id);
void tour_match_games(app_t *app);
int tour_info_can(stage_t const *st, int index);
void tour_info_panel(app_t *app);
void tour_play(app_t *app, int index);
void tour_match_leave(app_t *app);
void tour_match_key(app_t *app, sfKeyCode code);
void tour_vote(app_t *app, int side);
void tour_right_click(app_t *app);
float tour_column_w(stage_t const *st);
void tour_bracket_frame(app_t *app);
void tour_follow(app_t *app, int slide);
void tour_follow_match(app_t *app, int m, int slide);
int tour_find_on(app_t *app);
int tour_find_key(app_t *app, sfKeyEvent const *key);
void tour_find_close(app_t *app);
void tour_find_update(app_t *app);
void tour_find_begin(app_t *app);
void tour_find_end(app_t *app);
void tour_find_view(app_t *app, float const *rect);
void tour_find_bottom(app_t *app);
int tour_find_match(app_t *app, rank_t const *rank);
void tour_find_add(app_t *app, rank_t const *rank, float const *where,
    int key);
void tour_find_fill(app_t *app, rank_t const *rank, float const *rect);
void tour_find_frame(app_t *app, int key, float const *rect);
void tour_x_by(app_t *app, float pixels);
void tour_x_update(app_t *app);
int tour_navigate_key(app_t *app, sfKeyCode code);
void tour_navigate_toggle(app_t *app);
void tour_rename_start(app_t *app);
void tour_rename_end(app_t *app, int save);
void tour_participants_view(app_t *app);
void tour_standings_view(app_t *app);
void tour_page(app_t *app, int page);
void tour_list_area(app_t *app, float height);
char const *key_name(int code, char *buf);
shortcut_t const *shortcut_get(int index);
int shortcut_of(app_t *app, int code);
int shortcut_taken(app_t *app, int index, int code);
void shortcut_run(app_t *app, int code);
void battle_reload(app_t *app);
void battle_restore(app_t *app);

// src/scene/ranking
int ranking_init(app_t *app);
void ranking_event(app_t *app, sfEvent *event);
void ranking_draw(app_t *app);
void ranking_layout(app_t *app);
void ranking_destroy(app_t *app);
void ranking_build(app_t *app);
int ranking_mean(app_t const *app);
void ranking_view(app_t *app);
void ranking_tiers(app_t *app);
int ranking_tier(int rank, int nb);
int ranking_tiles(app_t *app, int tier, float const *row);
void ranking_board(app_t *app);
void ranking_scroll(app_t *app, float delta);
int ranking_match(app_t *app, rank_t const *rank);
void ranking_hover(app_t *app, rank_t const *rank, float const *rect);
void ranking_open_hover(app_t *app);
void ranking_restore(app_t *app);
int page_open(app_t *app, rank_t const *rank);
int ranking_count(app_t *app);
int ranking_history_count(app_t *app);
void ranking_history(app_t *app);
void battle_open_history(app_t *app);
void ranking_search(app_t *app);
void ranking_list_frame(app_t *app, float top, float content);
float ranking_list_top(void);
void ranking_list_start(app_t *app);
void ranking_open_frame(app_t *app, float const *row, float content);
void ranking_update(app_t *app);
void ranking_drag_scroll(app_t *app);
void ranking_ties(app_t *app);
void ranking_drag_press(app_t *app);
int ranking_drag_release(app_t *app);
void ranking_drag_draw(app_t *app);
void ranking_reset_view(app_t *app);
void ranking_assign_tiers(ranking_t *ranking);
void ranking_tie_keys(app_t *app, ranked_t *items, int nb);
void ranking_save_order(app_t *app);

// src/scene/playlist
int pledit_init(app_t *app);
void pledit_event(app_t *app, sfEvent *event);
void pledit_draw(app_t *app);
void pledit_layout(app_t *app);
void pledit_destroy(app_t *app);
void pledit_search(app_t *app);
void pledit_scroll(app_t *app, float delta);
void pledit_update(app_t *app);
void pledit_view(app_t *app);
void pledit_takeout(app_t *app);

// src/scene/boards
int boards_init(app_t *app);
void boards_event(app_t *app, sfEvent *event);
void boards_update(app_t *app);
void boards_draw(app_t *app);
void boards_layout(app_t *app);
void boards_destroy(app_t *app);
void boards_list(app_t *app);
void boards_open(app_t *app, board_t *board);
void boards_leave(app_t *app);
void boards_edit(app_t *app);
void boards_confirm(app_t *app);
void boards_count(app_t *app);
void boards_text(app_t *app, sfUint32 code);
void boards_add_column(app_t *app);

// src/scene/download
int dlscene_init(app_t *app);
void dlscene_event(app_t *app, sfEvent *event);
void dlscene_draw(app_t *app);
void dlscene_layout(app_t *app);
void dlscene_destroy(app_t *app);
void dlscene_start(app_t *app);
void dlscene_view(app_t *app);
void dlscene_stats(app_t *app, download_t const *dl);
void dlscene_status(app_t *app, download_t const *dl);
void dlscene_failures(app_t *app, download_t const *dl, float y);
void download_order_free(download_t *dl);
void download_keep_order(app_t *app);
void download_apply_order(app_t *app);
void download_order_swap(download_t *dl, char const *old_id,
    library_t *lib, song_t *song);
song_t *reupload_match(library_t *lib, dl_entry_t const *entry);
int download_reupload(app_t *app, dl_entry_t const *entry);
void dlscene_options(app_t *app, dl_options_t *opt);
void dlscene_text(app_t *app, sfUint32 code);
void dlscene_durations(app_t *app, float y);
int parse_duration(char const *text);
void duration_text(char *buf, int secs);
void dlscene_range_load(app_t *app);
void dlscene_range_save(app_t *app);
void dlscene_preselect(app_t *app);
void dlscene_targets(app_t *app, float y);
void dlscene_popup(app_t *app);
void dlscene_sync(app_t *app);
void dlscene_link(app_t *app, float y);
void dlscene_absent(app_t *app);
void dlscene_absent_footer(app_t *app, float y);
void dlscene_report(app_t *app);
void dlscene_report_head(app_t *app);
void dlscene_excluded(app_t *app);
void dlscene_refused(app_t *app);
int dlpopup_shown(app_t *app, rejected_t const *item, int *i, float *y);
int dlpopup_place(app_t *app, int *i, float *y);
void dlscene_update(app_t *app);
void dlscene_archive_footer(app_t *app, float y);
int dlscene_split_count(app_t *app);
void dlscene_splits(app_t *app);
void roles_explode(artist_role_t *roles, int *nb, int i);
void format_size(char *buf, size_t size, double bytes);

// src/scene/duplicates
int dupscene_init(app_t *app);
void dupscene_event(app_t *app, sfEvent *event);
void dupscene_update(app_t *app);
void dupscene_draw(app_t *app);
void dupscene_layout(app_t *app);
void dupscene_destroy(app_t *app);
int dupscene_todo(app_t *app);
void dupscene_clean(app_t *app);
void dupscene_scroll(app_t *app, float delta);
void dupscene_view(app_t *app);
int dup_block(app_t *app, dup_group_t *group, float y);
float dup_block_h(dup_group_t const *group);
int dup_row(app_t *app, dup_group_t const *group, int i, float y);
void dup_keep(app_t *app, song_t *keep, song_t *other);
void dup_keep_all(app_t *app, dup_group_t *group, int i);
int dup_auto_merge(app_t *app);
int dup_same_count(app_t *app);
same_file_t *dup_same_get(app_t *app, int n);
int dup_same_row(app_t *app, int n, float y);

// src/download : audio download by yt-dlp
void report_add(download_t *dl, report_status_t status, char const *title,
    char const *detail);
void report_free(download_t *dl);
int report_count(download_t const *dl, report_status_t status);
void report_finish(download_t *dl, int stopped);
int download_start(app_t *app, char const *text, dl_options_t const *opt);
int download_begin(app_t *app, char **queue, dl_options_t const *opt);
int download_launch(app_t *app, char const *url, dl_step_t step);
int program_found(char const *name);
char *file_read(char const *path);
void swap_exec(download_t const *dl, char const *url);
void download_list_done(app_t *app, int success);
void download_swap_done(app_t *app, int success);
char const *swap_detail(dl_entry_t const *entry);
int swap_read(app_t *app);
int download_next(app_t *app);
void download_cancel(app_t *app);
void download_poll(app_t *app);
void download_archive_write(library_t const *lib);
void download_sort(app_t *app);
void download_added(app_t *app, dl_entry_t const *entry);
int download_list_line(download_t *dl, char const *line);
void entries_free(dl_entry_t *list);
void entry_append(dl_entry_t **list, dl_entry_t *entry);
dl_entry_t *entry_find(dl_entry_t *list, char const *id);
dl_entry_t *entry_pop(dl_entry_t **list);
int entries_count(dl_entry_t const *list);
void download_accept(app_t *app, dl_entry_t *entry);
void download_refuse(app_t *app, dl_entry_t *entry);
void download_exclude(app_t *app, dl_entry_t *entry);
void download_decide_all(app_t *app, int accept);
void download_find_absent(app_t *app);
void download_absent_keep(app_t *app, int i);
void download_absent_unlist(app_t *app, int i);
void download_absent_delete(app_t *app, int i);
void stats_parse(dl_stats_t *st, char const *line);
void stats_item_done(dl_stats_t *st);
int download_rest(download_t const *dl);
long download_estimate(download_t const *dl, double *size);

// src/scene/pages : pieces of screens usable by several scenes
song_t *artist_page(app_t *app, artist_t *artist, scroll_t *titles,
    int *back);
int like_row(app_t *app, song_t const *song, float const *rect, float x);
int like_buttons(app_t *app, elo_kind_t kind, int id, float const *pos);
int category_bar(app_t *app, int *category, int random);
int category_list(app_t *app, int *category);
int category_overlay(app_t *app, int *category, int total);
int catlist_event(app_t *app, sfEvent *event);
void catdesc_open(app_t *app, int stat);
int catdesc_save(app_t *app);
int elo_percent(library_t *lib, arena_t const *arena, int subject);
void stat_values_read(app_t *app, int board, rank_t const *subject,
    int *values);
void stat_panel_open(app_t *app, statpanel_t *panel, rank_t const *subject);
void stat_bar(app_t *app, int board, int stat, int value,
    float const *rect);
void stat_panel(app_t *app, statpanel_t *panel);
void stat_panel_right(app_t *app, statpanel_t *panel);
int catdesc_view(app_t *app);
void catfuse_open(app_t *app);
int catfuse_view(app_t *app);
int board_bar(app_t *app, arena_t *arena, int *mean);
int previous_board(library_t *lib, board_t const *cur);
int next_board(library_t *lib, board_t const *cur);
int board_count(library_t const *lib);
board_t *board_at(library_t const *lib, int index);
int board_index(library_t const *lib, int id);
int board_pick(app_t *app, float const *rect, int id, char const *shown);
int board_picker(app_t *app, float x, float y, float const *size);
int image_box(app_t *app, rank_t const *rank, image_input_t *input,
    float const *pos);
int listen_mine(app_t *app, song_t const *song);
int listen_button(app_t *app, song_t *song, float const *rect);
void listen_time(app_t *app, float const *pos);
int listen_bar(app_t *app, float const *bar);
void search_field(app_t *app, float const *rect);
void search_find_field(app_t *app, float const *rect);
int search_event(app_t *app, sfEvent const *event);
int search_text(app_t *app, char const *text);
int search_song(app_t *app, song_t const *song);

// src/ui
ui_t *ui_create(sfTexture *texture, ui_def_t const *defs, int nb);
void ui_draw(app_t *app, ui_t *ui);
void ui_show(ui_t *ui, int id, int visible);
void ui_layout(ui_t *ui, float extra_h);
void ui_destroy(ui_t *ui);
int ui_hit(app_t *app, ui_t *ui);
int mouse_in_rect(app_t *app, float const *rect);
sfText *text_create(app_t *app, unsigned int size, float x, float y);
void text_set(sfText *text, char const *str);
sfFont *text_font(app_t *app, sfUint32 c, unsigned int size);
int text_mixed(app_t *app, sfText const *text);
float text_char_x(app_t *app, sfText const *text, size_t index);
float text_width(app_t *app, sfText const *text);
void text_draw(app_t *app, sfText *text);
sfColor dark_soften(app_t const *app, sfColor color);
void scroll_frame(scroll_t *s, float const *area, float content);
void scroll_by(scroll_t *s, float pixels);
void scroll_snap(scroll_t *s, float to);
int scroll_page(app_t *app, scroll_t *s, float delta, float step);
void scroll_wheel(app_t *app, scroll_t *s, float delta, float step);
void scroll_jump(scroll_t *s, float pixels);
void scroll_jump_end(scroll_t *s);
float scroll_y(scroll_t const *s, float offset);
int scroll_seen(scroll_t const *s, float y, float h);
int scroll_handle(scroll_t const *s, float *rect);
void scroll_grab(app_t *app, scroll_t *s);
int scroll_update(app_t *app, scroll_t *s);
int scroll_rows_begin(app_t *app, scroll_t const *s);
void scroll_rows_end(app_t *app);
void scroll_bar_draw(app_t *app, scroll_t const *s);
sfColor dark_tint(app_t const *app);
sfTexture *dark_invert(char const *path);
sfSprite *background_create(char const *path, sfTexture **texture);
void background_draw(app_t *app, sfSprite *sprite);
void background_layout(app_t *app, sfSprite *sprite);
sfRectangleShape *rect_create(float const *rect, sfColor const *color);
widgets_t *widgets_create(app_t *app);
void widgets_destroy(widgets_t *wg);
void widget_text(app_t *app, char const *str, float const *pos,
    sfColor const *color);
int widget_button(app_t *app, float const *rect, char const *label);
int widget_switch(app_t *app, float const *rect, int on, char const *label);
int widget_pick_list(app_t *app, float const *rect, char const *shown,
    pick_t const *pick);
int widget_pick_number(app_t *app, float const *rect, int value, int min,
    int max);
int picker_event(app_t *app, sfEvent const *event);
void picker_draw(app_t *app);
void picker_close(app_t *app);
void widget_frame(app_t *app, float const *box, float margin,
    sfColor const *color);
sfColor focus_color(long time);
void focus_note(app_t *app, float const *rect);
void focus_begin(app_t *app, int id);
void focus_end(app_t *app);
int focus_key(app_t *app, sfKeyCode code);
int focus_click(app_t *app, void (*window)(app_t *app));
void focus_check(app_t *app);
int widget_field(app_t *app, float const *rect, char *value,
    int focused);
void widget_box(app_t *app, float const *rect, int focused);
void widget_place(app_t *app, float const *rect);
void clip_begin(app_t *app, float const *rect);
void clip_end(app_t *app);
void widget_rect(app_t *app, float const *rect, sfColor const *color);
void widget_dot(app_t *app, float x, float y, float radius,
    sfColor const *color);
float widget_text_width(app_t *app, char const *str, unsigned int size);
void widget_image(app_t *app, sfTexture *texture, float const *rect,
    int round);
void widget_tip(app_t *app, float const *rect, char const *str);
void widget_tip_draw(app_t *app);
void widget_help(app_t *app, float const *rect, char const *str);
int widget_icon(app_t *app, float const *rect, int icon, int state);
int widget_icon_tip(app_t *app, float const *rect, int icon,
    char const *tip);
int widget_back(app_t *app);
void text_fit(app_t *app, sfText *text, char const *str, float max_w);
void widget_fit(app_t *app, char const *str, float const *pos,
    sfColor const *color);
void widget_song(app_t *app, song_t const *song, float const *rect,
    sfColor const *color);
void widget_rank(app_t *app, rank_t const *rank, float const *rect,
    sfColor const *color);
int widget_icon_button(app_t *app, float const *rect, int icon,
    char const *label);
sfTexture *image_get(app_t *app, rank_t const *rank, int small);
void image_cache_clear(app_t *app);

// src/audio
void player_play(app_t *app, int index);
void player_play_song(app_t *app, song_t const *song);
void player_toggle(app_t *app);
void player_skip(app_t *app, int direction);
void player_stop(app_t *app, end_reason_t reason);
void player_update(app_t *app);
void player_set_current(player_t *player, song_t *song, int index);
int player_next_index(app_t *app, int index);
void player_next_prepare(app_t *app);
int player_next_junction(app_t *app);
void player_next_drop(app_t *app);
void player_resync(app_t *app);
void player_shuffle_toggle(app_t *app);
void player_start(app_t *app, int playlist_id, char const *filter,
    int shuffled);
void player_repeat_next(app_t *app);
void player_seek(app_t *app, long delta);
void player_halt(app_t *app);
void player_volume_apply(app_t *app);
float player_volume_level(int volume);
int player_volume_from_linear(int linear);
void volume_bar(app_t *app, float const *rect);
void player_volume_step(app_t *app, int step);
void player_mute_toggle(app_t *app);
int queue_draw_again(player_t *player, int index);
void queue_shuffle(song_t **queue, int nb, song_t const *first);
int queue_keep_order(song_t **fresh, int nb, player_t const *old);
void library_play_modes(app_t *app);
int stats_init(app_t *app);
void stats_event(app_t *app, sfEvent *event);
void stats_draw(app_t *app);
void stats_layout(app_t *app);
void stats_destroy(app_t *app);
void stats_build(app_t *app);
void stats_bar(app_t *app);
void stats_dates(app_t *app);
void stats_view(app_t *app);
void stats_scroll(app_t *app, float delta);
void stats_update(app_t *app);
int stats_log_load(listen_t **out);
void stat_totals(library_t *lib, stat_row_t *row);
void stat_period(library_t *lib, statscene_t const *scene,
    long const *range, stat_row_t *by_id);
long stat_date(char const *text, int end);
void stat_sort(stat_row_t *rows, int nb, int sort, int ascending);
void player_queue(app_t *app, int playlist_id, char const *filter);
void preview_stop(app_t *app);
void preview_toggle(app_t *app, song_t *song);
void preview_seek(app_t *app, float ratio);
void preview_update(app_t *app);
void listen_log(song_t const *song, long ms, end_reason_t reason);

// src/library
library_t *library_load(void);
int library_refresh(library_t *lib);
void library_destroy(library_t *lib);
void library_rescan(app_t *app);
void library_drop_missing(app_t *app);

// src/library/file : files on disk
long id3_synchsafe(unsigned char const *bytes);
long mp3_audio_offset(unsigned char const *head);
int mp3_is_valid(char const *path);
char *fingerprint_file(char const *path);
void library_fill_durations(library_t *lib);
song_t *scan_music(char const *dir);
song_t *scan_file(char const *dir, char const *name);

// src/library/id3 : tags
void id3_read(song_t *song, char const *path);
void id3_parse_frames(song_t *song, unsigned char const *tag, long size,
    int version);
char *id3_decode_text(unsigned char const *data, long size);
long id3_frame_size(unsigned char const *b, int version);
int id3_load(char const *path, id3_tag_t *tag);
unsigned char *id3_cover(char const *path, long *size);

// src/library/images : images of the songs and artists
void image_path(char *buf, rank_t const *rank, int small);
int image_import(rank_t const *rank, char const *file);
int image_from_cover(rank_t const *rank);
void images_from_covers(library_t *lib);
void covers_repair(library_t *lib);
int thumbnail_save(sfImage *source, char const *big, char const *small);
void path_clean(char const *in, char *out);

// src/library/songs
song_t *song_create(void);
void song_destroy(song_t *song);
int song_forgettable(library_t *lib, song_t const *song);
int song_forget(app_t *app, song_t *song);
void song_forget_refs(library_t *lib, int id);
void song_forget_logs(song_t *song);
artist_t *artist_rename(app_t *app, artist_t *artist, char const *name);
void edit_rename_artist(app_t *app);
int artist_split_parts(char const *name, char (*parts)[NAME_LEN]);
int artist_split_doubtful(char (*parts)[NAME_LEN], int nb);
void artist_split_apply(library_t *lib, artist_t *artist);
int artist_linked(library_t *lib, int artist_id);
int artist_split_state(library_t *lib, artist_t const *artist);
void artists_split_auto(library_t *lib);
void links_reverse(library_t *lib);
void links_order_repair(library_t *lib);
split_choice_t *split_choice_find(library_t *lib, char const *name);
void split_choice_set(library_t *lib, char const *name, int keep);
void split_choices_free(library_t *lib);
void db_parse_split(library_t *lib, char **fields, int nb);
int db_save_splits(library_t *lib);
void song_list_destroy(song_t *song);
char const *song_title(song_t const *song);
char *song_make_key(song_t const *song);
song_t *song_by_id(library_t *lib, int id);
song_t *song_resolve(library_t *lib, song_t *song);
long song_total_listen(library_t *lib, song_t const *song);
fprint_t *fprint_find(library_t *lib, char const *hash);
fprint_t *fprint_add(library_t *lib, char const *hash, int song_id);
void song_set_title(song_t *song, char const *title);
void song_set_artists(library_t *lib, song_t *song,
    artist_role_t const *list, int nb);
void library_changed(app_t *app);
int song_merge(app_t *app, song_t *source, song_t *target);
void song_split(app_t *app, song_t *alias);
void song_delete_files(app_t *app, song_t *song);
void song_remove_files(library_t *lib, song_t *song);
void song_log_delete(int song_id, char const *path);
int merge_warnings(song_t const *src, song_t const *dst,
    char warn[EDIT_WARNINGS][128]);

// src/library/file/same_files.c : files with the sound of another one
void same_file_add(library_t *lib, song_t *found, int song_id);
void same_files_free(library_t *lib);
song_t *same_file_video(library_t *lib, char const *id);
void same_file_delete(same_file_t *same);
int trash_file(char const *path);
void trash_purge(void);
void same_files_of(library_t *lib, song_t *song);

// src/library/videos : videos the songs come from
int source_video_id(char const *source, char *id);
int video_in_name(char const *path, char const *id);
int song_video_id(library_t *lib, song_t *song, char *id);
rejected_t *excluded_find(library_t *lib, char const *id);
rejected_t *excluded_add(library_t *lib, char const *id, char const *title);
void excluded_remove(library_t *lib, char const *id);
int song_exclude(app_t *app, song_t *song);
int excluded_count(library_t const *lib, int archived);
rejected_t *unavailable_find(library_t *lib, char const *id);
rejected_t *unavailable_add(library_t *lib, char const *id,
    char const *title, char const *reason);
void unavailable_remove(library_t *lib, char const *id);
int unavailable_count(library_t const *lib, int archived);
void dl_reason(char *out, size_t size, char const *detail);
int dl_reason_lasting(char const *detail);
void dlscene_unavailable(app_t *app);
void dlscene_unavailable_footer(app_t *app, float y);
song_t *song_by_video(library_t *lib, char const *id);
void video_alias_add(library_t *lib, char const *from, char const *to);
video_alias_t *video_alias_find(library_t *lib, char const *from);
void video_aliases_free(library_t *lib);
void db_parse_alias(library_t *lib, char **fields, int nb);
int db_save_aliases(library_t *lib);
void excluded_songs(library_t *lib);
rejected_t *rejected_find(library_t *lib, char const *id);
rejected_t *rejected_add(library_t *lib, char const *id, char const *title,
    int duration);
void rejected_remove(library_t *lib, char const *id);
int rejected_count(library_t const *lib, int archived);
source_t *source_get(library_t *lib, int playlist_id);
source_t *source_set(library_t *lib, int playlist_id, char const *url);
void source_remove(library_t *lib, int playlist_id);
int fprint_video_id(fprint_t const *fp, char *id);

// src/library/duplicates : songs present twice
void dup_clean(char const *in, char *out, int size);
int dup_has_word(char const *clean, char const *word);
int dup_version(char const *clean);
void dup_remove_noise(char *clean);
void dup_core(char const *title, char *core, char *prefix);
album_song_t *album_songs(library_t *lib);
int album_find(library_t *lib, album_t **list, album_song_t **run, int nb);
int album_add(library_t *lib, album_t **list, album_song_t **songs, int nb,
    int artist);
void albums_build(library_t *lib);
void albums_free(album_t *album);
album_t *album_by_id(library_t *lib, int id);
playlist_t *playlist_or_album(library_t *lib, int id);
album_info_t *album_info_find(library_t *lib, char const *core, int artist);
album_info_t *album_info_add(library_t *lib, char const *core, int artist);
int album_track_add(album_info_t *info, char const *video,
    char const *title);
void album_infos_free(library_t *lib);
void album_order(library_t *lib, album_t *list);
void album_fetch_poll(app_t *app);
void album_fetch_cancel(app_t *app);
int album_page_read(album_info_t *info, char *name, size_t size);
int album_next_read(char *browse, size_t size);
void db_parse_album_track(library_t *lib, char **fields, int nb);
int db_save_album_tracks(library_t *lib);
album_link_t *album_link_find(library_t *lib, album_t const *album,
    album_track_t const *track);
int album_link_set(library_t *lib, album_t const *album,
    album_track_t const *track, int song);
void album_link_remove(library_t *lib, album_t const *album,
    album_track_t const *track);
album_link_t *album_link_add(library_t *lib, char const *core, int artist);
void album_by_hand(library_t *lib, album_t *album);
void album_links_free(library_t *lib);
void db_parse_album_link(library_t *lib, char **fields, int nb);
int db_save_album_links(library_t *lib);
void dup_artists(library_t *lib, song_t const *song, char const *prefix,
    char *out);
int dup_artists_meet(char const *a, char const *b);
void dup_names(char *out, char const *names);
int dup_find(library_t *lib, dup_list_t *list);
int dup_group_pairs(dup_list_t *list);
void dup_group_remove(dup_group_t *group, int i);
unsigned char *envelope_compute(char const *path, int *nb);
int envelope_compare(envelope_t const *a, envelope_t const *b);
envelope_t *envelope_find(library_t *lib, char const *hash);
envelope_t *envelope_add(library_t *lib, char const *hash,
    unsigned char *data, int nb);
void envelopes_free(library_t *lib);
char const *song_hash(library_t *lib, song_t const *song);
envelope_t *song_envelope(library_t *lib, song_t const *song);
int not_dup_find(library_t *lib, song_t const *a, song_t const *b);
int not_dup_add(library_t *lib, int a, int b);
void not_dups_free(library_t *lib);

// src/library/artists
artist_t *artist_find(library_t *lib, char const *name);
artist_t *artist_get(library_t *lib, char const *name);
artist_t *artist_by_id(library_t *lib, int id);
int link_add(library_t *lib, int song_id, int artist_id, role_t role);
void links_remove_song(library_t *lib, int song_id);
void artists_from_source(library_t *lib, song_t *song);
void song_build_artists(library_t *lib, song_t *song);
long artist_listen_ms(library_t *lib, int artist_id);
char const *role_name(role_t role);
role_t role_from_name(char const *name);
int song_has_role(library_t *lib, int song_id, role_t role);
void artist_stats(library_t *lib, int artist_id, artist_stats_t *stats);
artist_part_t song_part(library_t *lib, link_t const *link);

// src/library/playlists
playlist_t *playlist_add(library_t *lib, int id, char const *name);
playlist_t *playlist_by_id(library_t *lib, int id);
void playlist_remove(library_t *lib, playlist_t *playlist);
int playlist_has_song(library_t *lib, playlist_t const *playlist,
    song_t const *song);
int playlist_toggle(library_t *lib, playlist_t *playlist, song_t *song);
int playlist_append(library_t *lib, playlist_t *playlist, song_t *song);
int playlists_append(library_t *lib, int const *ids, int nb, song_t *song);
sort_def_t const *sort_def(int key);
int sort_key_by_name(char const *name);
view_sort_t *sort_get(library_t *lib, int playlist_id);
void sort_set(library_t *lib, int playlist_id, sort_key_t key);
void sort_remove(library_t *lib, int playlist_id);
int song_matches(song_t const *song, char const *text);
int view_filter(song_t **view, int nb, char const *text);
int playlist_sorted_view(library_t *lib, playlist_t const *playlist,
    song_t **view);
int sort_set_custom(library_t *lib, view_sort_t *sort, song_t *const *view,
    int nb);
long custom_position(view_sort_t const *sort, song_t *const *custom,
    song_t const *song, int native);
int playlist_view(library_t *lib, playlist_t const *playlist,
    song_t **view);

// src/library/notes : where and when a song was found
note_t *note_find(library_t *lib, song_t const *song);
int note_put(library_t *lib, int song, char const *found, char const *date);
void note_set(library_t *lib, song_t *song, char const *found,
    char const *date);
void notes_remove(library_t *lib, int song);

// src/library/periods : stays of the songs in the playlists
period_t *period_add(library_t *lib, period_t const *model);
void period_remove(library_t *lib, period_t *period);
void periods_forget(library_t *lib, int playlist, int song);
void periods_sync(library_t *lib);
int song_ids(library_t *lib, song_t const *song, int *ids);
int id_among(int id, int const *ids, int nb);
period_t *period_current(library_t *lib, int playlist, song_t const *song);
void period_sum(library_t *lib, int playlist, song_t const *song,
    period_sum_t *sum);
void period_date(char *buf, long date);
song_t *takeout_song(library_t *lib, char const *id);
int takeout_line(char *line, char *id, long *date);
int takeout_import(library_t *lib, playlist_t *playlist, char const *path,
    int force, takeout_t *out);

// src/library/boards : rankings and their rules
board_t *board_add(library_t *lib, int id, char const *name);
board_t *board_by_id(library_t *lib, int id);
void board_seen_id(library_t *lib, int board_id);
void boards_sync_playlists(library_t *lib);
tie_order_t *tie_find(library_t *lib, int board, int kind);
int tie_append(library_t *lib, int board, int kind, int id);
int tie_set(library_t *lib, arena_t const *arena, int const *ids, int nb);
void ties_free(library_t *lib);
int board_general_create(library_t *lib);
void board_remove(library_t *lib, board_t *board);
int rule_add(board_t *board, int include, rule_type_t type, int target);
void rule_remove(board_t *board, rule_t *rule);
void rule_text(library_t *lib, rule_t const *rule, char *buf, int size);
char const *rule_type_name(rule_type_t type);
void rules_forget(library_t *lib, rule_type_t type, int target);
int board_has_song(library_t *lib, int board_id, song_t *song);

// src/library/likes : likes and the automatic playlists
int like_get(library_t *lib, elo_kind_t kind, int id);
int like_add(library_t *lib, elo_kind_t kind, int id, int value);
void like_set(library_t *lib, elo_kind_t kind, int id, int value);
void like_put(library_t *lib, elo_kind_t kind, int id, int value);
void likes_free(library_t *lib);
playlist_t *playlist_auto(library_t *lib, int value);
void likes_sync(library_t *lib);

// src/library/suggest : suggestions to clean a title
char const *suggest_rule_name(int rule);
int suggest_rule_find(char const *name);
void suggest_list(library_t *lib, song_t *song, char const *title,
    suggest_list_t *out);
int sug_noise_word(char const *word);
int sug_style_name(char const *name);
int sug_license_at(char const *text);
int sug_song_name(suggest_ctx_t const *ctx, char const *name, int any_known);
void sug_tidy(char *title);
void sug_cut(char const *title, int start, int end, char *out);
suggest_t *sug_add(suggest_ctx_t *ctx, suggest_rule_t rule,
    char const *removed, char const *title);
suggest_t *sug_push(suggest_ctx_t *ctx, suggest_rule_t rule, int start,
    int len);
void sug_prefix(suggest_ctx_t *ctx);
void sug_guess(suggest_ctx_t *ctx);
int suggest_is_guess(int rule);
void sug_credit(suggest_ctx_t *ctx, int const *where, char const *name,
    int role);
void sug_suffix(suggest_ctx_t *ctx);
void sug_hashtags(suggest_ctx_t *ctx);
void sug_prod(suggest_ctx_t *ctx);
void sug_groups(suggest_ctx_t *ctx);
void sug_remix(suggest_ctx_t *ctx, int const *group, char const *name,
    int len);
void sug_bare_feat(suggest_ctx_t *ctx);
int sug_main_len(char const *name, int len);
int suggest_state(library_t *lib, int song, suggest_t const *sug);
int suggest_state_add(library_t *lib, int song, suggest_t const *sug,
    int state);
void suggest_set_state(library_t *lib, int song, suggest_t const *sug,
    int state);
void suggest_states_free(library_t *lib);
void suggest_split_names(artist_role_t *roles, int *nb, char const *artist);
void suggest_apply_roles(artist_role_t *roles, int *nb, suggest_t const *sug);
int song_roles(library_t *lib, song_t const *song, artist_role_t *out);
int suggest_first(library_t *lib, song_t *song, char const *title,
    suggest_list_t *list);
int suggest_apply_song(library_t *lib, song_t *song);

// src/elo : ratings, without any display
int stat_exists(library_t const *lib, int stat);
int category_find(library_t const *lib, char const *name);
int stat_find(library_t const *lib, char const *name);
int stat_find_default(library_t const *lib, char const *name);
char const *category_name(library_t const *lib, int category);
char const *stat_name(library_t const *lib, int stat);
int category_rated(library_t const *lib, int category);
int category_random(library_t const *lib, int current);
category_def_t const *category_def(int stat);
int kind_find(char const *name);
char const *kind_name(elo_kind_t kind);
elo_t *elo_find(library_t *lib, arena_t const *arena, int subject);
elo_t *elo_get(library_t *lib, arena_t const *arena, int subject);
void elo_update(double *ratings, int const *battles);
void elo_history(library_t *lib, arena_t const *arena, history_t *out);
void history_free(history_t *history);
int battle_undo_left(arena_t const *arena, hist_t const *last);
int battle_undo(library_t *lib, arena_t const *arena, hist_t const *item);
void elo_battle(library_t *lib, arena_t const *arena, int winner,
    int loser);
void elo_clear(library_t *lib);
int elo_parse_reset(library_t *lib, char **fields, int nb);
void elo_reset(library_t *lib, arena_t const *arena, int all);
int rank_id(rank_t const *rank);
char const *rank_name(rank_t const *rank);
int subject_resolve(library_t *lib, elo_kind_t kind, int id);
void elo_score(library_t *lib, arena_t const *arena, rank_t *out);
int elo_pick_pair(library_t *lib, arena_t const *arena, pool_t *pool,
    rank_t *pair);
int pool_build(library_t *lib, arena_t const *arena, pool_t *pool);
int elo_mean_pool(library_t *lib, arena_t const *arena, pool_t *pool);

// src/data : save files
int tsv_read(char const *path, tsv_fn_t fn, library_t *lib);
FILE *tsv_create(char const *path, char const *columns);
int tsv_commit(FILE *file, char const *path);
void tsv_touch(char const *path, char const *columns);
void db_load_all(library_t *lib);
int db_save_all(library_t *lib);
void db_parse_song(library_t *lib, char **fields, int nb);
int db_save_songs(library_t *lib);
void db_parse_fprint(library_t *lib, char **fields, int nb);
void db_parse_artist(library_t *lib, char **fields, int nb);
void db_parse_link(library_t *lib, char **fields, int nb);
int db_save_tables(library_t *lib);
void db_merge(library_t *lib, song_t *scanned);
void db_migrate(library_t *lib);
void db_migrate_battles(void);
void db_parse_playlist(library_t *lib, char **fields, int nb);
void db_parse_playlist_song(library_t *lib, char **fields, int nb);
int db_save_playlists(library_t *lib);
void db_parse_note(library_t *lib, char **fields, int nb);
int db_save_notes(library_t *lib);
void db_parse_period(library_t *lib, char **fields, int nb);
int db_save_periods(library_t *lib);
void db_parse_sort(library_t *lib, char **fields, int nb);
void db_parse_custom(library_t *lib, char **fields, int nb);
int db_save_sorts(library_t *lib);
void db_parse_board(library_t *lib, char **fields, int nb);
void db_parse_rule(library_t *lib, char **fields, int nb);
int db_save_boards(library_t *lib);
void db_parse_rejected(library_t *lib, char **fields, int nb);
int db_save_rejected(library_t *lib);
void db_parse_source(library_t *lib, char **fields, int nb);
int db_save_sources(library_t *lib);
void db_parse_envelope(library_t *lib, char **fields, int nb);
void db_parse_loudness(library_t *lib, char **fields, int nb);
int db_save_loudness(library_t *lib);
void loudness_poll(app_t *app);
void loudness_cancel(app_t *app);
float loudness_gain(library_t *lib, song_t const *song);
int db_save_envelopes(library_t *lib);
void db_parse_not_dup(library_t *lib, char **fields, int nb);
int db_save_not_dups(library_t *lib);
void log_line(char const *path, char const *columns, char const *line);
void db_load_elo(library_t *lib);
void db_parse_tie(library_t *lib, char **fields, int nb);
int db_save_ties(library_t *lib);
void db_parse_like(library_t *lib, char **fields, int nb);
int db_save_likes(library_t *lib);
void db_parse_category(library_t *lib, char **fields, int nb);
int db_save_categories(library_t *lib);
void db_parse_manual(library_t *lib, char **fields, int nb);
void db_parse_board_flaw(library_t *lib, char **fields, int nb);
int db_save_board_flaws(library_t *lib);
int db_save_manual(library_t *lib);
void db_parse_tournament(library_t *lib, char **fields, int nb);
void db_parse_tournament_player(library_t *lib, char **fields, int nb);
void db_parse_tournament_game(library_t *lib, char **fields, int nb);
int db_save_tournaments(library_t *lib);
tournament_t *tournament_add(library_t *lib, int id, int first);
tournament_t *tournament_by_id(library_t *lib, int id);
void tournament_remove(library_t *lib, tournament_t *tour);
int tournament_player_add(tournament_t *tour, int id, entry_t entry,
    int region);
int tournament_board(tournament_t const *tour);
char const *seeding_key(int seeding);
int seeding_find(char const *key);
char const *entry_name(entry_t entry);
char const *entry_key(entry_t entry);
entry_t entry_by_key(char const *key);
int tournament_game_add(tournament_t *tour, tgame_t const *game);
void db_parse_tournament_phase(library_t *lib, char **fields, int nb);
void db_parse_tournament_phase_player(library_t *lib, char **fields,
    int nb);
void db_tournaments_loaded(library_t *lib);
void db_format_parse(format_t *fmt, char **fields, int nb);
void db_format_split(format_t *fmt, char **fields, int nb, int at);
void db_format_write(FILE *file, format_t const *fmt);
void db_parse_format(library_t *lib, char **fields, int nb);
int db_save_formats(library_t *lib);
void db_parse_plan(library_t *lib, char **fields, int nb);
void db_parse_plan_phase(library_t *lib, char **fields, int nb);
void db_parse_planned(library_t *lib, char **fields, int nb);
int db_save_planned(library_t *lib);
tplan_t const *tournament_plan(library_t const *lib,
    tournament_t const *tour);
int tournament_planned_left(tournament_t const *tour);
int db_save_plans(library_t *lib);
tplan_t const *plan_by_id(library_t const *lib, int id);
int plan_total(tplan_t const *plan);
int phase_outgoing(format_t const *fmt, int nb, int *exact);
int plan_sizes(tplan_t const *plan, int *players, int *exact);
int plan_phase_add(tplan_t *plan, format_t const *fmt, int entrants);
void plan_phase_drop(tplan_t *plan);
void plan_phase_remove(tplan_t *plan, int k);
void plan_phase_move(tplan_t *plan, int from, int place);
void tour_plan_press(app_t *app);
int tour_plan_release(app_t *app);
void tour_plan_drop(app_t *app, tplan_t *plan);
void tour_plan_drag_draw(app_t *app);
void tour_plan_drag_scroll(app_t *app);
int placement_set(plan_phase_t *ph, origin_t const *list, int nb);
void placement_order(plan_phase_t const *ph, origins_t *origins);
int placement_real(plan_phase_t const *ph, stage_t const *st,
    int const *entrants, int nb, origins_t *out);
int placement_expected(plan_phase_t const *ph, format_t const *before,
    int nb, origins_t *out);
int phase_blocks(format_t const *fmt, int nb);
int stage_origins(stage_t const *st, origin_t *list);
void origin_text(origin_t const *origin, int blocks, char *buf);
int one_outgoing(format_t const *fmt, int nb, int *exact);
int plan_copy(tplan_t *to, tplan_t const *from);
tplan_t *plan_add(library_t *lib, tplan_t const *plan);
void plan_remove(library_t *lib, tplan_t const *plan);
int tournament_plan_next(library_t *lib, tournament_t const *tour,
    format_t *fmt, int *players);
int format_builtin_count(void);
format_t const *format_builtin(int i);
int format_type_ready(format_type_t type);
char const *format_type_name(format_type_t type);
char const *format_type_key(format_type_t type);
format_type_t format_type_find(char const *key);
char const *tiebreak_name(int tie);
char const *tiebreak_key(int tie);
int tiebreak_find(char const *key);
int format_can_modulate(format_type_t type);
void format_resolve(format_t *fmt, int nb);
int format_playable(format_t const *fmt, int nb, char *why);
format_t const *format_by_id(library_t const *lib, int id);
format_t *format_add(library_t *lib, format_t const *fmt);
void format_remove(library_t *lib, format_t const *fmt);
int format_copy(format_t *dst, format_t const *src);
void format_clear(format_t *fmt);
int format_set(format_t *dst, format_t const *src);
int bracket_resize(format_t *fmt, int nb);
char const *custom_column_name(format_t const *fmt, int col, int lower);
int custom_name_column(format_t *fmt, int col, int lower, char const *name);
int format_same(format_t const *a, format_t const *b);
format_t const *format_named(library_t const *lib, char const *name);
format_t const *format_origin(library_t const *lib, format_t const *fmt);
char const *format_label(library_t const *lib, format_t const *fmt,
    char *buf);
void plan_phases_free(tplan_t *plan);
phase_t *tournament_phase_add(tournament_t *tour, format_t const *fmt,
    int const *players, int nb);
void tournament_phase_drop(tournament_t *tour);
int phase_has(phase_t const *ph, int id);
int tournament_waiting(tournament_t const *tour, int id);
int tournament_nb_waiting(tournament_t const *tour);
void tournament_legacy(tournament_t *tour);
int tournament_final(tournament_t const *tour, tfinal_t *out);
long tournament_prize_pool(tournament_t const *tour);
long tournament_prize(tournament_t const *tour, int place, int last);
void money_text(long amount, char *buf, size_t size);
int vrs_build(library_t *lib, elo_kind_t kind, vrs_t **out);
int vrs_build_span(library_t *lib, elo_kind_t kind, vrs_span_t const *span,
    vrs_t **out);
int vrs_tours_read(library_t *lib, elo_kind_t kind, vrs_span_t const *span,
    vrs_tour_t **out);
void vrs_tours_free(vrs_tour_t *tours, int nb);
int vrs_from_tours(vrs_tour_t const *tours, int nb, int whole, vrs_t **out);
int vrs_hist_read(library_t *lib, elo_kind_t kind, vrs_hist_t *hist);
void vrs_hist_free(vrs_hist_t *hist);
int vrs_day_place(vrs_hist_t const *hist, int day, int id);
int vrs_records(vrs_hist_t const *hist, rec_filter_t const *f,
    vrs_rec_t **out);
int vrs_duels(vrs_hist_t const *hist, rec_filter_t const *f, int id,
    vrs_rec_t **out);
int vrs_peak(library_t *lib, elo_kind_t kind, peak_by_t by, vrs_t **out);
vrs_t const *vrs_find(vrs_t const *vrs, int nb, int id);
void vrs_factors(vrs_work_t *work);
void vrs_head_to_head(vrs_work_t *work);
void vrs_sort_places(vrs_t *players, int nb);
int vrs_reserve(library_t *lib, elo_kind_t kind, vrs_t **vrs, int nb);
int vrs_invite(library_t *lib, vrs_invite_t *inv);
void vrs_mix(library_t *lib, arena_t const *arena, int weight, vrs_t *vrs,
    int nb);
void vrs_sort_mixed(vrs_t *vrs, int nb);
double tournament_sim_chance(library_t *lib, sim_t const *sim,
    int const *ids, int category);
int tournament_sim_game(library_t *lib, sim_t const *sim, stage_t *st,
    int index);
int tournament_sim_match(tournament_t const *tour, stage_t const *st,
    int index);
int tournament_phases_of(tournament_t const *tour, int *where, int first);
int stage_room(stage_t *st, int nb, int rounds);
void stage_free(stage_t *st);
int stage_index(stage_t const *st, int round, int match);
void stage_sort_games(tournament_t const *tour, stage_t *st);
void stage_settle(tournament_t const *tour, stage_t *st, int index);
int stage_build(tournament_t const *tour, int phase, stage_t *st);
int stage_play(tournament_t const *tour, phase_t const *ph, stage_t *st);
int split_count(format_t const *fmt, int nb);
void split_resolve(format_t *fmt, int nb);
void split_text(format_t const *fmt, int nb, char *buf);
void split_name(stage_t const *st, int part, char *buf);
void split_round_name(stage_t const *st, int index, char *buf);
int split_next(stage_t const *st);
int split_build(tournament_t const *tour, phase_t const *ph, stage_t *st);
int snake_group(int i, int groups);
void stage_players(stage_t *st, phase_t const *ph);
void stage_sort_rank(stage_t *st);
int stage_playable(stage_t const *st, int index);
int stage_hidden(stage_t const *st, int index);
int stage_next(stage_t const *st);
int stage_part(stage_t const *st, int index);
int stage_parts(stage_t const *st, int *out);
void stage_part_name(stage_t const *st, int part, char *buf);
int stage_next_part(stage_t const *st, int part);
int stage_part_follow(stage_t const *st, int part);
void stage_round_name(stage_t const *st, int index, char *buf);
void stage_column_name(stage_t const *st, int col, int lower, char *buf);
void place_text(tplace_t const *p, char *buf);
void seed_places(int size, int *places);
int elim_last_round(stage_t const *st);
int qualify_step(format_type_t type, int qualify, int step);
int custom_qualifies(format_t const *fmt, int const *place, int out,
    int first);
int custom_qualified_places(format_t const *fmt, int const *place);
void stage_qualified(stage_t *st);
float single_center(int rounds, int round, int match);
int single_build(tournament_t const *tour, phase_t const *ph, stage_t *st);
int custom_build(tournament_t const *tour, phase_t const *ph, stage_t *st);
void custom_layout(stage_t *st);
int custom_places(format_t const *fmt, int *place);
int *custom_places_new(format_t const *fmt);
int custom_seeds(format_t const *fmt);
void custom_round_name(format_t const *fmt, int col, int lower, char *buf);
int custom_from_single(format_t *fmt, int size, int third);
int custom_from_double(format_t *fmt, int size, int reset);
int custom_hybrid_ok(int upper, int low, int cross);
int custom_from_hybrid(format_t *fmt, int upper, int low, int const *end);
int double_both(stage_t const *st);
int double_upper_feed(int size, int j, int k);
int custom_add(format_t *fmt, int col, int lower);
int custom_bo(format_t const *fmt);
void custom_set_bo(format_t *fmt, int bo);
int custom_set_lower(format_t *fmt, int i, int lower);
int custom_lowers(format_t const *fmt);
void stage_add_lower(stage_t *st, int k);
int stage_block_at(stage_t const *st, float y);
int custom_multi_least(int losses);
int custom_sort(format_t *fmt);
int custom_from_multi(format_t *fmt, int size, int losses, int reset);
void custom_used(format_t const *fmt, char *used);
int custom_lower_round(format_t *fmt, int level);
int custom_group_lower(format_t *fmt, int lower);
void custom_drop_lower(format_t *fmt, int col, int lower);
void custom_remove(format_t *fmt, int i);
int custom_move(format_t *fmt, int i, int step, int col);
int custom_group_count(format_t const *fmt);
void custom_group_clear(format_t *fmt);
void custom_group_remove(format_t *fmt);
int custom_group_shift(format_t *fmt, int step);
void custom_link(format_t *fmt, int i, int s, source_kind_t kind,
    int value);
void custom_drop_column(format_t *fmt, int col);
int custom_column_size(format_t const *fmt, int col);
int custom_lower_size(format_t const *fmt, int col, int lower);
int custom_problem(format_t const *fmt, char *buf);
void single_round_name(stage_t const *st, int round, int match, char *buf);
int double_build(tournament_t const *tour, phase_t const *ph, stage_t *st);
int stage_grow(void **array, int *cap, int need, size_t size);
int groups_build(tournament_t const *tour, phase_t const *ph, stage_t *st);
void groups_round_name(stage_t const *st, int index, char *buf);
void group_name(int group, char *buf);
void stage_tally(stage_t *st, int from, int to);
void stage_rank_block(stage_t *st, int *seeds, int nb, int const *range);
void tour_groups_draw(app_t *app);
int tour_qualified_column(stage_t const *st, int col, int lower);
void tour_qualified_draw(app_t *app, int links);
void tour_swiss_draw(app_t *app);
void tour_table(app_t *app, stage_t const *st, int const *at, float y);
int swiss_build(tournament_t const *tour, phase_t const *ph, stage_t *st);
int swiss_pairs(stage_t const *st, int round, int *out);
int swiss_standings(stage_t *st);
void swiss_round_name(stage_t const *st, int index, char *buf);
void swiss_info(format_t const *fmt, int part, char *buf);
void swiss_set_match(stage_t *st, phase_t const *ph, int const *at,
    int const *seeds);
float swiss_place_round(stage_t *st, int round);
int swiss_met_before(stage_t const *st, int a, int b, int round);
void swiss_bilan_play(tournament_t const *tour, phase_t const *ph,
    stage_t *st);
void stage_tag_name(stage_t const *st, int index, char *buf);
void double_round_name(stage_t const *st, int round, char *buf);
char const *tier_name(int tier);
char const *tier_prefix(int tier);
double tier_luck(void);
int tier_pick(int tier, int const *size, double const *luck, char *out);
int tournament_flaw(library_t *lib, tournament_t const *tour, int category);
int tournament_match_games(tournament_t const *tour, stage_t const *st,
    int index, int *out);
int tournament_left_categories(library_t const *lib,
    tournament_t const *tour, stage_t const *st, int index, int *out);
int tournament_in_pool(library_t const *lib, tournament_t const *tour,
    int category);
int tournament_category(library_t const *lib, tournament_t const *tour,
    stage_t const *st, int index);
int tournament_vote(library_t *lib, tournament_t *tour, stage_t *st,
    int const *game_at);
int tournament_can_undo(tournament_t const *tour, int phase);
int tournament_undo(library_t *lib, tournament_t *tour, stage_t *st);
void category_opts_default(library_t *lib);
void category_set_desc(library_t *lib, int stat, char const *text);
int category_name_free(library_t const *lib, char const *name, int except);
int category_add(library_t *lib, char const *name, char const *desc,
    int flaw);
int category_rename(library_t *lib, int cat, char const *name);
int category_remove(library_t *lib, int cat);
void category_shift(library_t *lib, int cat);
void category_drop_gone(library_t *lib);
void category_merge_battles(library_t *lib, int src, int dest, int move);
int category_after_remove(int category, int cat);
void db_category_rename(char const *old, char const *name);
void db_category_copy(char const *old, char const *name);
int category_merged(library_t *lib, char **fields, int nb);
int stat_at(library_t const *lib, int i);
void category_place(library_t *lib, int stat, int pos);
void category_read_order(library_t *lib, int stat);
void category_order_remove(library_t *lib, int cat);
void category_merge_logs(library_t *lib);
void manual_set(library_t *lib, int song_id, int stat, int value);
int manual_get(library_t *lib, song_t *song, int stat);
void manual_forget(library_t *lib, int song_id);
int category_flaw(library_t *lib, int board, int stat);
void board_flaw_set(library_t *lib, int board, int stat, int flaw);
void board_flaws_remove_cat(library_t *lib, int stat);
void board_flaws_free(library_t *lib);
void db_parse_excluded(library_t *lib, char **fields, int nb);
int db_save_excluded(library_t *lib);
void db_parse_unavailable(library_t *lib, char **fields, int nb);
int db_save_unavailable(library_t *lib);
void db_parse_suggestion(library_t *lib, char **fields, int nb);
void db_parse_setting(library_t *lib, char **fields, int nb);
void db_load_settings(library_t *lib);
int db_save_settings(library_t *lib);
int db_save_suggestions(library_t *lib);
int db_save_elo(library_t *lib);
void battle_record(library_t *lib, arena_t const *arena,
    rank_t const *winner, rank_t const *loser);

// src/utils
int utf8_encode(char *out, unsigned int code);
sfUint32 *utf8_to_utf32(char const *str);
void utf8_cut(char *buf, char const *text, size_t max);
char *str_lower(char const *str);
char *str_or_null(char const *str);
int str_contains(char const *hay, char const *needle);
int split_tab(char *line, char **fields, int max);
void str_trim(char *str);
int text_input(app_t *app, char *buf, sfUint32 code);
int text_input_n(app_t *app, char *buf, size_t size, sfUint32 code);
size_t utf8_prev(char const *str, size_t pos);
size_t utf8_next(char const *str, size_t pos);
int utf8_count(char const *str, size_t bytes);
caret_t *caret_of(app_t *app, char *buf);
int caret_insert(app_t *app, char *buf, size_t size, sfUint32 code);
long caret_now_ms(void);
void caret_selection(caret_t const *caret, size_t *from, size_t *to);
int caret_erase_selection(app_t *app, char *buf);
size_t caret_word(char const *buf, size_t pos, int step);
float field_part_x(app_t *app, char const *value, size_t first, int index);
void field_select_click(app_t *app, float const *rect, char *value,
    int focused);
void field_select_drag(app_t *app, float const *rect, char *value);
void field_select_draw(app_t *app, float const *rect, char const *value,
    size_t first);
int caret_erase(app_t *app, char *buf, int forward);
int caret_key(app_t *app, sfEvent const *event);
char **stwa_delimiter(char const *str, char const *delim, int didx,
    int empty);
void str_array_free(char **arr);
void format_time(char *buf, size_t size, long ms);

#endif
