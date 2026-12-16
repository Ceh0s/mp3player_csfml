# Phase 4.65 — Statistiques VRS

Liste `data/Features_and_bugs.md` du 2026-12-16, découpée en quatre phases (4.62 à 4.65).

Décisions de l'auteur :
- boucle désactivée : l'aléatoire continue sans fin, la lecture dans l'ordre s'arrête au dernier titre ;
- stats des participants : classement au choix, gardé entre deux lancements ;
- simulation d'un tournoi VRS : même classement que ces stats ;
- « contre le top N » : le VRS juste avant le tournoi du match.

## Plan

Nouvelle vue « Stats » de l'écran Classement VRS, calculée, jamais enregistrée.
- **Calcul** (`src/library/vrs/vrs_records.c`) : tournois lus une fois par `vrs_tours_read` (gagnant
  et places en plus), gardés tant que la vue est ouverte ; les filtres ne relisent rien. VRS de
  chaque jour rebâti comme dans `vrs_peak.c`.
- **Colonnes**, triées par un clic : cashprize gagné, tournois gagnés / joués, matchs
  gagnés-perdus et %, temps dans le top N (jours et nombre de tournois ; N = 1, 3, 5, 10, 20 ou tapé).
- **Filtres** : période « Du / au » (champs de `stats_dates.c`), tournois (tous, un tier, ou
  cochés), participants (région existante, top N actuel, ou cochés), adversaires (tous, top N au
  moment du match, ou cochés).
- **H2H** : clic sur une ligne = fenêtre de son bilan contre chaque adversaire, avec les mêmes
  filtres ; clic droit = sa page.
- Vue dans `tournament_records.c` et `tournament_records_filter.c`, `tournament_vrs.c` étant déjà long.

## Vérification
sommes recalculées à part depuis les TSV (cashprize, victoires, H2H symétrique), temps
  d'ouverture et de filtrage mesurés.
