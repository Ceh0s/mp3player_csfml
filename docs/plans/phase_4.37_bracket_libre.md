# Phase 4.37 : bracket libre (éditeur de structure avec aperçu en direct)

## Contexte
La page « Formats » (4.34) crée, copie, modifie et supprime des formats, mais les quatre
types de phase ont leurs règles fixes : on ne peut pas dire qui rencontre qui, ni où
vont le gagnant et le perdant d'un match. L'auteur veut « l'organiser comme on veut » :
un **bracket libre** dessiné à la main, avec **aperçu visuel en direct**.

Choix de l'auteur (2026-12-07) :
- liens **clic puis clic** : clic sur un côté d'un match, puis clic gauche sur un match
  d'avant = son vainqueur arrive ici, clic droit = son perdant ; la source se choisit
  aussi avec « < > » dans le panneau du match ;
- places finales **automatiques et modifiables** (même place = partagée) ;
- **« Partir de… »** une élimination directe ou une double élimination de N joueurs.

Trois sous-étapes, un commit chacune ; plan recopié dans
`docs/plans/phase_4.37_bracket_libre.md`.

## 1. Modèle, enregistrement, moteur (commit 1)
**Modèle** (`include/tournament.h`) :
- `FMT_CUSTOM` (« Bracket libre », clé `custom`, jamais modulable).
- `bmatch_t { int col; int bo; int kind[2]; int value[2]; int place[2]; }` : source
  de chaque côté (`SRC_NONE`, `SRC_SEED` + tête de série, `SRC_WIN` / `SRC_LOSE` +
  indice du match), place donnée à la main au vainqueur / perdant qui ne vont nulle
  part (0 = auto).
- `format_t` gagne `nb_matches` et `bmatch_t matches[BRACKET_MAX]` (128 : une double
  élimination de 64 joueurs). Tableau fixe : `format_t` est copié par valeur partout
  (phases, modèles, `fmt_edit`, `stage_t`), pas de mémoire à suivre.

