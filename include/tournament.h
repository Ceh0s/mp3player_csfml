/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** tournaments between songs or artists: settings, players in the order
** of the seeds, phases (each with its own format, chosen in the list of
** the formats) and games voted; a phase is never saved, it is played
** again from its players and its games
*/

#ifndef TOURNAMENT_H_
    #define TOURNAMENT_H_

    #include "elo.h"

    /* TBD : not known yet, BYE : no one */
    #define TOURNEY_NAME 128
    #define TOURNEY_TBD -1
    #define TOURNEY_BYE -2
    #define FORMAT_TIES 4
    #define GROUP_MAX 32
    /* room over a part of a phase cut into several ones, and under it */
    #define SPLIT_HEAD 84
    #define SPLIT_MIN 4
    #define SPLIT_GAP 40
    #define SWISS_MAX 16
    /* players of a bracket made by "Partir de..." */
    #define BRACKET_GEN_MAX 4096
    #define COLUMN_NAME 48
    /* lower brackets of a free bracket at most */
    #define LOWER_MAX 8
    #define VRS_PRIZE_PER_PLAYER 1000
    /* source of a tournament whose players come from the VRS (never the
    id of a ranking), region of a player who came in by no region */
    #define BOARD_VRS -1000000
    #define REGION_NONE -1000001
    #define MAX_REGIONS 32
    /* what the simulation draws the games by */
    #define SIM_CATEGORIES 0
    #define SIM_VRS 1
    #define SIM_BOTH 2
    #define SIM_MIXED 3
    #define NB_SIM_BASES 4
    /* seeding of a tournament by the mixed ranking (0 random, 1 Elo, 2 VRS) */
    #define SEED_MIXED 3
    /* VRS (vrs.c): the VRS_FULL last tournaments count in full, then less
    and less until the VRS_WINDOW-th; the VRS_TOP best results of each
    factor are summed, then divided by those of the VRS_NORM-th player */
    #define VRS_FULL 3
    #define VRS_WINDOW 12
    #define VRS_TOP 10
    #define VRS_NORM 5
    /* peak ranking: the lead is counted over the VRS_RIVALS best others */
    #define VRS_RIVALS 5
    #define VRS_K 32.0
    #define VRS_LOW 400.0
    #define VRS_SPAN 1600.0

/*
** kinds of phases (FMT_SINGLE : single elimination)
*/
typedef enum format_type_e {
    FMT_SINGLE,
    FMT_DOUBLE,
    FMT_GROUPS,
    FMT_SWISS,
    FMT_CUSTOM,
    NB_FORMAT_TYPES
} format_type_t;

/*
** where a side of a match of a free bracket comes from: a seed (value =
** its number, from 1), the winner or the loser of an earlier match
** (value = its index), or nothing yet
*/
typedef enum source_kind_e {
    SRC_NONE,
    SRC_SEED,
    SRC_WIN,
    SRC_LOSE
} source_kind_t;

/*
** a match of a free bracket: its column, its games (bo), the source of
** each side; place[0] / place[1] : place given by hand to its winner /
** loser when they go nowhere after it (0 = the automatic one); cond :
** an earlier match, it is played only if the side 2 of that one wins it
** (a reset of the grand final), else it counts as won by its side 1;
** -1 = always played; y : middle of its box placed by hand (0 = given
** by the matches it comes from; counted from the top of its block);
** lower : 0 in the upper bracket, else the number of its lower bracket (a
** loser of the lower bracket k may fall into the k + 1), each drawn under
** the one before (in a column the matches are in the order of the brackets); grouped : in the zone chosen in the
** editor (custom_group.c, never saved); pass : 1 if its loser, going
** nowhere after it, is qualified for the next phase
*/
typedef struct bmatch_s {
    int col;
    int bo;
    source_kind_t kind[2];
    int value[2];
    int place[2];
    int cond;
    int y;
    int lower;
    int grouped;
    int pass;
} bmatch_t;

/*
** names given to a column of a free bracket: text over its upper part
** ("" = "Tour n"), low[k - 1] over its lower bracket k ("" = "Bas : Tour
** n", "Bas 2 : Tour n")
*/
typedef struct colname_s {
    char text[COLUMN_NAME];
    char low[LOWER_MAX][COLUMN_NAME];
} colname_t;

