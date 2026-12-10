# Phase 4.53 : boîtes des qualifiés à la fin d'un bracket

## Contexte
`data/Features_and_bugs.md` du 2026-12-10 (11:54) : dans une phase qualificative à élimination, montrer dans une boîte
seule le vainqueur de chaque match qui envoie à la phase suivante, comme la colonne « Qualified » des groupes GSL de
Liquipedia (capture fournie). Aujourd'hui le bracket s'arrête sur ces matchs et rien ne dit qu'ils qualifient.

## Ce qui change à l'écran
- Une boîte à une ligne (34 px, image et nom) à droite de chaque match qualificatif, à sa hauteur, reliée par un trait.
  « - » tant que le match n'est pas joué. Petite barre verte à gauche, pour la distinguer d'un match.
- Titre « Qualifiés » au-dessus de la colonne, en haut et pour le bracket du bas.
- Clic droit = page de la musique ou de l'artiste. Ni clic gauche ni curseur clavier : il n'y a rien à y jouer.
- Aussi dans l'aperçu d'une phase prévue, et dans chaque partie d'une phase découpée (« Bracket A », « Bracket B »).

## Quels matchs
| Phase | Boîtes |
|---|---|
| Élimination directe avec N qualifiés | chaque match du dernier tour |
| Double élimination avec N qualifiés | dernier tour du haut et dernier tour du bas |
| Élimination jusqu'au vainqueur | la finale (ou son reset), seulement si une autre phase suit |
| Bracket libre | vainqueurs sans suite qui se qualifient (mêmes règles que le classement) |
| Groupes, ronde suisse | aucune, leur tableau le montre déjà |

- La dernière phase d'un tournoi jouée jusqu'au vainqueur ne change pas : il est déjà affiché en haut.
- Un joueur qualifié sans jouer (exempt au dernier tour) n'apparaît nulle part aujourd'hui : il aura sa boîte, sans trait.
- **Non compris** : le match de seeding de ta capture, dont le perdant se qualifie aussi. Tu l'as donné à titre
  informatif, et le moteur ne qualifie que des vainqueurs : il faudrait un réglage en plus dans les formats.

## Code
- **Moteur** : nouveau `src/library/tournaments/stage_qualified.c` (à ajouter au Makefile), appelé à la fin de
  `stage_play`. Il remplit `tmatch_t.out_col` (colonne de la boîte, 0 = aucune) et `stage_t.view_cols` (colonnes avec
  les boîtes). Il réutilise `elim_last_round` et `custom_places_new`. `st->cols` ne bouge pas : la simulation
  « Jusqu'à » et la navigation ne voient donc pas cette colonne.
  - Colonne = celle d'après le match. Dans un bracket libre, la première à droite où rien n'occupe cette hauteur.
  - `stage_t.follows` : une phase lancée ou prévue suit (`tournament_planned_left`). Donné aux parties par
    `stage_split.c`, dont `join` copie déjà les matchs, et à l'aperçu par `tournament_preview.c`.
- **Affichage** : nouveau `src/scene/tournament/tournament_qualified.c` (boîtes, traits, titres), appelé par
  `tournament_bracket.c`. `tour_column_w` et `x_max` (`tournament_follow.c`) comptent `view_cols`.
- Conséquence : une colonne de plus, donc un bracket de 7 colonnes défile maintenant en largeur.
- Résultats, classements et fichiers de `data/` : aucun changement. Éditeur de bracket libre inchangé, il écrit déjà
  les places.

## Documentation et commit
`docs/plans/phase_4.53_boites_qualifies.md`, `CLAUDE.md` (phase 4.53, architecture). Un seul commit, sans push.

## Vérification
`make re` sans warning, puis banc d'essai hors écran sur une **copie** fraîche de `data/` :
1. **Justesse** : phases jouées au hasard (directe, double, bracket libre, découpées ou non ; 3 à 310 joueurs, 2 à 16
   qualifiés) : les joueurs dans les boîtes sont exactement ceux que le classement qualifie, chacun une fois, et aucune
   boîte n'en recouvre une autre ni un match.
2. **Tes tournois** : YAGT Wellington (double élimination en 2 × 16, 4 qualifiés chacune), MCAS Hochstatt, ELEAGUE
   Bordeaux, BLAST.tv Helsinki ; résultats identiques avant / après.
3. **Écran** : captures avant, pendant et après la phase, aperçu, bracket libre type GSL, reset d'une grande finale,
   artistes, en 16:9, 16:10 et mode sombre ; défilement en largeur, clic droit, clavier, simulation « Jusqu'à ».
4. `valgrind --leak-check=full` : 0 erreur, 0 fuite.
