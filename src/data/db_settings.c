/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** reads and writes settings.tsv: the settings of the application, one
** per line (name, value); an unknown name is ignored
** (help, dup_remove, shuffle, repeat, volume_db, mute, ellipsis, dark,
** action_key: see settings_t; next_song: see db_parse_setting)
*/

#include "mp3player.h"

/*
** the settings of the player bar
*/
static void parse_player(library_t *lib, char const *key, int value)
{
    if (strcmp(key, "shuffle") == 0)
        lib->settings.shuffle = value != 0;
    if (strcmp(key, "repeat") == 0 && value >= 0)
        lib->settings.repeat = value % 3;
    if (strcmp(key, "volume") == 0 && value >= 0)
        lib->settings.volume = player_volume_from_linear(value);
    if (strcmp(key, "volume_db") == 0 && value >= 0)
        lib->settings.volume = value > 100 ? 100 : value;
    if (strcmp(key, "mute") == 0)
        lib->settings.mute = value != 0;
}

/*
** next_song: first id never given (an id of a forgotten song is never
** given again, see song_forget.c)
*/
void db_parse_setting(library_t *lib, char **fields, int nb)
{
    int value = 0;

    if (nb != 2)
        return;
    value = atoi(fields[1]);
    if (strcmp(fields[0], "help") == 0)
        lib->settings.help = value != 0;
    if (strcmp(fields[0], "dup_remove") == 0)
        lib->settings.dup_remove = value != 0;
    if (strcmp(fields[0], "ellipsis") == 0)
        lib->settings.ellipsis = value != 0;
    if (strcmp(fields[0], "dark") == 0)
        lib->settings.dark = value != 0;
    if (strcmp(fields[0], "battle_match") == 0)
        lib->settings.battle_match = value != 0;
    if (strcmp(fields[0], "battle_random") == 0)
        lib->settings.battle_random = value != 0;
    if (strcmp(fields[0], "sim_base") == 0 && value >= 0
        && value < NB_SIM_BASES)
        lib->settings.sim_base = value;
    if (strcmp(fields[0], "sim_scope") == 0 && value >= 0
        && value <= SIM_TOURNEY)
        lib->settings.sim_scope = value;
    if (strcmp(fields[0], "vrs_mixed") == 0)
        lib->settings.vrs_mixed = value != 0;
    if (strcmp(fields[0], "mix_weight") == 0 && value >= 0 && value <= 100)
        lib->settings.mix_weight = value;
    if (strcmp(fields[0], "vrs_reserve") == 0 && value >= 0)
        lib->settings.vrs_reserve = value;
    if (strcmp(fields[0], "arena_board") == 0)
        lib->settings.arena_board = value;
    if (strcmp(fields[0], "links_ordered") == 0)
        lib->settings.links_ordered = value != 0;
    if (strcmp(fields[0], "periods_started") == 0)
        lib->settings.periods_started = value != 0;
    if (strcmp(fields[0], "bracket_lines") == 0)
        lib->settings.bracket_lines = value != 0;
    if (strcmp(fields[0], "bracket_grid") == 0)
        lib->settings.bracket_grid = value != 0;
    for (int i = 0; i < NB_SHORTCUTS; i++)
        if (strcmp(fields[0], shortcut_get(i)->key) == 0 && value >= 0
            && value < sfKeyCount)
            lib->settings.keys[i] = value;
    if (strcmp(fields[0], "next_song") == 0 && value > lib->next_song)
        lib->next_song = value;
    if (strcmp(fields[0], "next_artist") == 0 && value > lib->next_artist)
        lib->next_artist = value;
    parse_player(lib, fields[0], value);
}

/*
** the values used when settings.tsv does not give them
*/
void db_load_settings(library_t *lib)
{
    lib->settings.help = 1;
    lib->settings.volume = 100;
    lib->settings.ellipsis = 1;
    for (int i = 0; i < NB_SHORTCUTS; i++)
        lib->settings.keys[i] = shortcut_get(i)->code;
    lib->settings.sim_scope = SIM_UPTO;
    lib->settings.mix_weight = 50;
    lib->settings.bracket_grid = 1;
    lib->settings.bracket_lines = 1;
    tsv_read(SETTINGS_DB, &db_parse_setting, lib);
}

int db_save_settings(library_t *lib)
{
    FILE *file = tsv_create(SETTINGS_DB, SETTINGS_COLUMNS);

    if (!file)
        return 84;
    fprintf(file, "help\t%d\n", lib->settings.help);
    fprintf(file, "dup_remove\t%d\n", lib->settings.dup_remove);
    fprintf(file, "shuffle\t%d\n", lib->settings.shuffle);
    fprintf(file, "repeat\t%d\n", lib->settings.repeat);
    fprintf(file, "volume_db\t%d\n", lib->settings.volume);
    fprintf(file, "mute\t%d\n", lib->settings.mute);
    fprintf(file, "ellipsis\t%d\n", lib->settings.ellipsis);
    fprintf(file, "dark\t%d\n", lib->settings.dark);
    fprintf(file, "next_song\t%d\n", lib->next_song);
    fprintf(file, "next_artist\t%d\n", lib->next_artist);
    fprintf(file, "battle_match\t%d\n", lib->settings.battle_match);
    fprintf(file, "battle_random\t%d\n", lib->settings.battle_random);
    fprintf(file, "sim_base\t%d\n", lib->settings.sim_base);
    fprintf(file, "sim_scope\t%d\n", lib->settings.sim_scope);
    fprintf(file, "vrs_mixed\t%d\n", lib->settings.vrs_mixed);
    fprintf(file, "mix_weight\t%d\n", lib->settings.mix_weight);
    fprintf(file, "vrs_reserve\t%d\n", lib->settings.vrs_reserve);
    fprintf(file, "arena_board\t%d\n", lib->settings.arena_board);
    fprintf(file, "links_ordered\t%d\n", lib->settings.links_ordered);
    fprintf(file, "periods_started\t%d\n", lib->settings.periods_started);
    for (int i = 0; i < NB_SHORTCUTS; i++)
        fprintf(file, "%s\t%d\n", shortcut_get(i)->key,
            lib->settings.keys[i]);
    fprintf(file, "bracket_grid\t%d\n", lib->settings.bracket_grid);
    fprintf(file, "bracket_lines\t%d\n", lib->settings.bracket_lines);
    return tsv_commit(file, SETTINGS_DB);
}
