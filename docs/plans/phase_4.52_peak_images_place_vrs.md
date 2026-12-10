# Phase 4.52 : place VRS des candidats, nouveau peak, images dans les matchs

## Contexte
`data/Features_and_bugs.md` du 2026-12-10 (11:21), trois demandes sur les tournois, un commit chacune, sans push :
1. à la sélection des participants, la place VRS à côté de la tête de série ;
2. un classement peak moins dominé par le premier tournoi ;
3. les images des musiques dans les boîtes de matchs.

## Commit 1 : place VRS à côté de la tête de série
- `tour_cand_t.place` : place au VRS du type (musiques ou artistes), 0 si non classé. Remplie par `tour_candidates`,
  `tour_vrs_candidates` et `tour_phase_candidates`, quelle que soit la source des joueurs, avec `vrs_build` / `vrs_find`.
- `row` (`tournament_players.c`) : « VRS 12 » en gris entre le numéro de tête de série et le titre, coché ou non ;
  « VRS - » si non classé. Le titre est décalé d'autant. Rien si aucun tournoi n'est terminé.
- Même liste, donc aussi à l'ajout d'une phase. En mode « Mixte », c'est toujours la place VRS qui est écrite.

## Commit 2 : peak « Combiné », « Points », « Avance »
**Cause.** Après le premier tournoi, huit titres sont déjà entre 1 985 et 2 049 points : les facteurs du VRS sont
plafonnés au niveau du 5e, donc presque tout le haut du tableau part au maximum. « Born For This » culmine à 1 975.

**Mesures** (VRS recalculé hors de l'appli, sur les 11 tournois terminés) :

| Calcul | Place de Born For This | Premiers |
|---|---|---|
| Peak actuel | 9 | Underwater, Places, Tingle |
| Actuel sans le premier tournoi | 2 | Places, Born For This, Machine |
| Écart avec les places juste au-dessus et au-dessous | 14 | Falling in Love, Behemoth, Skystrike |
| **Avance sur les 5 meilleurs autres** | **1** | Born For This, Places, Underwater |
| **Points + cette avance** | **1** | Born For This, Places, Underwater |

L'écart avec les seuls voisins récompense un trou au milieu du tableau, pas une domination. Je propose donc l'avance sur
la **moyenne des 5 meilleurs autres** : huit titres au coude-à-coude n'en ont presque pas, un titre seul devant en a
beaucoup. Le premier tournoi reste compté : le retirer ne change pas la première place.

- **Moteur** (`vrs_peak.c`) : après chaque tournoi, `lead` = points − moyenne des 5 meilleurs autres (moins s'ils sont
  moins nombreux). Chaque joueur garde le jour où la mesure choisie est la plus haute : Points, Avance, ou Combiné
  (Points + Avance du même jour). Meilleure place : inchangée.
- **Écran** (`tournament_vrs.c`) : en vue « Peak », trois boutons « Combiné » (par défaut), « Points », « Avance », à
  l'emplacement des réglages du mixte. « Points » redonne exactement le classement actuel.
- **Colonnes** : Combiné, Points, Avance (« +189 »), tournoi du record, meilleure place et son tournoi. Les trois
  valeurs sont celles du même jour, donc Combiné = Points + Avance. Places partagées selon la mesure triée.
- L'avance est toujours comptée sur le VRS entier, même quand une région est affichée. Rien n'est enregistré. Les vues
  VRS, Mixte et Historique ne changent pas, ni les invitations.

## Commit 3 : images dans les boîtes de matchs
- `side` (`tournament_bracket.c`) : image de 26 px entre la tête de série et le nom (`image_get` en petit,
  `widget_image`), carrée pour une musique, ronde pour un artiste. Rien pour « Exempt » ou un joueur inconnu.
- Tous les types de phase passent par cette fonction : éliminations, groupes, ronde suisse, bracket libre.
- Largeur minimale d'une colonne : 240 → 276 px, pour garder la même place au nom. Le défilement en largeur commence
  donc à 7 colonnes au lieu de 8 environ ; les autres calculs suivent déjà `tour_column_w`.
- Fenêtre des manches d'un match (`tournament_match_info.c`) : même image devant les deux joueurs.
- Si les images réduites à 26 px sont crénelées : `sfTexture_generateMipmap` dans `image_cache.c`, petites images seules.
- Les tableaux des groupes et de la ronde suisse restent sans image (non demandé).

## Documentation
`docs/plans/phase_4.52_peak_images_place_vrs.md` et `CLAUDE.md` (phase 4.52, architecture), dans les commits concernés.

## Vérification
`make re` sans warning, puis banc d'essai hors écran sur une **copie** fraîche de `data/` :
1. **Place VRS** : chaque place affichée = celle de l'écran « Classement VRS », pour une source VRS, un classement et une
   playlist ; toujours juste après un échange, un tirage « Selon le tier » et un changement de têtes de série.
2. **Peak** : « Points » identique au classement d'avant, ligne par ligne ; Combiné = Points + Avance ; Born For This
   premier en Combiné et en Avance, comme dans les mesures ; artistes, région, un seul tournoi, moins de 6 joueurs.
3. **Images** : captures de chaque type de phase, d'un tournoi de plus de 7 colonnes et de la fenêtre des manches, en
   16:9, 16:10 et mode sombre ; clics et navigation au clavier ; temps de dessin de la suisse à 310 joueurs.
4. Tournois existants identiques, `valgrind --leak-check=full` : 0 erreur, 0 fuite.
