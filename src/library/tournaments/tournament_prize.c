/*
** EPITECH PROJECT, 2025
** mp3player
** File description:
** prize money of a tournament: its pool (chosen at its creation, or
** VRS_PRIZE_PER_PLAYER by player) shared by the first half of the
** places, the place p getting a part in 1 / p; players sharing places
** share their money
*/

#include "mp3player.h"

long tournament_prize_pool(tournament_t const *tour)
{
    if (tour->prize >= 0)
        return tour->prize;
    return (long)VRS_PRIZE_PER_PLAYER * tour->nb_players;
}

/*
** the places paid: the first half, at least 2 (never more than players)
*/
static int paid_places(int nb)
{
    int paid = (nb + 1) / 2;

    if (paid < 2)
        paid = 2;
    return paid > nb ? nb : paid;
}

/*
** money of the places place to last (from 1), shared between them;
** 0 if the place is not known
*/
long tournament_prize(tournament_t const *tour, int place, int last)
{
    int paid = paid_places(tour->nb_players);
    double all = 0;
    double part = 0;

    if (place < 1 || last < place || paid < 1)
        return 0;
    for (int p = 1; p <= paid; p++)
        all += 1.0 / p;
    for (int p = place; p <= last && p <= paid; p++)
        part += 1.0 / p;
    return (long)(tournament_prize_pool(tour) * part / all
        / (last - place + 1) + 0.5);
}

/*
** "12 500 $": the thousands apart
*/
void money_text(long amount, char *buf, size_t size)
{
    char digits[32];
    size_t len = 0;
    size_t at = 0;

    snprintf(digits, sizeof(digits), "%ld", amount < 0 ? 0 : amount);
    len = strlen(digits);
    for (size_t i = 0; i < len && at + 4 < size; i++) {
        if (i > 0 && (len - i) % 3 == 0) {
            buf[at] = ' ';
            at++;
        }
        buf[at] = digits[i];
        at++;
    }
    snprintf(buf + at, size - at, " $");
}
