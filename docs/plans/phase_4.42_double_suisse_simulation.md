# Phase 4.42 — Double élimination : disposition, simulation par partie, suisse par bilan

## Contexte
Deux remarques de l'auteur sur les tournois :
1. **Affichage de la double élimination** : un match du haut doit être au-dessus du tour
   du bas où tombe son perdant. Aujourd'hui le tour r du haut est en colonne r
   (`stage_double.c`, `layout_upper`), alors que ses perdants vont au tour du bas 2r − 1 :
   la finale du haut est au-dessus du tour 5 du bas au lieu de la finale du bas.
2. **Simulation par partie** : en double élimination, la simulation ne vise qu'une colonne
   et joue aussi le bas ; il faut pouvoir simuler le haut seul, le bas seul ou les deux.
   Même logique ailleurs : un bilan de la suisse (« Ronde 3 : 2-0 » seul), un groupe. Et en
   suisse, jouer « Ronde 4 : 2-1 » dès que 2-0 et 1-1 de la ronde 3 sont finis (Worlds
   RLCS 2024), ce que l'appariement par ronde empêche.

Choix de l'auteur : appariement par bilan = **option du format** (suisses existantes
inchangées) ; nouvelle disposition aussi pour les brackets libres **générés après**
(« Partir de… double élimination »).

Plan copié dans `docs/plans/phase_4.42_double_suisse_simulation.md`, section en tête du
plan de CLAUDE.md. Trois commits.

## 1. Disposition de la double élimination (commit 1)
- `stage_double.c` : colonne du tour r du haut = `r == 0 ? 0 : 2r − 1` (au-dessus du tour
  du bas qui prend ses perdants : r = 0 → bas 0, r ≥ 1 → bas 2r − 1). Bas inchangé (tour
  j en colonne j). Finales : colonne `lower_rounds > 0 ? lower_rounds : rounds`.
  Les colonnes vides du haut n'ont pas de titre (`stage_column_name` renvoie déjà « »
  sans match) ; les traits (`links`, `tournament_bracket.c`) partent de la colonne de la
  source, donc traversent la colonne vide.
- Effets à vérifier : prochain match (`next_by_column` : colonne puis hauteur, le haut
  passe avant le bas de sa colonne), navigation clavier (géométrique), défilement en
  largeur au-delà de 7 colonnes (`tour_follow`), largeur des colonnes.
- `custom_from.c` (« Partir de… » double) : même placement pour les brackets générés
  ensuite ; un perdant du haut reste écrit avant le match du bas de la même colonne
  (ordre d'ajout déjà « haut puis bas » par colonne). Banc d'essai existant de la 4.37 :
  mêmes rencontres et places qu'avant (seules les colonnes changent).

## 2. Simulation par partie (commit 2)
**Lecture** (`src/library/tournaments/stage_part.c`, nouveau) :
- `stage_part(st, index)` : partie d'un match ; 0 = aucune. Double : 1 haut (round <
  rounds), 2 bas (tours du bas), grande finale et reset 0. Groupes : groupe + 1
  (`m->round` = groupe). Suisse : bilan du match `record[0] * 64 + record[1] + 1`.
  Élimination directe et bracket libre : 0 (pas de choix).
- `stage_parts(st, out)` : parties proposées : double {haut, bas} ; groupes : ceux qui
  ont un match jouable ; suisse : bilans des matchs jouables, du meilleur au moins bon.
- `stage_part_name(st, part, buf)` : « Haut », « Bas », « Groupe A », « Ronde 3 : 2-0 ».
- `stage_next_part(st, part)` : comme `stage_next` (colonne puis hauteur) parmi les
  matchs de la partie (part = -1 : tous).