/*
** how a player got into a tournament (ENTRY_INVITED : chosen by hand,
** ENTRY_VRS : by its place in the VRS, maybe in the quota of a region)
*/
typedef enum entry_e {
    ENTRY_INVITED,
    ENTRY_VRS,
    NB_ENTRIES
} entry_t;

/*
** rules deciding between players with the same record (groups, swiss)
*/
typedef enum tiebreak_e {
    TIE_NONE,
    TIE_WINS,
    TIE_H2H,
    TIE_BUCHHOLZ,
    TIE_GAMES,
    TIE_SEED,
    NB_TIEBREAKS
} tiebreak_t;

/*
** a format of phase: the built-in ones (id <= 0) and those of the author
** (id > 0, tournament_formats.tsv); a phase keeps a copy of it
** bo : games of a match, bo_final : of the final (elimination) or of a
** match that qualifies or eliminates (swiss)
** third : match for the third place, reset : grand final played again
** if the player from the lower bracket wins it (double elimination)
** group_size / nb_groups / advance : groups (the size is kept when it is
** modulable, else their number), qualified of each group
** wins / losses : swiss, to be qualified or out (from the number of
** players when it is modulable)
** ties : tie-breakers in their order (TIE_NONE after the last)
** nb_cols / matches : free bracket (FMT_CUSTOM), its matches sorted by
** column then from the top: a source is always an earlier match;
** names / nb_names : names of its first columns (the others are "Tour
** n"); matches and names are allocated, each format keeping them has its
** own copy (format_copy.c), NULL for the other types
** pairing : swiss, 0 a round paired once the one before is played, 1 each
** record paired as soon as its players are known (swiss_bilan.c)
** qualify : single or double elimination, the players it sends to the
** next phase (a power of 2, half by the upper bracket and half by the
** lower one; in a double elimination also 3, 6, 12... : a third won its
** last upper match, a third lost it, a third came by the lower bracket);
** 0 or 1 : played until its winner
** split : swiss and eliminations, players at most: beyond it the phase is
** cut into several ones side by side (stage_split.c); 0 = no limit
*/
typedef struct format_s {
    int id;
    char name[TOURNEY_NAME];
    format_type_t type;
    int bo;
    int bo_final;
    int third;
    int reset;
    int group_size;
    int nb_groups;
    int advance;
    int wins;
    int losses;
    int modulable;
    int ties[FORMAT_TIES];
    struct format_s *next;
    int nb_cols;
    int nb_matches;
    bmatch_t *matches;
    colname_t *names;
    int nb_names;
    int pairing;
    int qualify;
    int split;
} format_t;

/*
** what gives the seeds of a planned phase: the standings of the phase
** before, its results by group (A1 B1 C1 A2 B2...) or a list made by hand
*/
typedef enum placement_e {
    PLACE_RANK,
    PLACE_GROUP,
    PLACE_HAND,
    NB_PLACEMENTS
} placement_t;

/*
** where a player of a phase comes from (placement.c): from = the block of
** the phase before (its group or its part, 0 if it is not cut) and pos =
** its line in it (from 1, the qualified ones first), or ORIGIN_ENTRANT (pos : among
** those who come in), or ORIGIN_ANY (not known before it is played);
** id : the player, TOURNEY_TBD before the phase is played
*/
    #define ORIGIN_ENTRANT -1
    #define ORIGIN_ANY -2

typedef struct origin_s {
    int from;
    int pos;
    int id;
} origin_t;

/*
** origins of the players of a phase in the order of its seeds (list
** allocated); blocks : groups or parts of the phase before
*/
typedef struct origins_s {
    origin_t *list;
    int nb;
    int blocks;
} origins_t;

/*
** a template of tournament: its phases in their order, each with a copy
** of its format and the players who come in at it (entrants : the
** lowest seeds waiting, like the invited ones of a Major); id > 0
** tier : of the phase, for the players drawn by "Selon le tier" (a
** qualifier of a lower tier), 0 = that of the tournament
** placement : what gives its seeds, hand : their list when it was made by
** hand (allocated, its ids unused)
*/
typedef struct plan_phase_s {
    format_t fmt;
    int entrants;
    int tier;
    placement_t placement;
    origin_t *hand;
    int nb_hand;
} plan_phase_t;

