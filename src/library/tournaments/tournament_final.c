/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** final standings of a tournament: the players of its last phase by
** their places, then those waiting for a later phase, then those out in
** each phase before, the latest first; a place is not known ("-") while
** someone waits, apart from those already out
*/

#include "mp3player.h"

/*
** a player of the tournament: its id and its seed, sorted by id
*/
typedef struct seed_key_s {
    int id;
    int seed;
} seed_key_t;

static int by_id(void const *a, void const *b)
{
    seed_key_t const *left = a;
    seed_key_t const *right = b;

    return (left->id > right->id) - (left->id < right->id);
}

/*
** where[seed] = last phase of each player, or its first one (first = 1:
** the phase where it came in); -1 = in none, it waits
*/
int tournament_phases_of(tournament_t const *tour, int *where, int first)
{
    int k = 0;

    seed_key_t *keys = malloc((tour->nb_players + 1) * sizeof(seed_key_t));
    seed_key_t key = {0};
    seed_key_t *found = NULL;

    if (!keys)
        return 84;
    for (int i = 0; i < tour->nb_players; i++) {
        keys[i] = (seed_key_t){tour->players[i], i};
        where[i] = -1;
    }
    qsort(keys, tour->nb_players, sizeof(seed_key_t), &by_id);
    for (int step = 0; step < tour->nb_phases; step++) {
        k = first ? tour->nb_phases - 1 - step : step;
        for (int i = 0; i < tour->phases[k].nb_players; i++) {
            key.id = tour->phases[k].players[i];
            found = bsearch(&key, keys, tour->nb_players,
                sizeof(seed_key_t), &by_id);
            if (found)
                where[found->seed] = k;
        }
    }
    free(keys);
    return 0;
}

/*
** the players of the last phase, in the order of its standings; their
** places are final only when nobody waits; state : {players waiting and
** phases planned left, 1 if the phase is played (set here)}
*/
static int last_phase(tournament_t const *tour, int const *where,
    int *state, tfinal_t *out)
{

    stage_t st = {0};
    int nb = 0;
    int seed = 0;

    if (stage_build(tour, tour->nb_phases - 1, &st) != 0) {
        stage_free(&st);
        return 0;
    }
    for (int i = 0; i < st.nb_players; i++) {
        seed = tour_seed(tour, st.rank[i].id) - 1;
        if (seed < 0 || where[seed] != tour->nb_phases - 1)
            continue;
        out[nb] = (tfinal_t){st.rank[i].id, seed, 0, 0, tour->nb_phases - 1,
            st.rank[i].out};
        if (state[0] == 0) {
            out[nb].place = st.rank[i].place;
            out[nb].last = st.rank[i].last;
        }
        nb++;
    }
    state[1] = st.done;
    stage_free(&st);
    return nb;
}

/*
** places of the players out in a phase, after the offset players above
** them: those out at the same places of the phase share them
*/
static void out_places(tfinal_t *out, int nb, tplace_t const *places,
    int offset)
{
    int before = 0;
    int upto = 0;

    for (int i = 0; i < nb; i++) {
        before = 0;
        upto = 0;
        for (int j = 0; j < nb; j++) {
            before += places[j].place < places[i].place;
            upto += places[j].place <= places[i].last;
        }
        out[i].place = offset + 1 + before;
        out[i].last = offset + upto;
    }
}

/*
** the players who stopped in the phase k (out, or not taken in a later
** one), placed after the offset players above them; returns their number
*/
static int out_phase(tournament_t const *tour, int k, int const *where,
    tfinal_t *out, int offset)
{
    stage_t st = {0};
    tplace_t *places = NULL;
    int nb = 0;
    int seed = 0;

    places = malloc((tour->phases[k].nb_players + 1) * sizeof(tplace_t));
    if (!places || stage_build(tour, k, &st) != 0) {
        free(places);
        stage_free(&st);
        return 0;
    }
    for (int i = 0; i < st.nb_players; i++) {
        seed = tour_seed(tour, st.rank[i].id) - 1;
        if (seed < 0 || where[seed] != k)
            continue;
        out[nb] = (tfinal_t){st.rank[i].id, seed, 0, 0, k, 1};
        places[nb] = st.rank[i];
        nb++;
    }
    out_places(out, nb, places, offset);
    free(places);
    stage_free(&st);
    return nb;
}

/*
** out : nb_players entries, in the order of the standings; returns 1 if
** the tournament is over (its last phase played, nobody waiting, no
** other phase planned)
*/
int tournament_final(tournament_t const *tour, tfinal_t *out)
{
    int *where = malloc((tour->nb_players + 1) * sizeof(int));
    int nb = 0;
    int state[2] = {0, 0};

    if (!where || tournament_phases_of(tour, where, 0) == 84) {
        free(where);
        return 0;
    }
    state[0] = tournament_planned_left(tour);
    for (int i = 0; i < tour->nb_players; i++)
        state[0] += where[i] < 0;
    if (tour->nb_phases > 0)
        nb = last_phase(tour, where, state, out);
    for (int i = 0; i < tour->nb_players; i++)
        if (where[i] < 0) {
            out[nb] = (tfinal_t){tour->players[i], i, 0, 0, -1, 0};
            nb++;
        }
    for (int k = tour->nb_phases - 2; k >= 0; k--)
        nb += out_phase(tour, k, where, out + nb, nb);
    free(where);
    return state[0] == 0 && state[1];
}