**Enregistrement** (`src/data/db_formats.c`) : colonne `bracket` en fin de
`FORMAT_COLUMNS` (formats, phases, phases des modèles l'ont donc toutes) : `-` pour
les autres types, sinon les matchs séparés par `;`, chacun `col,bo,s3,w5,0,2`
(`s` tête de série, `w` / `l` vainqueur / perdant du match n, `-` aucune). Colonne
absente des anciennes lignes : `db_format_parse` reçoit le nombre de champs lus
(`FORMAT_FIELDS` reste le minimum exigé).

**Moteur** (`src/library/tournaments/stage_custom.c`, appelé par `stage_build`) :
- matchs triés par colonne puis par ordre dans la colonne ; `round` = colonne,
  `match` = rang dans la colonne (clés des manches comme les autres formats) ;
- les côtés prennent leur tête de série (au-delà des joueurs de la phase = exempt),
  ou le vainqueur / perdant de leur source une fois décidé (`stage_settle` inchangé,
  un exempt perd tout de suite et va donc là où va le perdant) ;
- dessin : `col`, `y` = moyenne des matchs dont il reçoit un vainqueur, sinon sous
  le précédent, jamais plus haut que le précédent + une boîte ; `from[]` = sources
  « vainqueur » (traits) ; BO de chaque match (`need`) ;
- places (`custom_places`, aussi pour l'aperçu) : une sortie sans suite prend sa place
  manuelle, sinon l'automatique : colonnes de la dernière à la première, dans chacune
  les matchs de haut en bas dont le vainqueur ne va nulle part donnent une place au
  vainqueur puis au perdant (finale 1-2, petite finale 3-4), puis les perdants
  éliminés de la colonne se partagent les suivantes (5-8) ; même valeur = places
  partagées (`place` à `last`) ; `done` quand tous les matchs sont joués ;
- noms des tours : « Tour n » (`stage_round_name`) ; prochain match, navigation au
  clavier, simulation, classement final : géométriques / génériques, sans changement.
- `custom_from_single(fmt, n, third)` et `custom_from_double(fmt, n)`
  (`custom_from.c`) : mêmes placements que les formats d'origine (`seed_places`,
  règle de chute dans le bas de `stage_double.c` rendue publique), grande finale
  sans reset (un match conditionnel ne s'écrit pas dans un bracket libre).

Vérification du commit 1 : un tournoi de 8 joueurs en bracket libre tiré de
« élimination directe + 3e place », simulé jusqu'au bout, a le même déroulé de
places qu'un format d'origine (1, 2, 3, 4, 5-8) ; idem double élimination 8 (1, 2,
3, 4, 5-6, 7-8) ; relecture des TSV.

## 2. Éditeur avec aperçu (commit 2)
- Panneau des réglages (`tournament_format_panel.c`) pour ce type : « Matchs »
  (BO par défaut des nouveaux matchs), résumé « N joueurs · M matchs », bouton
  « Éditer le bracket » ; aussi depuis l'éditeur de modèle (même panneau).
- Nouveau mode `TOUR_BRACKET` (plein écran, `tournament_bracket_edit.c` +
  `_panel.c`) sur le format en cours d'édition (`fmt_edit` de la page, ou la phase
  du modèle ; pointeur + écran de retour dans `tourscene_t`). Retour (flèche, Échap)
  = revient au panneau, la copie de travail reste à enregistrer comme aujourd'hui.
- Aperçu = le moteur sans joueurs (`stage_custom` sur une phase vide), redessiné à
  chaque changement : boîtes et traits comme un vrai bracket (`tour_column_x/w`),
  numéro « M5 » au-dessus de chaque boîte, chaque côté écrit sa source
  (« TS 3 », « Vainqueur M2 », « Perdant M5 », « - »), places des sorties sans suite
  à droite de la boîte. Défilement vertical et en largeur comme le bracket
  (`scroll_t`, `x_pos`, Maj + molette).
- En haut : « Partir de… » (élimination directe / double, « - N + », 3e place ;
  remplace le bracket, deux clics s'il n'est pas vide), « + Colonne ». Sous chaque
  colonne : « + » ajoute un match en bas.
- Clic sur un côté = match et côté choisis (cadre blanc). Puis clic gauche sur un
  match d'une colonne d'avant = son vainqueur, clic droit = son perdant ; une sortie
  déjà utilisée est déplacée (l'ancien côté redevient « - »). Une ligne d'aide
  (geste invisible) : « Clic sur un côté puis sur un match : vainqueur, clic droit :
  perdant ».
- Panneau du match choisi (bas de l'écran) : « Matchs » BO1 / 3 / 5, chaque côté
  « < source > » (têtes de série 1 à N + 1, puis vainqueurs et perdants des colonnes
  d'avant), places du vainqueur / perdant s'ils ne vont nulle part (« - n + »,
  « Auto »), monter / descendre dans la colonne, déplacer d'une colonne (refusé si
  un lien passerait à l'envers), « Supprimer » (côtés qui en dépendaient → « - »).
- Problèmes affichés en rouge, le premier seulement : côté vide, tête de série
  sautée ou utilisée deux fois, aucun match.

## 3. Utilisation dans les tournois (commit 3)
- Ajout d'une phase et modèles : un bracket libre a autant de places que sa plus
  haute tête de série ; « Ajouter la phase » refusé s'il a un problème ou plus de
  joueurs cochés que de places (moins = exempts) ; idem nombre d'entrants d'un
  modèle.
- CLAUDE.md : phase 4.37, `tournament_formats.tsv` / `tournament_phases.tsv` /
  `tournament_plan_phases.tsv` (colonne `bracket`), architecture (`stage_custom.c`,
  `custom_from.c`, `tournament_bracket_edit.c`), `Features_and_bugs.md` point 3.

## Fichiers touchés
- `include/tournament.h`, `include/scene.h`, `include/mp3player.h` (colonnes,
  prototypes).
- `src/data/db_formats.c` (+ appels de `db_tournaments.c`, `db_plans.c`).
- `src/library/tournaments/` : `stage.c`, `stage_read.c`, `formats.c`,
  `stage_double.c` (règle de chute publique), nouveaux `stage_custom.c`,
  `custom_edit.c` (liens, ajout, retrait, déplacement, problèmes), `custom_from.c`.
- `src/scene/tournament/` : `tournament_format_panel.c`, `tournament_format_page.c`,
  `tournament_plan_edit.c`, `tournament_phase_new.c`, `tournament_scene.c`, nouveaux
  `tournament_bracket_edit.c`, `tournament_bracket_panel.c` ; Makefile.

## Vérification
- `make re` sans warning ; `valgrind --leak-check=full` : 0 erreur, 0 fuite ;
  `battles.log` inchangé.
- Crochet de captures temporaire (jamais commité) sur une copie de `data/` :
  éditeur vide → « Partir de… » double élimination 8 → aperçu identique au format
  d'origine ; ajout d'un match de repêchage à la main (clic puis clic), places
  modifiées ; enregistrement, relance, relecture ; tournoi créé avec ce format,
  simulé jusqu'à la fin, classement final cohérent avec les places choisies ; anciens
  fichiers sans colonne `bracket` relus sans perte.
