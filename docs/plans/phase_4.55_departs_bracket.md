# Phase 4.55 : remplir les départs d'un bracket libre

## Contexte
Ton bracket des Worlds 2026 est bien construit : les 13 matchs et leurs liens sont bons. Il ne manque que les 12 équipes
de départ (M1 à M4, M7, M8), d'où « M1 : un côté est vide ». L'éditeur sait le faire, mais il le cache. Dans le code, je
trouve quatre obstacles (je n'ai pas vu tes clics, je suppose que c'est là que tu bloques) :
1. **Rien ne le montre.** Il faut cliquer un côté, puis le « - » entre « < » et « > » dans le panneau. L'aide en haut ne
   parle que des vainqueurs et des perdants.
2. **« Tête de série 1 » au lieu de « A1 »** tant que le Placement de la phase est « Classement » (le choix par défaut),
   et ce réglage est en dehors de l'éditeur.
3. **Une seule tête de série de plus proposée à la fois** quand les résultats de la phase d'avant ne sont pas connus.
4. **Bug** : un bracket à moitié rempli puis rouvert perd ses noms « A1 », « B2 ». Avec 6 places sur 12, il est pris pour
   un petit bracket à jouer deux fois (`tour_bedit_origins`).

## Te débloquer tout de suite, sans nouveau code
Ton bracket n'est pas encore enregistré : **ne ferme pas l'appli avant de l'avoir fini et enregistré**.
1. Flèche retour, puis « Placement : Par groupe » dans les réglages de la phase (phase d'avant : 4 groupes, 3 qualifiés).
2. « Éditer le bracket », clic sur la moitié haute de M7, puis clic sur le « - » à droite de « Côté 1 » : la liste
   propose A1, B1… D3.
3. Pareil pour les autres côtés, sans quitter l'éditeur avant la fin (bug 4). Avec les paires de ta première capture :

| Match | Équipes | Match | Équipes |
|---|---|---|---|
| M7 | A1 - D1 | M8 | B1 - C1 |
| M1 | B2 - A3 | M2 | C2 - D3 |
| M3 | A2 - B3 | M4 | D2 - C3 |

Si « Par groupe » n'apparaît pas, c'est que l'éditeur a été ouvert depuis un format seul (page « Formats ») : il n'y a
pas de phase d'avant, les départs s'y appellent « Tête de série n ». Dans l'ordre « Par groupe » : A1 B1 C1 D1 = 1 à 4,
A2 à D2 = 5 à 8, A3 à D3 = 9 à 12.

## Ce qui change à l'écran
- **« À placer »** : les équipes pas encore placées sont des boutons en bas à droite du panneau (A1, B1… ou 1, 2, 3…).
  Un clic met l'équipe dans le côté choisi, sinon dans le premier côté vide, puis passe au côté vide suivant. Ton
  bracket se remplit en 12 clics, un par équipe, dans l'ordre M1, M2, M3, M4, M7, M8.
- **« Classement / Par groupe »** aussi dans l'éditeur, quand rien n'est choisi et que la phase d'avant a plusieurs
  groupes. Un bracket encore sans aucun départ s'ouvre directement en « Par groupe ».
- Les noms restent quand on rouvre un bracket incomplet.

Les gestes actuels (Maj + clic, « < > », liste) ne changent pas, ni les fichiers de `data/`.

## Code (un commit)
- Nouveau `src/scene/tournament/tournament_bracket_starts.c` (et Makefile) :
  - têtes de série libres : celles qu'aucun côté ne prend, jusqu'à `seeds_offered` ; noms par `tour_seed_text`, sinon
    le numéro ;
  - boutons sur la ligne « Joué » du panneau (y + 192, x de 680 à 1790), même place avec ou sans match choisi ; ceux qui
    ne tiennent pas arrivent à mesure que les autres sont placés ;
  - clic : `custom_link`, puis `be->sel` / `be->side` sur le côté vide suivant, l'écran suit s'il est hors de vue ;
  - ligne « Classement / Par groupe ».
- `tournament_bracket_panel.c` : `seeds_offered` = têtes de série déjà prises + côtés vides (au lieu de « une de plus »),
  ou les joueurs de la phase s'ils sont connus ; appel des boutons dans `tour_bedit_panel`, pas pendant « Partir de… ».
- `tournament_bracket_edit.c`, `tour_bedit_origins` : noms cachés seulement si le bracket est **complet**
  (`custom_problem` = 0) et joué plusieurs fois.
- `tournament_plan_edit.c`, `bracket_origins` : donne à l'éditeur le modèle et la phase (`bedit_t.plan`, `plan_phase`,
  remis à zéro à l'ouverture et à la fermeture) pour changer le placement et relire `tour_plan_origins` ; passe en
  « Par groupe » si `custom_seeds` = 0, placement « Classement » et plusieurs blocs.
- `CLAUDE.md` et `docs/plans/phase_4.55_departs_bracket.md`.

## Vérification
Banc hors écran sur une **copie** de `data/`, jamais ton appli ouverte :
1. Ton bracket exact (13 matchs, mêmes liens, départs vides) après 4 groupes de 4 à 3 qualifiés : rempli par 12 clics sur
   les boutons, plus de message rouge, simulé jusqu'au vainqueur avec les rencontres du tableau ci-dessus.
2. Rempli à moitié, fermé, rouvert : « A1 », « B2 » toujours là. Un bracket complet de 8 places pour 16 joueurs est
   toujours joué deux fois.
3. Sans phase d'avant : boutons 1 à 12. Avec 64 départs : rien ne déborde.
4. « Classement » / « Par groupe » changé dans l'éditeur : retrouvé dans les réglages et après enregistrement.
5. Captures en 16:9, 16:10, clair et sombre ; tes tournois rejoués à l'identique ; `make re` sans warning ; valgrind
   0 erreur, 0 fuite.