typedef struct tplan_s {
    int id;
    char name[TOURNEY_NAME];
    plan_phase_t *phases;
    int nb_phases;
    struct tplan_s *next;
} tplan_t;

/*
** a phase of a tournament: its format and its players (raw ids, seed 1
** first)
*/
typedef struct phase_s {
    format_t fmt;
    int *players;
    int nb_players;
} phase_t;

/*
** a game of a match, voted in a category ("Tout confondu" if not
** drawn), kept by its name (the indices move when one is removed)
** phase, round and match find its match (see stage_t)
** winner / loser : raw ids of songs or artists; sim : 1 if it was
** drawn by the simulation (tournament_sim.c)
*/
typedef struct tgame_s {
    long date;
    int phase;
    int round;
    int match;
    char category[CAT_NAME_LEN];
    int winner;
    int loser;
    int sim;
} tgame_t;

/*
** board : ranking the players came from (a playlist: its auto ranking),
** BOARD_VRS for the VRS (tournament_board gives the general ranking)
** drawn : 1 if the category of each game is drawn in the pool (the
** categories of the total when it is empty), 0 = always "Tout confondu"
** seeding : 1 by the Elo of the category named seed_cat, 0 at random,
** 2 by the VRS points
** players : raw ids, seed 1 first; one in no phase waits for a later one
** entry : how each of them got in (entry_t, in the order of players),
** region : the ranking of its quota (REGION_NONE if none)
** legacy : read from an old line (one phase, given all the players)
** plan : id of its template (tplan_t), 0 if none: its next phases are
** prefilled
** prize : prize pool in $ shared by the places (tournament_prize.c), -1 =
** the default one (VRS_PRIZE_PER_PLAYER by player)
** tier : 0 = none, 1 to NB_TOUR_TIERS = S, A, B, C, D (tournament_tier.c)
** planned : its own phases planned at its creation (a copy of its template,
** or set by hand; its id and name unused), none = those of the template
** plan (tournaments made before)
*/
typedef struct tournament_s {
    int id;
    char name[TOURNEY_NAME];
    elo_kind_t kind;
    int board;
    int drawn;
    char pool[MAX_CATEGORIES][CAT_NAME_LEN];
    int nb_pool;
    int seeding;
    char seed_cat[CAT_NAME_LEN];
    long created;
    int *players;
    char *entry;
    int *region;
    int nb_players;
    phase_t *phases;
    int nb_phases;
    tgame_t *games;
    int nb_games;
    int size_games;
    int legacy;
    int plan;
    long prize;
    int tier;
    tplan_t planned;
    struct tournament_s *next;
} tournament_t;

/*
** a tier of tournament: its letter, the band of the ranking it invites
** (parts of it, 0 = its top, 1 = its bottom)
*/
    #define NB_TOUR_TIERS 5
    /* the players in the VRS come before the others in the draw of a tier */
    #define TIER_VRS_FIRST 1000000.0

/*
** parts of a phase simulated on their own (stage_part.c)
*/
    #define PART_ALL -1
    #define PART_UPPER 1
    /* the lower bracket k of a free one: PART_LOWER + k - 1 */
    #define PART_LOWER 2
    #define TIER_QUICK 16

typedef struct tour_tier_s {
    char const *name;
    double low;
    double high;
} tour_tier_t;

/*
** ids : TOURNEY_TBD, TOURNEY_BYE or a raw id; seeds : their index in the
** players of the phase (-1 = none); winner : -1, 0 or 1
** round / match : keys of its games; need : games to win it
** col / y : column of the view and middle of the box from its top
** from : matches drawn linked to it (-1 = none); tag : 1 if its name is
** written over it (third place, first match of a record in swiss);
** real : players that may really come to it (double elimination); skip :
** not played nor drawn; record : wins and losses of its first player
** before its round (swiss); lane : of the vertical of the line to each
** side, 0 the nearest to it (free bracket), crowded : 1 if that line
** goes through the box of another match (free bracket); part : its part
** in a phase cut into several ones (stage_split.c); out_col : column of
** the box of its winner when it goes to the next phase, 0 if none
** (stage_qualified.c), out_both : 1 if its loser goes there too, 2 if it is
** its loser only
*/
typedef struct tmatch_s {
    int ids[2];
    int seeds[2];
    int wins[2];
    int winner;
    int round;
    int match;
    int need;
    int col;
    float y;
    int from[2];
    int tag;
    int real;
    int skip;
    int record[2];
    int lane[2];
    int crowded[2];
    int part;
    int out_col;
    int out_both;
} tmatch_t;

