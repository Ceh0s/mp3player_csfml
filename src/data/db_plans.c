/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** reads and writes the templates of tournaments: tournament_plans.tsv
** (id, name) and tournament_plan_phases.tsv (template, phase, entrants,
** then the format, see db_formats.c), phases in their order; the phases
** planned by a tournament itself: tournament_planned.tsv (tournament,
** phase, entrants, then the format)
*/

#include "mp3player.h"

/*
** fields: id, name
*/
void db_parse_plan(library_t *lib, char **fields, int nb)
{
    tplan_t plan = {0};

    if (nb < 2 || atoi(fields[0]) <= 0)
        return;
    plan.id = atoi(fields[0]);
    snprintf(plan.name, TOURNEY_NAME, "%s", fields[1]);
    plan_add(lib, &plan);
}

/*
** the tier of its own of a phase, after all the columns of the format
** (absent from the lines written before: 0, that of the tournament)
*/
static int phase_tier(char **fields, int nb)
{
    int tier = 0;

    if (nb > 3 + FORMAT_ALL_FIELDS)
        tier = atoi(fields[3 + FORMAT_ALL_FIELDS]);
    return tier >= 0 && tier <= NB_TOUR_TIERS ? tier : 0;
}

/*
** what gives its seeds, in the last field: "rank" (absent too), "group" or
** the list made by hand, "block:line" separated by ',' (block -1 = the
** players who come in)
*/
static void parse_placement(plan_phase_t *ph, char **fields, int nb)
{
    char *text = nb > PLACEMENT_FIELD ? fields[PLACEMENT_FIELD] : "rank";
    origin_t *hand = NULL;
    int most = 1;
    int count = 0;

    if (strcmp(text, "group") == 0)
        ph->placement = PLACE_GROUP;
    if (!strchr(text, ':'))
        return;
    for (char const *c = text; *c; c++)
        most += *c == ',';
    hand = calloc(most, sizeof(origin_t));
    while (hand && text && sscanf(text, "%d:%d", &hand[count].from,
            &hand[count].pos) == 2) {
        count++;
        text = strchr(text, ',');
        text = text ? text + 1 : NULL;
    }
    if (count > 0 && placement_set(ph, hand, count) == 0)
        ph->placement = PLACE_HAND;
    free(hand);
}

static void write_phase(FILE *file, plan_phase_t const *ph)
{
    db_format_write(file, &ph->fmt);
    fprintf(file, "\t%d\t%d\t", ph->tier, ph->fmt.split);
    if (ph->placement != PLACE_HAND || ph->nb_hand == 0)
        fprintf(file, ph->placement == PLACE_GROUP ? "group" : "rank");
    for (int i = 0; ph->placement == PLACE_HAND && i < ph->nb_hand; i++)
        fprintf(file, "%s%d:%d", i > 0 ? "," : "", ph->hand[i].from,
            ph->hand[i].pos);
    fprintf(file, "\n");
}

/*
** fields: template, phase, entrants, then the format, then its tier
*/
void db_parse_plan_phase(library_t *lib, char **fields, int nb)
{
    tplan_t *plan = NULL;
    format_t fmt;

    if (nb < 3 + FORMAT_FIELDS)
        return;
    plan = (tplan_t *)plan_by_id(lib, atoi(fields[0]));
    if (!plan || atoi(fields[1]) != plan->nb_phases)
        return;
    db_format_parse(&fmt, fields + 3, nb - 3);
    db_format_split(&fmt, fields, nb, 4 + FORMAT_ALL_FIELDS);
    if (plan_phase_add(plan, &fmt, atoi(fields[2])) == 0) {
        plan->phases[plan->nb_phases - 1].tier = phase_tier(fields, nb);
        parse_placement(&plan->phases[plan->nb_phases - 1], fields, nb);
    }
    format_clear(&fmt);
}

int db_save_plans(library_t *lib)
{
    FILE *file = tsv_create(PLANS_DB, PLANS_COLUMNS);

    if (!file)
        return 84;
    for (tplan_t const *plan = lib->plans; plan; plan = plan->next)
        fprintf(file, "%d\t%s\n", plan->id, plan->name);
    if (tsv_commit(file, PLANS_DB) == 84)
        return 84;
    file = tsv_create(PLAN_PHASES_DB, PLAN_PHASES_COLUMNS);
    if (!file)
        return 84;
    for (tplan_t const *plan = lib->plans; plan; plan = plan->next)
        for (int i = 0; i < plan->nb_phases; i++) {
            fprintf(file, "%d\t%d\t%d\t", plan->id, i,
                plan->phases[i].entrants);
            write_phase(file, &plan->phases[i]);
        }
    return tsv_commit(file, PLAN_PHASES_DB);
}

/*
** fields: tournament, phase, entrants, then the format, then its tier
*/
void db_parse_planned(library_t *lib, char **fields, int nb)
{
    tournament_t *tour = NULL;
    format_t fmt;

    if (nb < 3 + FORMAT_FIELDS)
        return;
    tour = tournament_by_id(lib, atoi(fields[0]));
    if (!tour || atoi(fields[1]) != tour->planned.nb_phases)
        return;
    db_format_parse(&fmt, fields + 3, nb - 3);
    db_format_split(&fmt, fields, nb, 4 + FORMAT_ALL_FIELDS);
    if (plan_phase_add(&tour->planned, &fmt, atoi(fields[2])) == 0) {
        tour->planned.phases[tour->planned.nb_phases - 1].tier =
            phase_tier(fields, nb);
        parse_placement(&tour->planned.phases[tour->planned.nb_phases - 1],
            fields, nb);
    }
    format_clear(&fmt);
}

int db_save_planned(library_t *lib)
{
    FILE *file = tsv_create(PLANNED_DB, PLANNED_COLUMNS);
    tplan_t const *plan = NULL;

    if (!file)
        return 84;
    for (tournament_t *tour = lib->tournaments; tour; tour = tour->next) {
        plan = &tour->planned;
        for (int i = 0; i < plan->nb_phases; i++) {
            fprintf(file, "%d\t%d\t%d\t", tour->id, i,
                plan->phases[i].entrants);
            write_phase(file, &plan->phases[i]);
        }
    }
    return tsv_commit(file, PLANNED_DB);
}
