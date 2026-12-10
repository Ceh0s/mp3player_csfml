# Phase 4.51 : phases affichées d'avance, fenêtres au clavier, taille maximale

## Contexte
`data/Features_and_bugs.md` du 2026-12-10 (10:48), trois demandes sur les tournois, un commit chacune, sans push :
1. toutes les phases visibles en haut de la page, et un bouton pour continuer au lieu de passer seul à la suivante ;
2. le curseur du clavier va sur la fenêtre ouverte (flèches, Entrée, Fin) ;
3. une taille maximale par format : 32 joueurs dans une ronde suisse limitée à 16 = 2 rondes suisses.

## Commit 1 : toutes les phases en onglets, « Continuer »
Remplace l'enchaînement automatique de la phase 4.47.
- **Onglets** (`tournament_tabs.c`) : phases jouées, puis phases prévues (`tournament_plan`) estompées. Si tout ne tient
  pas, les onglets autres que celui affiché se réduisent à « Phase 3 » (aujourd'hui ceux qui dépassent disparaissent).
- **Clic sur une phase prévue** : son aperçu vide, avec les cases « - » à la place des joueurs. `stage_build` sur un
  tournoi temporaire aux joueurs inconnus, taille donnée par `plan_sizes`. Si elle n'est pas calculable : une ligne le
  dit. Rien n'y est jouable ni annulable.
- **Phase finie** : on reste dessus (`tour_vote`, `tour_sim_stop` n'appellent plus `tour_phase_follow`). À la place de
  « Prochain match » : « Continuer », aussi par Entrée, qui lance la phase prévue (`tour_plan_launch`) ou ouvre son écran
  avec la raison si elle ne peut pas l'être. Le mode clavier (Tab) est retrouvé s'il était actif.
- **Crayon** à la place du « + » tant qu'une phase est prévue : modifier la phase suivante avant de la lancer.
- **Entre deux phases**, le tournoi n'est pas fini : ni vainqueur, ni places finales, ni VRS.
- **Annuler** : une phase lancée sans vote se retire seule (« Retirer cette phase ») et « Continuer » revient ; le dernier
  vote de la phase d'avant n'est plus annulé en même temps.
- Simulation « Fin du tournoi » : enchaîne toujours toutes les phases.

## Commit 2 : fenêtres au clavier
Nouveau `src/ui/widget_focus.c`, réutilisable par d'autres fenêtres. Pendant le dessin d'une fenêtre, les boutons notent
leur place ; les flèches vont au bouton le plus proche dans la direction, Entrée fait le même clic que la souris.
- **Touches** : flèches, Début / Fin = premier / dernier bouton, Entrée = valider, Échap = fermer. Cadre blanc
  scintillant, comme le curseur des matchs. Les flèches ne font plus défiler la page derrière.
- **Simulation** : le curseur s'ouvre sur « Lancer ». S puis Entrée lance donc toujours ; après un déplacement, Fin y
  revient.
- **Fenêtre des manches d'un match** : curseur sur « Fermer ».
- **Listes de choix** (`widget_pick.c`, communes à toute l'appli) : ↑ / ↓, Début / Fin, Entrée ; ouvertes sur la valeur
  actuelle, la liste défile avec le curseur.

## Commit 3 : taille maximale d'un format
- **Réglage** `format_t.split` (0 = sans limite) : ligne « Taille max » du panneau pour la ronde suisse et les deux
  éliminations, avec le résultat à côté quand le nombre de joueurs est connu (« 2 × 16 »). Colonne `split` en fin de
  format dans les TSV, absente des anciennes lignes = sans limite.
  - Groupes : déjà réglés par leur taille, inchangés.
  - Bracket libre : sa taille est son nombre de places. Au-delà, il est dupliqué au lieu d'être refusé.
- **Répartition** : N / taille, arrondi au-dessus, joueurs répartis en serpentin comme les groupes (17 joueurs pour 16
  places = 9 + 8). Les réglages valent pour chaque partie : 2 éliminations à 4 qualifiés en donnent 8.
- **Moteur** (nouveau `stage_split.c`) : chaque partie est construite par le moteur existant, inchangé, puis réunie dans
  un seul `stage_t` (matchs, tours et têtes de série décalés). Les manches gardent leurs colonnes, le numéro de tour
  suffit à retrouver la partie. Noms des tours, navigation, vote et simulation passent par la partie du match.
- **Classement** : qualifiés d'abord, puis par place dans leur partie, places partagées entre parties (les deux premiers
  = 1-2), données une fois toute la phase jouée.
- **Affichage** : parties l'une sous l'autre avec leur titre (« Ronde suisse A », « Bracket B »), chacune avec son tableau
  ou son bracket du bas. « Partie » de la simulation propose A, B…
- **Autour** : sortants et joueurs des phases prévues (`phase_outgoing.c`), comparaison et nom du format
  (« Ronde suisse, 16 max »).

## Documentation
`docs/plans/phase_4.51_phases_clavier_taille.md` et `CLAUDE.md` (architecture, colonne `split`, phase 4.51), dans les
commits concernés.

## Vérification
`make re` sans warning, puis banc d'essai hors écran par vrais clics et touches, sur une **copie** de `data/` :
1. **Existant** : chaque match, place et classement final des tournois actuels identiques avant / après chaque commit.
2. **Phases** : tournoi prévu en 4 phases joué et simulé ; « Continuer » au clic et à Entrée ; aperçus de chaque type ;
   retrait d'une phase ; « Fin du tournoi » ; 7 phases en onglets.
3. **Clavier** : chaque bouton de la simulation atteint par les flèches ; S + Entrée ; Fin + Entrée ; listes longues ;
   aucune action sur la page derrière.
4. **Taille** : 3 à 310 joueurs, tailles 4 à 32, chaque type joué au hasard jusqu'au bout : chacun dans une seule partie,
   places sans trou, bon nombre de qualifiés ; sauvegarde puis relecture identiques ; phase suivante lancée.
5. Captures en 16:9 et 16:10, `valgrind --leak-check=full` : 0 erreur, 0 fuite.
