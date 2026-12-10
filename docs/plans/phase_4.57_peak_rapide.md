# Phase 4.57 : le Peak du VRS sans attente

## Contexte
**Oui, le Peak est recalculé à chaque entrée**, et aussi à chaque changement de région ou de « Combiné / Points / Avance ».
Le pire est la façon de le calculer : pour chaque tournoi fini, l'appli refait le VRS de ce jour-là **depuis zéro**. Elle
rejoue donc les mêmes tournois encore et encore :

| | Aujourd'hui | Après |
|---|---|---|
| Relectures de tournois pour 18 tournois finis | environ 700 | 18 |
| Quand tu ajoutes des tournois | augmente bien plus vite que leur nombre | une relecture de plus par tournoi |

(Comptage fait en lisant le code ; je mesurerai les temps réels avant et après.)

## Solution
Lire chaque tournoi **une seule fois**, garder ses récompenses et ses matchs en mémoire le temps du calcul, puis bâtir les
VRS de chaque jour à partir de ces listes. Les formules ne changent pas, donc les classements non plus.

Pas de résultat gardé d'une entrée à l'autre, ni dans `data/` : il faudrait l'effacer à chaque vote, annulation, simulation,
suppression ou fusion, et un oubli afficherait un classement faux. À n'ajouter que si la mesure reste au-dessus de 50 ms.

## Code (un commit)
- `include/tournament.h` : `vrs_tour_t` garde aussi les récompenses et les matchs de son tournoi (`vrs_entry_t`, ids déjà
  résolus, sans poids).
- `src/library/vrs/vrs.c` :
  - `vrs_window` devient la lecture unique : `tournament_final` (appelé deux fois par tournoi aujourd'hui) sert à savoir
    s'il est fini **et** à ses récompenses ; puis ses matchs par `phase_matches` ; ids résolus ici par `subject_resolve`.
    Les matchs ne sont lus que pour les tournois gardés dans la fenêtre. Nouvelle `vrs_tours_free` ;
  - nouvelle `vrs_from_tours(tours, nb, whole, out)` : assemble les listes avec le poids de l'âge (`age_weight`), dans le
    même ordre qu'avant (il départage les matchs de même date), puis `vrs_factors` et `vrs_head_to_head` inchangés ;
  - `vrs_build_span` = lecture + `vrs_from_tours`. VRS, Mixte, Historique et invitations y gagnent aussi.
- `src/library/vrs/vrs_peak.c` : une lecture de tous les tournois, puis `vrs_from_tours` sur la part de la liste qui
  commence au tournoi du jour (au plus `VRS_WINDOW`, tournois finis à la même date compris).
- `src/scene/tournament/tournament_vrs.c`, `region_rows` : changer seulement de région refiltre les lignes sans recalculer,
  sauf en « Mixte », qui lit l'Elo de la région.
- `CLAUDE.md` et `docs/plans/phase_4.57_peak_rapide.md`.

## Vérification
Banc hors écran sur une **copie** de `data/` :
1. Temps d'ouverture du Peak avant / après, et des autres vues ; objectif : moins de 50 ms.
2. **Résultats identiques** avant / après, valeur par valeur : VRS, Historique, les trois Peaks, VRS à la date de chaque
   tournoi, musiques et artistes, avec des musiques fusionnées.
3. Changement de région dans les quatre vues : mêmes lignes qu'avant.
4. Aucun tournoi fini, un seul, deux finis à la même date : pas de plantage, mêmes résultats.
5. `make re` sans warning, valgrind 0 erreur, 0 fuite.
