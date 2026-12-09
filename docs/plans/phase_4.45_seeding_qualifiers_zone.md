# Phase 4.45 — `Features_and_bugs.md` du 2026-12-09

## Contexte
L'auteur a mis à jour `data/Features_and_bugs.md` avec trois demandes sur les tournois :
1. **Seeding entre deux phases** : dans son tournoi 6 (double élimination qualifiant 8 →
   « Hybrid Playoffs », bracket libre dont les QF du haut sont s1-s4 / s3-s2 et le bas
   s5-s8 / s6-s7), un favori qualifié par le bas revient en haut. Cause : les 8 qualifiés
   d'une double élimination partagent la place 1-8 (`qualified()` de
   `stage_double.c`), donc sont rangés par leur tête de série de la phase ; la phase
   suivante prend cet ordre (`tournament_plan_next`, `tournament_phase_new.c`).
2. **Qualifiers / LCQ** : une phase qualificative existe déjà ; il faut lui donner son
   propre tier pour le tirage « Selon le tier » (choix de l'auteur : **tier par phase
   prévue**).
3. **Sélection de zone** dans l'éditeur de bracket (choix : **glisser dans le vide**) ;
   un groupe ne peut que se déplacer.

Un commit par point, plan recopié dans `docs/plans/phase_4.45_seeding_qualifiers_zone.md`,
CLAUDE.md mis à jour (phase 4.45, fichiers et colonnes).

## 1. Qualifiés d'une double élimination : haut avant bas
- `src/library/tournaments/stage_double.c`, `qualified()` : vainqueurs du dernier tour du
  haut (`elim_last_round`) → `set_place(.., 1, q/2, 2)` ; vainqueurs du dernier tour du
  bas (`lower_last`) → `set_place(.., q/2 + 1, q, 2)`. Rien d'autre à changer :
  `stage_sort_rank` (place puis tête de série de la phase) donne déjà l'ordre, et
  `tournament_plan_next` / la liste de `tournament_phase_new.c` le reprennent comme
  têtes de série de la phase suivante. Les éliminés restent placés après q.
- Les autres formats rangent déjà par résultat (suisse par bilan, groupes par rang,
  élimination directe : tous au même tour). Bracket libre : les qualifiés sont placés par
  colonne (le vainqueur d'un décisif de GSL passe devant celui de la finale du haut) ;
  l'auteur peut déjà donner les places à la main (« V 1 » / « V 2 » dans l'éditeur) : le
  signaler dans le compte rendu, ne pas changer l'automatique.
- Phases déjà enregistrées : leurs joueurs ne bougent pas (`tournament_phase_players.tsv`),
  seules les places affichées de la phase 0 du tournoi 6 deviennent 1-4 / 5-8.