**Fenêtre** (`tournament_sim_view.c`) : ligne « Partie : < Tout > » sous « Jusqu'où »
quand le format a des parties (`scene->sim_part`, -1 = tout, remis à « tout » à
l'ouverture ; « < > » parmi `stage_parts`). « Ce match » ignore la partie, « Fin du
tournoi » aussi (ligne grisée). `next_match` prend `stage_next_part` ; « Jusqu'à » garde
sa limite de colonne ; « Fin de la phase » avec une partie = jusqu'à ce que la partie
n'ait plus de match jouable (le haut s'arrête après sa finale, un bilan après ses
matchs). Le nom de la colonne suit la partie (`stage_column_name(st, col, part == bas)`).
Hauteur de la fenêtre agrandie d'une ligne.

## 3. Suisse appariée par bilan (commit 3)
- `format_t.pairing` (0 par ronde, 1 par bilan) : colonne ajoutée **en fin** des colonnes
  d'un format (`FORMAT_COLUMNS`, `db_format_parse` / `db_format_write`, absente = 0) ;
  vaut pour `tournament_formats.tsv`, `tournament_phases.tsv`,
  `tournament_plan_phases.tsv`, `tournament_planned.tsv`. Interrupteur « Appariement par
  bilan » dans les réglages d'une suisse (`tournament_format_panel.c`, `swiss_rows` /
  `switch_row`), avec infobulle d'aide (`widget_help`) : chaque bilan joue dès que ses
  matchs d'origine sont finis.
- Moteur (`src/library/tournaments/swiss_bilan.c`, nouveau ; `play_rounds` de
  `stage_swiss.c` choisit) : pour chaque ronde r, les bilans (v, d) du plus de victoires
  au moins ; un bilan est apparié quand **tous les joueurs qui pouvaient y arriver**
  (bilan (v − 1, d) ou (v, d − 1) au début de la ronde r − 1) ont fini leur match de la
  ronde r − 1, et que le bilan au-dessus est apparié (sinon arrêt pour cette ronde) ;
  membres par tête de série, la meilleure contre la moins bonne non rencontrée (retour en
  arrière, revanche en dernier recours ; `met_before` de `swiss_pairs.c` rendu commun) ;
  nombre impair : la moins bonne descend dans le bilan du dessous, ou exempt (victoire)
  au dernier bilan, pour la moins bonne sans exempt. Places des matchs dans la ronde :
  bilans dans l'ordre, donc stables quel que soit le moment de l'appariement (les
  manches enregistrées restent rattachées au bon match). Rondes suivantes traitées même si
  la ronde d'avant n'est pas finie ; `cols` = dernière ronde avec un match ; `done` quand
  plus personne n'est en jeu. Tableau, places (`swiss_standings`) et `stage_parts`
  inchangés.
- La ligne « Qualifiés à… » (`swiss_info`) reste juste ; le Buchholz n'entre pas dans
  l'appariement par bilan (départages du classement inchangés).

## Vérification
- `make re` sans warning ; valgrind 0 erreur 0 fuite.
- Bancs d'essai sur une copie de `data/` :
  - double élimination 8, 16, 13 joueurs : colonne de chaque match du haut = celle du
    tour du bas qui prend son perdant ; simulation complète identique à avant (mêmes
    places) ; « Partir de… » double 2 à 64 : mêmes rencontres et places qu'avant ;
  - parties : double, « Haut » seul → finale du haut jouée, aucun match du bas ; « Bas »
    ensuite ; suisse « 2-0 » seul ; groupe A seul ;
  - suisse par bilan, 16 joueurs 3/3 : après ronde 3 2-0 et 1-1 seuls, « Ronde 4 : 2-1 »
    jouable ; tout simulé jusqu'au bout = 8 qualifiés, 8 éliminés ; rejouer la phase
    (stage_build) après chaque manche redonne les mêmes appariements ; 310 joueurs 8/8
    (impairs, descentes, exempts) jusqu'au bout ; la suisse existante de l'auteur
    rejouée à l'identique (par ronde).
- Dans l'appli (par l'auteur) : affichage d'une double élimination de 16, fenêtre de
  simulation (ligne « Partie »).
