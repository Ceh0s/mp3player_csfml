# Phase 4.38 : bracket libre sans limite de taille, matchs conditionnels, noms de colonnes

## Contexte
La phase 4.37 a livré le bracket libre avec trois limites de première version. L'auteur
a demandé si elles étaient nécessaires (2026-12-07) ; aucune ne l'est, il a choisi d'en
lever trois :
- **taille** : 128 matchs fixes dans `format_t` (copié par valeur partout) ; les tournois
  de l'auteur vont jusqu'à 998 joueurs (≈ 2 000 matchs en double élimination) ;
- **matchs conditionnels** : un match « joué seulement si le côté 2 gagne Mx » (reset de
  grande finale) ;
- **noms de colonnes** donnés par l'auteur (vide = « Tour n »).
Les blocs haut / bas ne sont pas demandés.

Trois sous-étapes, un commit chacune ; plan recopié dans
`docs/plans/phase_4.38_bracket_libre_suite.md`.

## 1. Matchs alloués à la demande (commit 1)
**Modèle** : `format_t` garde `nb_cols`, `nb_matches`, mais `bmatch_t *matches` et
`char (*cols)[COL_NAME]` (noms, étape 3) deviennent des tableaux alloués ; `BRACKET_MAX`
disparaît. Les formats d'origine ont `NULL`.

**Propriété** (règle écrite en tête de `formats.c` et sur `format_t`) : un format
*possède* ses tableaux quand il est dans `lib->formats`, une phase, une phase de modèle,
`tourscene_t.fmt`, `fmt_edit`, `plan_edit` ; `stage_t.fmt` et l'aperçu de l'éditeur les
*empruntent* (jamais libérés, relus à chaque construction).
- `format_copy(dst, src)` (copie profonde, 84 si la mémoire manque), `format_clear(fmt)`
  (libère, remet à vide), `format_set(dst, src)` (vide puis copie, rien si `dst == src`),
  `bracket_resize(fmt, nb_matches)` et `bracket_cols(fmt, nb_cols)` (realloc) dans un
  nouveau `src/library/tournaments/format_copy.c`.
