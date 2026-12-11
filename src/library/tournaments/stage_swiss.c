/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** swiss phase, played again from its seeds and its games: a round is
** paired (swiss_pairs.c) once the one before is played, until each one
** has fmt.wins wins (qualified) or fmt.losses losses (out); a match that
** can qualify or put out is played in bo_final; the round r has the
** room m[base[r] .. base[r + 1]), what is not paired is skipped; paired
** by record instead (fmt.pairing) in swiss_bilan.c
*/

#include "mp3player.h"

    #define LABEL_H 40

static void reset_records(stage_t *st)
{
    for (int i = 0; i < st->nb_players; i++) {
        st->rank[i].wins = 0;
        st->rank[i].losses = 0;
        st->rank[i].games = 0;
        st->rank[i].buchholz = 0;
    }
}

/*
** 1 if one more win qualifies the seed or one more loss puts it out
*/
static int decisive(stage_t const *st, int seed)
{
    tplace_t const *p = &st->rank[seed];

    return seed >= 0 && (p->wins == st->fmt.wins - 1
        || p->losses == st->fmt.losses - 1);
}

/*
** the match k of the round r (at) between two seeds (the second one -1
** for a bye)
*/
void swiss_set_match(stage_t *st, phase_t const *ph, int const *at,
    int const *seeds)
{
    tmatch_t *m = &st->m[st->base[at[0]] + at[1]];
    int bo = st->fmt.bo;

    m->skip = 0;
    for (int s = 0; s < 2; s++) {
        m->seeds[s] = seeds[s];
        m->ids[s] = seeds[s] >= 0 ? ph->players[seeds[s]] : TOURNEY_BYE;
    }
    m->record[0] = st->rank[seeds[0]].wins;
    m->record[1] = st->rank[seeds[0]].losses;
    if (seeds[1] >= 0 && (decisive(st, seeds[0]) || decisive(st, seeds[1])))
        bo = st->fmt.bo_final;
    m->need = bo / 2 + 1;
    st->met[seeds[0] * st->rounds + at[0]] = m - st->m;
    if (seeds[1] >= 0)
        st->met[seeds[1] * st->rounds + at[0]] = m - st->m;
}

/*
** returns 0 if nobody is left to pair (the phase is over)
*/
static int pair_round(stage_t *st, phase_t const *ph, int round, int *out)
{
    int nb = swiss_pairs(st, round, out);
    int second = 0;

    for (int k = 0; 2 * k < nb; k++) {
        second = 2 * k + 1 < nb ? out[2 * k + 1] : -1;
        swiss_set_match(st, ph, (int [2]){round, k}, (int [2]){out[2 * k],
            second});
    }
    return nb > 0;
}

/*
** the matches of the round from the top, the first one of a record
** under its name; returns the bottom of the column
*/
float swiss_place_round(stage_t *st, int round)
{
    tmatch_t *m = NULL;
    tmatch_t const *prev = NULL;
    float y = 0;

    for (int i = st->base[round]; i < st->base[round + 1]
        && !st->m[i].skip; i++) {
        m = &st->m[i];
        m->tag = !prev || prev->record[0] != m->record[0]
            || prev->record[1] != m->record[1];
        if (m->tag)
            y += LABEL_H;
        m->y = y + TOUR_UNIT / 2;
        y += TOUR_UNIT;
        prev = m;
    }
    return y + 8;
}

static int round_done(stage_t const *st, int round)
{
    for (int i = st->base[round]; i < st->base[round + 1]; i++)
        if (!st->m[i].skip && st->m[i].winner < 0)
            return 0;
    return 1;
}

static int room(stage_t *st, int players)
{
    int per = (players + 1) / 2;

    st->rounds = st->fmt.wins + st->fmt.losses - 1;
    if (stage_room(st, per * st->rounds, st->rounds) == 84
        || stage_grow((void **)&st->met, &st->cap_met,
            players * st->rounds, sizeof(int)) == 84)
        return 84;
    for (int r = 0; r <= st->rounds; r++)
        st->base[r] = r * per;
    for (int i = 0; i < st->nb; i++) {
        st->m[i].skip = 1;
        st->m[i].round = i / per;
        st->m[i].match = i % per;
        st->m[i].col = 2 + i / per;
    }
    for (int i = 0; i < players * st->rounds; i++)
        st->met[i] = -1;
    return 0;
}

/*
** rounds played one after the other while they are over
*/
static void play_rounds(tournament_t const *tour, phase_t const *ph,
    stage_t *st, int *out)
{
    float bottom = 0;
    int r = 0;

    for (r = 0; r < st->rounds; r++) {
        reset_records(st);
        stage_tally(st, 0, st->base[r]);
        if (!pair_round(st, ph, r, out))
            break;
        for (int i = st->base[r]; i < st->base[r + 1]; i++)
            stage_settle(tour, st, i);
        st->cols = 3 + r;
        bottom = swiss_place_round(st, r);
        if (bottom > st->height)
            st->height = bottom;
        if (!round_done(st, r))
            return;
    }
    st->done = 1;
}

/*
** each round in the middle of the height of the phase (the shape "<>" of
** the swiss rounds: the few matches of the last rounds face the middle
** of the first ones); the name of a record follows its first match
*/
static void center_rounds(stage_t *st)
{
    float shift = 0;

    for (int r = 0; r < st->rounds && r < st->cols - 2; r++) {
        shift = (int)((st->height - swiss_place_round(st, r)) / 2);
        for (int i = st->base[r]; i < st->base[r + 1] && !st->m[i].skip; i++)
            st->m[i].y += shift;
    }
}

int swiss_build(tournament_t const *tour, phase_t const *ph, stage_t *st)
{
    int *out = malloc((ph->nb_players + 1) * sizeof(int));

    if (!out || room(st, ph->nb_players) == 84) {
        free(out);
        return 84;
    }
    stage_sort_games(tour, st);
    stage_players(st, ph);
    st->cols = 2;
    st->height = 30 + ph->nb_players * 36 + 8;
    if (st->fmt.pairing)
        swiss_bilan_play(tour, ph, st);
    else
        play_rounds(tour, ph, st, out);
    center_rounds(st);
    reset_records(st);
    stage_tally(st, 0, st->nb);
    free(out);
    return swiss_standings(st);
}

void swiss_round_name(stage_t const *st, int index, char *buf)
{
    tmatch_t const *m = &st->m[index];

    snprintf(buf, 64, "Ronde %d : %d-%d", m->round + 1, m->record[0],
        m->record[1]);
}

/*
** what a swiss format (resolved) needs to qualify and to put out
** (part 0), from which round and its rounds at most (part 1) (buf : 128
** bytes)
*/
void swiss_info(format_t const *fmt, int part, char *buf)
{
    int first = fmt->wins < fmt->losses ? fmt->wins : fmt->losses;

    if (part == 0)
        snprintf(buf, 128, "Qualifiés à %d victoire%s, éliminés à %d "
            "défaite%s", fmt->wins, fmt->wins > 1 ? "s" : "", fmt->losses,
            fmt->losses > 1 ? "s" : "");
    else
        snprintf(buf, 128, "Dès la ronde %d, %d rondes au plus", first,
            fmt->wins + fmt->losses - 1);
}
