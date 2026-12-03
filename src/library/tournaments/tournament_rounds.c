/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** reading a bracket: round of a match, its name, next match to play,
** end of the tournament and its winner
*/

#include "mp3player.h"

/*
** round and index in the round of the match at m[index]
*/
void bracket_place(bracket_t const *b, int index, int *round, int *match)
{
    int r = 0;

    while (r < b->rounds - 1 && index >= bracket_base(b, r + 1))
        r++;
    *round = r;
    *match = index - bracket_base(b, r);
}

/*
** named from the end, as on the sites of the competitions
*/
void bracket_round_name(bracket_t const *b, int round, int match,
    char *buf)
{
    int left = b->rounds - 1 - round;
    char const *names[4] = {"Finale", "Demi-finales", "Quarts de finale",
        "Huitièmes de finale"};

    if (left == 0 && match == 1)
        snprintf(buf, 64, "Match pour la 3e place");
    else if (left < 4)
        snprintf(buf, 64, "%s", names[left]);
    else
        snprintf(buf, 64, "Tour %d", round + 1);
}

/*
** both players known and no winner yet
*/
int bracket_playable(bracket_t const *b, int index)
{
    tmatch_t const *m = &b->m[index];

    return m->ids[0] >= 0 && m->ids[1] >= 0 && m->winner < 0;
}

/*
** the first match to play, round after round (the third place before
** the final); -1 if none
*/
int bracket_next(bracket_t const *b)
{
    int last = bracket_base(b, b->rounds - 1);

    for (int i = 0; i < last; i++)
        if (bracket_playable(b, i))
            return i;
    if (b->third && bracket_playable(b, b->size - 1))
        return b->size - 1;
    return bracket_playable(b, last) ? last : -1;
}

/*
** raw id of the winner of the tournament, TOURNEY_TBD while it goes on
*/
int bracket_champion(bracket_t const *b)
{
    tmatch_t const *final = &b->m[bracket_base(b, b->rounds - 1)];

    if (final->winner < 0 || (b->third && b->m[b->size - 1].winner < 0))
        return TOURNEY_TBD;
    return final->ids[final->winner];
}