- Chaque affectation entre propriétaires devient `format_set` / `format_copy`, chaque
  disparition `format_clear` :
  - `formats.c` : `format_add`, `format_remove` ;
  - `tournament_phase.c` : `tournament_phase_add`, `tournament_phase_drop`, ligne 121 ;
    `tournament.c` (libération d'un tournoi) ;
  - `plans.c` : `plan_phase_add`, `plan_remove` ; `tournament_plan.c` :
    `tournament_plan_next` donne une copie, ses trois appelants la libèrent
    (`tournament_phase_new.c` ×2, `tournament_sim_view.c`) ;
  - `tournament_plan_edit.c` : ouverture / fermeture du modèle (copie de ses phases),
    `step_format`, retrait d'une phase ;
  - `tournament_format_page.c` : `tour_formats_open`, `edit`, `tour_format_close`,
    sortie de la page ; `tournament_phase_new.c` : lignes 139, 158, 160, 227, 283,
    sortie ; `tournament_scene.c` : destruction (`fmt`, `fmt_edit`, `plan_edit`) ;
  - lecture (`db_formats.c`, `db_tournaments.c`, `db_plans.c`) : format lu local libéré
    après son ajout.
- Tableaux sur la pile dimensionnés par `BRACKET_MAX` → alloués : `custom_places`
  (l'appelant fournit `2 × nb_matches`), `standings` et `outputs_used`
  (`stage_custom.c`), `custom_problem`, `reorder` (`custom_edit.c`), `first_round`
  (`custom_from.c`), vue de l'éditeur.
- `custom_move` : plus de copie de secours ; un déplacement refusé est défait par le
  déplacement inverse.
- « Partir de… » : jusqu'à 4 096 joueurs (le pas double).

Vérification : banc d'essai (scratchpad) étendu à 128, 256, 512, 1 024 joueurs, 0
différence ; valgrind sur : créer / copier / modifier / supprimer un format libre, modèle
qui en contient un, tournoi joué et phase retirée, fermeture ; tournoi de 998 joueurs en
double élimination libre simulé jusqu'au bout (temps noté).

## 2. Matchs conditionnels (commit 2)
- `bmatch_t.cond` : indice d'un match d'avant, -1 = toujours joué ; colonne `bracket` :
  7ᵉ champ par match (`c5` ou `-`, absent des lignes de la 4.37 = toujours joué).
- Moteur (`fill_side` / `custom_build`) : tant que Mx n'est pas joué, les côtés restent
  à venir (pas jouable) ; si le côté 1 de Mx l'a gagné, le match n'est pas joué
  (`tmatch_t.skip`, caché comme le reset d'origine) et compte comme gagné par son côté 1
  (le joueur du côté 1 prend la place du vainqueur : reset non joué → vainqueur de la
  grande finale 1er, l'autre 2e) ; sinon il se joue normalement.
- `custom_link` / `custom_remove` / `reorder` suivent aussi `cond` (supprimé = toujours
  joué) ; `custom_move` refuse si la condition passerait après.
- Éditeur : ligne « Joué : toujours / si le côté 2 gagne Mx » (« < > » parmi les matchs
  d'avant) dans le panneau ; au-dessus de la boîte d'un match conditionnel, « Si le côté 2
  gagne Mx » en gris.
- « Partir de… » double élimination : bascule « Reset : oui / non » (match après la
  grande finale, vainqueur et perdant de celle-ci, condition sur elle).
- Banc d'essai : double élimination d'origine **avec** reset = libre avec reset, 0
  différence (places et nombre de manches).

## 3. Noms de colonnes (commit 3)
- `char (*cols)[COL_NAME]` (48 octets), `""` = « Tour n » ; nouvelle colonne TSV
  `columns` après `bracket` (noms séparés par `|`, `-` si aucun ; absente = aucun) dans
  les trois fichiers de formats ; `|` et tabulation refusés à la saisie.
- `stage_round_name` d'un bracket libre = nom de sa colonne (titres du bracket, écran du
  match).
- Éditeur : clic sur le titre d'une colonne = saisie (comme le renommage d'un tournoi :
  Entrée ou clic ailleurs valide, Échap annule) ; « + Colonne » / retrait suivent.
- « Partir de… » : élimination directe = noms d'origine (« Finale », « Demi-finales »,
  « Quarts de finale »… via `single_round_name`), double élimination = « Grande finale »,
  « Reset », les autres vides.

## Fichiers touchés
`include/tournament.h`, `include/scene.h`, `include/mp3player.h` ; nouveau
`src/library/tournaments/format_copy.c` ; `formats.c`, `stage_custom.c`,
`custom_edit.c`, `custom_from.c`, `stage_read.c`, `tournament.c`,
`tournament_phase.c`, `tournament_plan.c`, `plans.c` ; `src/data/db_formats.c`,
`db_tournaments.c`, `db_plans.c` ; scène : `tournament_bracket_edit.c`,
`tournament_bracket_panel.c`, `tournament_format_page.c`, `tournament_phase_new.c`,
`tournament_plan_edit.c`, `tournament_sim_view.c`, `tournament_scene.c` ; Makefile ;
CLAUDE.md (phase 4.38, limites retirées de la 4.37, colonnes TSV).

## Vérification (à chaque commit)
- `make re` sans warning ; `valgrind --leak-check=full` : 0 erreur, 0 fuite ;
  `battles.log` inchangé.
- Banc d'essai du scratchpad (jamais commité) : formats d'origine contre leur version
  libre, toutes tailles jusqu'à 1 024, avec et sans reset ; aller-retour TSV, anciennes
  lignes (4.37 et avant).
- Crochet de captures temporaire : éditeur (grand bracket, défilement, condition,
  renommage d'une colonne), tournoi joué avec reset (non joué puis joué), relance.