/*
** standing of a player in a phase: places place to last (ex aequo when
** they differ), its record (games : won - lost), out : 1 eliminated,
** 2 qualified, 0 still playing; group : its group (groups)
*/
typedef struct tplace_s {
    int id;
    int seed;
    int place;
    int last;
    int wins;
    int losses;
    int games;
    int buchholz;
    int out;
    int group;
} tplace_t;

/*
** a player in the final standings of a tournament: seed (0 = the first),
** places place to last (0 = not known yet), phase where it plays or
** stopped (-1 : it waits for a later one), out : 1 out, 2 winner of its
** last phase, 0 still playing
*/
typedef struct tfinal_s {
    int id;
    int seed;
    int place;
    int last;
    int phase;
    int out;
} tfinal_t;

/*
** a group of a phase in groups: its members are places[first .. first +
** nb) (indices of seeds, in the order of its standings), drawn from top
** on height pixels
*/
typedef struct tgroup_s {
    int first;
    int nb;
    float top;
    float height;
} tgroup_t;

/*
** a phase played again: fmt resolved for its players
** m : its matches, round after round; base[r] = index of the first match
** of the round r, base[nb_rounds] = nb (all of them)
** size / rounds : players rounded up to a power of 2 and rounds of an
** elimination; cols : columns of its matches, view_cols : with the boxes
** of its qualified players, height : of its content
** follows : 1 if another phase is launched or planned after it
** places : seed at each place of the first round; the games of m[i] are
** games[order[first[i]]] to games[order[first[i + 1] - 1]]
** rank : standings, in their order; done : 1 when every match is played
** met : match of each seed in each round (swiss: met[seed * rounds + r],
** -1 none)
** parts / nb_parts : a phase cut into several ones (stage_split.c), each
** built on its own then copied in m; in a part, offset / round0 /
** first_seed : its first match, round and seed (in places) in the whole
** phase, top : of its titles
** the arrays are kept from one build to the next (cap...)
*/
typedef struct stage_s {
    format_t fmt;
    int phase;
    int nb_players;
    int size;
    int rounds;
    tmatch_t *m;
    int nb;
    int cap;
    int *base;
    int nb_rounds;
    int cap_base;
    int *places;
    int cap_places;
    int *first;
    int cap_first;
    int *order;
    int cap_games;
    tplace_t *rank;
    int cap_rank;
    int cols;
    int view_cols;
    int follows;
    float height;
    float lower_y[LOWER_MAX + 1];
    tgroup_t *groups;
    int nb_groups;
    int cap_groups;
    int *met;
    int cap_met;
    int done;
    struct stage_s *parts;
    int nb_parts;
    int cap_parts;
    int offset;
    int round0;
    int first_seed;
    float top;
} stage_t;

/*
** a player of the VRS (Valve Regional Standings, adapted): id resolved;
** offered : its prize money (bounty offered), collected : the bounty
** offered by the players it beat, network : the players it beat, each
** from 0 to 1; seed = VRS_LOW + VRS_SPAN * their mean, points : after
** the matches replayed from it (head to head); place shared by the same
** rounded points; elo : its rating in the arena of the mixed ranking (-1
** without a battle), mixed : its mixed score from 0 to 100 (vrs_mixed.c)
** peak_tour / place_tour : in the peak ranking (vrs_peak.c), points and
** place are the best ones reached, after these tournaments (ids); lead :
** points over the mean of the VRS_RIVALS best others that same day, peak : what it is sorted by
*/
typedef struct vrs_s {
    int id;
    double offered;
    double collected;
    double network;
    double seed;
    double points;
    int place;
    double elo;
    double mixed;
    int peak_tour;
    int place_tour;
    double lead;
    double peak;
} vrs_t;