## 2. Tier propre à chaque phase prévue
- `plan_phase_t` (`include/tournament.h`) : `int tier` (0 = celui du tournoi).
  `plan_phase_add` le prend (ou mis après l'appel), copié partout où une phase de modèle
  est copiée (modèle → `draft_plan` → `tournament_t.planned`).
- `src/data/db_plans.c` : colonne `tier` **en fin** de ligne (après les colonnes du
  format) dans `tournament_plan_phases.tsv` et `tournament_planned.tsv` ; absente = 0.
  Vérifier comment `db_format_parse` compte ses champs optionnels (`pairing`, `qualify`
  absents des vieilles lignes) pour lire le tier par sa position depuis la fin connue
  (`3 + FORMAT_FIELDS + optionnels`), et mettre à jour `PLAN_PHASES_COLUMNS` /
  `PLANNED_COLUMNS` (`mp3player.h`).
- Éditeur des phases (`tournament_plan_edit.c`, `phase_row`) : petite colonne « Tier »
  par `widget_pick` (liste : « = », S, A, B, C ; « = » = celui du tournoi ; nom avec
  `tier_name`), place prise sur le bouton du nom de format (220 → ~160 px). Sert aussi
  dans la page « Formats » (modèles) ; le tier d'une phase de modèle s'y garde.
- Tirage (`check_tier`, `src/scene/tournament/tournament_players.c`), quand
  `draft_plan` a plus d'une phase : candidats triés par note (`tour_cands_order(.., 1)`),
  puis de la **dernière phase à la première** : `tier_pick(tier de la phase ou
  draft.tier, nb restants, entrants de la phase, ..)` sur les seuls candidats pas encore
  pris (tableau d'indices compact). Chaque pris reçoit son groupe d'entrée
  (`tour_cand_t.entry` : nouvelle colonne, 0 = aucun, plus grand = phase plus tardive).
  Sans phases : inchangé.
- Têtes de série : `tour_cands_order` trie d'abord par `entry` décroissant, puis par la
  note (ou mélange à l'intérieur de chaque groupe si seeding au hasard). Ainsi les invités
  d'une phase tardive restent devant même si le seeding change ensuite, et
  `entrants()` de `tournament_plan.c` (têtes de série les plus basses qui attendent)
  fait entrer chacun à sa phase sans autre changement. `entry` remis à 0 par « Tous »,
  « Aucun », « N premiers / derniers » et un changement de source.
- Affichage : onglet d'une phase dont la phase prévue a son propre tier → « Tier C »
  écrit avec son nom (`tournament_tabs.c`, lu dans `tournament_plan(lib, tour)`).
- Le VRS n'utilise toujours pas le tier.

## 3. Sélection de zone dans l'éditeur de bracket
- `bmatch_t` : champ `grouped` (session seulement, jamais écrit ; voyage avec le match
  quand `custom_move` / `move()` le déplace, donc pas d'indices à recalculer). Remis à 0
  par `tour_bedit_open`, `tour_bedit_deselect` et la fermeture.
- `bedit_t` (`include/scene.h`) : `int zone` (rectangle en cours), `float zone_at[2]`.
- `tournament_bracket_drag.c`, `tour_bedit_drag` : appui sans Maj **dans le vide** de
  l'aperçu (`match_at` = -1, pas sur un titre de colonne) → début de zone ; au-delà de
  `DRAG_START` px, rectangle dessiné (contour jaune, fond translucide, dans
  `tour_bedit_view` après les boîtes) ; au relâchement, chaque match dont la boîte
  touche le rectangle passe `grouped`, relâchement avalé (`app->scroll_held = 1`). Un
  clic sans bouger dans le vide fait comme avant (désélection).
- Avec au moins deux matchs groupés (« groupage ») :
  - appui sur un match du groupe = tout le groupe suit : chaque match garde son écart
    en hauteur (`y` de départ de chacun, mis à part au début du glisser : tableau alloué
    dans `bedit_t`, libéré au relâchement / à la fermeture), aimanté par `snap` ; au
    relâchement, décalage de colonnes commun appliqué à tous (vers la droite : de la
    colonne la plus à droite d'abord, sinon l'inverse) sur une copie (`format_copy`) ;
    si un seul est refusé, `format_set` remet la copie (déplacement en hauteur gardé) ;
  - ↑ / ↓ : tout le groupe d'un cran ; ← / → : toute une colonne, même règle de refus ;
  - pas d'autre action : `tour_bedit_delete` (Suppr), Maj + clic (lien), le panneau du
    match (`tournament_bracket_panel.c` affiche seulement « N matchs » au lieu des
    réglages) sont coupés ; un clic sur un match hors du groupe ou dans le vide défait le
    groupe et reprend le comportement normal ; Échap défait d'abord le groupe
    (`tour_bedit_deselect`).
- Matchs groupés encadrés comme le match choisi (`frame`, `draw_match`).

## Fichiers touchés
`stage_double.c` ; `include/tournament.h`, `include/scene.h`, `include/mp3player.h` ;
`src/data/db_plans.c`, `src/library/tournaments/plans.c` ; `tournament_plan_edit.c`,
`tournament_create_phases.c` (copie du tier), `tournament_players.c`,
`tournament_tabs.c` ; `tournament_bracket_drag.c`, `tournament_bracket_edit.c`,
`tournament_bracket_panel.c`, `tournament_scene.c` (flèches / Échap / Suppr) ;
`src/library/tournaments/custom_edit.c` si `move()` ne copie pas tout le `bmatch_t`.

## Vérification
- `make re` sans warning ; `valgrind --leak-check=full ./MP3player` : 0 erreur, 0 fuite
  (ouvrir tournois, éditeur, création avec phases).
- Point 1 : banc d'essai (programme temporaire dans le scratchpad lié aux objets) : double
  élimination de 8 à 64 joueurs, q = 4 à 16, votes au hasard : les q/2 premiers de
  `st.rank` sont les vainqueurs du haut, `tournament_plan_next` donne cet ordre ; tournoi 6
  rejoué : places 1-4 / 5-8, phase 1 inchangée.
- Point 2 : banc d'essai du tirage : 3 phases (entrants 16 / 8 / 8, tiers C / A / S sur
  200 candidats) : 32 cochés, aucun pris deux fois, invités de la phase 3 aux têtes de
  série 1-8, phase 1 aux 17-32 ; relecture TSV avec et sans colonne `tier`.
- Point 3 : dans l'appli (ydotool + captures, souris non pilotable : vérifier ce qui se
  peut au clavier, le reste par l'auteur) ; banc d'essai de `custom_move` en groupe :
  refus d'un match = format identique à avant.
- Un commit par point, sans push.
