/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** tournaments between songs or artists (single elimination for now):
** settings, players in the order of the seeds and games voted; the
** bracket is never saved, it is played again from the games
*/

#ifndef TOURNAMENT_H_
    #define TOURNAMENT_H_

    #include "elo.h"

    /* TBD : not known yet, BYE : no one */
    #define TOURNEY_NAME 128
    #define TOURNEY_TBD -1
    #define TOURNEY_BYE -2

/*
** a game of a match, voted in a category ("Tout confondu" if not
** drawn), kept by its name (the indices move when one is removed)
** round : 0 = first round; match : its index in the round (the match
** for the third place is round = rounds - 1, match = 1)
** winner / loser : raw ids of songs or artists
*/
typedef struct tgame_s {
    long date;
    int round;
    int match;
    char category[CAT_NAME_LEN];
    int winner;
    int loser;
} tgame_t;

/*
** board : ranking the players came from (a playlist: its auto ranking)
** bo : games of a match (1, 3 or 5), drawn : 1 if the category of each
** game is drawn, 0 = always "Tout confondu"
** seeding : 1 by the Elo of the category named seed_cat, 0 at random
** third : 1 with a match for the third place
** players : raw ids, seed 1 first
*/
typedef struct tournament_s {
    int id;
    char name[TOURNEY_NAME];
    elo_kind_t kind;
    int board;
    int bo;
    int drawn;
    int seeding;
    char seed_cat[CAT_NAME_LEN];
    int third;
    long created;
    int *players;
    int nb_players;
    tgame_t *games;
    int nb_games;
    int size_games;
    struct tournament_s *next;
} tournament_t;

/*
** ids : TOURNEY_TBD, TOURNEY_BYE or a raw id; winner : -1, 0 or 1
*/
typedef struct tmatch_s {
    int ids[2];
    int wins[2];
    int winner;
} tmatch_t;

/*
** size : players rounded up to a power of 2; the round r starts at
** m[size - (size >> r)], the match for the third place is m[size - 1]
** need : games to win a match
** m, places (seed at each place of the first round) and first are
** allocated for cap matches, kept from one build to the next; the games
** of m[i] are games[order[first[i]]] to games[order[first[i + 1] - 1]],
** in the order they were voted (order : room for cap_games)
*/
typedef struct bracket_s {
    int size;
    int rounds;
    int third;
    int need;
    tmatch_t *m;
    int *places;
    int *first;
    int cap;
    int *order;
    int cap_games;
} bracket_t;

#endif