/*
** what the peak ranking keeps the best of: points + lead, or one of them
*/
typedef enum peak_by_e {
    PEAK_BOTH,
    PEAK_POINTS,
    PEAK_LEAD
} peak_by_t;

/*
** which tournaments a VRS reads: those ended by until (0 = all of them),
** whole : 1 for every one of them in full (historical ranking), else the
** VRS_WINDOW last ones, less and less
*/
typedef struct vrs_span_s {
    long until;
    int whole;
} vrs_span_t;

/*
** invitations by the VRS (vrs_quotas.c): the wanted best players of
** vrs (sorted by points), shared between the regions (rankings) by
** their strength (their points, or their mixed scores if mixed is 1:
** vrs is then sorted by them); out: quotas of the regions, invited[i] and
** region_of[i] for each player of vrs (REGION_NONE if none)
*/
typedef struct vrs_invite_s {
    elo_kind_t kind;
    vrs_t const *vrs;
    int nb_vrs;
    int wanted;
    int mixed;
    int const *regions;
    int nb_regions;
    int quotas[MAX_REGIONS];
    char *invited;
    int *region_of;
} vrs_invite_t;

/*
** what a simulated game is drawn by: base (SIM_...), the VRS of the kind
** of the tournament (SIM_VRS, SIM_BOTH); board : the ranking its Elo are
** read in (tour_elo_board)
*/
typedef struct sim_s {
    tournament_t *tour;
    int base;
    int board;
    vrs_t const *vrs;
    int nb_vrs;
} sim_t;

/*
** a result kept while the VRS is built: a prize (a = player, value, b to
** order = its places) or a match (a = winner, b = loser, value = weight of its tournament, date;
** order : its place in the reading, to keep the order of equal dates)
*/
typedef struct vrs_entry_s {
    int a;
    int b;
    double value;
    long date;
    int order;
} vrs_entry_t;

/*
** a finished tournament read once for every VRS it counts in: the date
** of its last game, its prizes and its matches (ids resolved, not
** weighted yet)
*/
typedef struct vrs_tour_s {
    tournament_t const *tour;
    long end;
    vrs_entry_t *prizes;
    int nb_prizes;
    vrs_entry_t *matches;
    int nb_matches;
    int cap_matches;
} vrs_tour_t;

/*
** the VRS after a tournament (ended at end), its players sorted by id
*/
typedef struct vrs_day_s {
    long end;
    vrs_t *players;
    int nb;
} vrs_day_t;

/*
** every finished tournament of a kind (the most recent first), the VRS
** after each of them (days, oldest first); before[i] : day of the VRS
** known when the tournament i started, -1 if none (vrs_records.c)
*/
typedef struct vrs_hist_s {
    vrs_tour_t *tours;
    int nb_tours;
    int *before;
    vrs_day_t *days;
    int nb_days;
} vrs_hist_t;

/*
** what counts in the statistics: from / to : dates (0 = no limit), tier
** (0 = all of them), tours : ids of tournaments (NULL = all of them),
** versus : ids of the opponents (NULL = all of them), versus_top : only
** those in this top of the VRS when the tournament started (0 = all of
** them), top : the top whose time is counted
*/
typedef struct rec_filter_s {
    long from;
    long to;
    int tier;
    int const *tours;
    int nb_tours;
    int const *versus;
    int nb_versus;
    int versus_top;
    int top;
} rec_filter_t;

/*
** statistics of a player (or its matches against one opponent, last : date
** of the last one); won : tournaments won alone, top_time : seconds in
** the top, top_tours : tournaments after which it was in it, keys : what
** the list is sorted by, column after column (REC_KEYS : one per column)
*/
    #define REC_KEYS 6

typedef struct vrs_rec_s {
    int id;
    double prize;
    int won;
    int played;
    int wins;
    int losses;
    long top_time;
    int top_tours;
    long last;
    double keys[REC_KEYS];
} vrs_rec_t;

/*
** the VRS being built: its players (by id), the prizes and the matches
** of the tournaments of the window
*/
typedef struct vrs_work_s {
    vrs_t *players;
    int nb;
    vrs_entry_t *prizes;
    int nb_prizes;
    vrs_entry_t *matches;
    int nb_matches;
} vrs_work_t;

#endif
