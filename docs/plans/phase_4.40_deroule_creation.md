# Phase 4.40 — Déroulé d'un tournoi prévu à la création

## Contexte
L'auteur ne peut pas prévoir plusieurs phases sans modèle : le « + » des onglets
(`tournament_tabs.c`) n'apparaît qu'une fois la dernière phase jouée, donc soit il
passe par un modèle fait avant (page « Formats »), soit il se contente d'un seul format,
pas fait pour désigner seul un vainqueur (suisse, groupes). Choix de l'auteur : régler
les phases **à la création** du tournoi, comme dans l'éditeur de modèle, sans enregistrer
de modèle. Le « + » d'après reste tel quel.

Plan copié dans `docs/plans/phase_4.40_deroule_creation.md`, section en tête du plan de
CLAUDE.md (+ Architecture / Données). Deux commits.

## 1. Déroulé propre au tournoi (commit 1, sans changement visible)
- `tournament_t.planned` (`tplan_t` intégré : phases + entrants ; id/nom inutilisés),
  libéré avec le tournoi (`plan_phases_free`, `tournament.c` ligne ~52).
- `tournament_plan(lib, tour)` (`tournament_plan.c`) : `&tour->planned` s'il a des
  phases, sinon `plan_by_id(lib, tour->plan)` (anciens tournois tirés d'un modèle).
  Remplace `plan_by_id(lib, tour->plan)` dans `tournament_plan_next` et `plan_left`
  (`tournament_sim_view.c`, « Fin du tournoi »).
- Nouveau fichier `data/tournament_planned.tsv` (tournoi, phase, entrants, puis le
  format : `db_format_write` / `db_format_parse` comme `db_plans.c`), écrit par
  `db_save_tournaments`, lu après `tournaments.tsv` (`db_all.c`). Absent = aucun.
- Un tournoi créé avec un modèle en reçoit désormais une **copie** (`plan_copy`) : changer
  le modèle ensuite ne touche plus un tournoi en cours ; `tour->plan` garde l'id.

## 2. Écran de création (commit 2)
- Le brouillon a son déroulé : `tourscene_t.draft_plan` (vide au départ, libéré par
  `tour_back_to_list`, `tour_create_done` et la destruction de la scène).
- Ligne du bas de la colonne gauche (`plan_row`, `tournament_create.c`) :
  « < Modèle : nom > » charge une **copie** du modèle dans `draft_plan` (et coche les N
  premiers comme aujourd'hui, `plan_checks`), puis bouton « Phases : N » qui ouvre le
  panneau de droite (`phases_open`, exclusif avec pool et régions, comme eux).
- Panneau de droite = l'éditeur de phases du modèle, rendu commun :
  `tournament_plan_edit.c` passe `phases` / `phase_row` / `phase_settings` en fonctions
  qui prennent le `tplan_t *` et l'index de phase ouverte (`tour_plan_phases(app, plan,
  &open)`), utilisées par la page « Formats » (`scene->plan_edit`) et la création
  (`scene->draft_plan`) ; mêmes positions (x 1000, colonne de droite de la création).
  Premier « + » sur un déroulé vide : phase 1 au format par défaut avec entrants = cochés.
  En haut du panneau : « Enregistrer comme modèle » (nom du tournoi, `plan_add` +
  `db_save_plans`).
- Règles inchangées, lues sur `draft_plan` au lieu du modèle : `count_ok` (cochés = somme
  des entrants, sinon « x / y joueurs »), `tournament_regions.c` (quota = total),
  premier problème d'un bracket libre en rouge (`problems`).
- `tour_create_done` : `plan_copy(&tour->planned, &scene->draft_plan)` ; avec un déroulé,
  `tour_plan_launch` lance la phase 1 comme avec un modèle ; sans, l'écran de la première
  phase comme avant.
- L'éditeur de bracket ouvert depuis une phase du panneau revient à la création
  (`bedit.from = TOUR_CREATE`) ; aucun `realloc` de `draft_plan` pendant qu'il est ouvert.

## Vérification
- `make re` sans warning ; valgrind 0 erreur 0 fuite (création avec déroulé, retour sans
  créer, bracket libre ouvert depuis le panneau).
- Banc d'essai sur une copie de `data/` : tournoi créé avec 2 phases (suisse puis
  élimination directe 8), écrit puis relu (`tournament_planned.tsv`), simulé « Fin du
  tournoi » : la phase 2 est ajoutée avec les 8 qualifiés.
- Ancien tournoi lié à un modèle : toujours sa phase suivante préremplie.
- Dans l'appli : modèle chargé puis modifié (n'altère pas le modèle), « Enregistrer comme
  modèle », déroulé vide = comportement d'avant.
