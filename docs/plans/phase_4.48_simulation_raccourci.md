# Phase 4.48 : simulation, réglages gardés et raccourci S

## Contexte

`data/Features_and_bugs.md` du 2026-12-10 (10:07) :
- **Bug** : « Le menu simulation ne se souvient pas des changements effectués sur les paramètres. »
- **Feature** : ouvrir la simulation avec la touche S, Entrée la lance.

### Cause du bug (lue dans `src/scene/tournament/tournament_sim_view.c`)
Seule la ligne « Probabilités » est gardée (`settings.sim_base`). Le reste est perdu :
- `tour_sim_open` remet à chaque ouverture la partie à « Tout » et la colonne à celle du prochain match ;
- `tour_sim_open` appelle `tour_show_phase`, qui met `navigate` à 0 **avant** le test qui garde « Ce match » :
  ce choix repasse donc toujours à « Jusqu'à », et le match choisi au clavier (Tab) est perdu ;
- `start` écrase la partie quand « Fin du tournoi » est choisi ;
- « Jusqu'où » vit dans `tourscene_t`, détruite en quittant l'écran des tournois.

## Commit 1 : fix, les réglages sont gardés

| Réglage | Gardé | S'il n'est plus possible |
|---|---|---|
| Probabilités | sur disque (déjà le cas) | - |
| Jusqu'où | sur disque, `sim_scope` dans `settings.tsv` (défaut « Jusqu'à ») | « Fin du tournoi » sans phase prévue restante : « Fin de la phase » affiché, choix d'origine conservé |
| Colonne | jusqu'à la fermeture de l'appli, pour la même phase du même tournoi | déjà jouée : colonne du prochain match |
| Partie | idem | plus de match à jouer : partie suivante qui en a un (Groupe A → Groupe B, Haut → Bas), sinon « Tout » |

- `include/song.h`, `src/data/db_settings.c` : `settings_t.sim_scope`, lecture bornée à `SIM_TOURNEY`, écriture, défaut `SIM_UPTO`.
- `include/scene.h`, `include/app.h` : `sim_keep_t {tour, phase, col, part}` dans `app_t`, à la place de
  `tourscene_t.sim_col` / `sim_part`. `tourscene_t.sim_scope` reste la valeur effective ; un clic écrit les deux
  et sauvegarde (`db_save_settings`), comme `base_row`.
- `src/library/tournaments/stage_part.c` : `stage_part_follow(st, part)`, qui applique la règle « partie suivante »
  avec `stage_parts`, `part_before` et `stage_next_part`.
- `tournament_sim_view.c` :
  - `tour_sim_open` n'appelle `tour_show_phase` que si la dernière phase n'est pas déjà affichée (onglet et page) :
    curseur, mode clavier et défilement restent en place ;
  - « Ce match » n'est plus remplacé : match du curseur clavier, sinon le prochain (déjà fait par `start`) ;
  - « Fin du tournoi » ignore la partie sans l'écraser ;
  - changer de partie ramène la colonne à la première jouable si elle était avant (sinon « Lancer » ne fait rien).

## Commit 2 : feat, S ouvre la simulation, Entrée la lance

**Conflit** : S est déjà « Lecture aléatoire » partout. Sur la page d'un tournoi, S simulera ;
ailleurs (écran d'un match compris), S reste la lecture aléatoire.

- `include/song.h`, `src/core/shortcuts.c` : `SC_SIMULATE`, `{"key_simulate", "Tournois : simuler", sfKeyS, 0}`,
  réglable comme les autres. `shortcut_run` ne fait rien pour cette touche en mode `TOUR_BRACKET`
  (même sans match à simuler, pour ne pas changer la lecture par surprise).
- `src/scene/tournament/tournament_scene.c`, `key()` :
  - page d'un tournoi (tous les onglets, hors renommage) : S ouvre la fenêtre, aux mêmes conditions que le bouton
    « Simuler » (condition sortie de `simulate()` dans une fonction commune) ;
  - fenêtre ouverte : Entrée lance (`start` exposée en `tour_sim_start`), S ou Échap ferme ;
  - simulation en cours ou fenêtre des manches ouverte : S et Entrée sans effet.
- `src/scene/settings/settings_scene.c` : « simuler » et un raccourci du lecteur peuvent partager une touche
  (sinon S ne pourrait plus être remis) ; les autres doublons restent refusés. Lignes de 46 à 43 px :
  la 15ᵉ ne tient pas avec les messages en 16:9.
- `src/scene/tournament/tournament_view.c` : touche écrite dans le bouton, « Simuler (S) », d'après le réglage.

## Documentation
`docs/plans/phase_4.48_simulation_raccourci.md` (copie de ce plan) et `CLAUDE.md` (phase 4.48, ligne `settings.tsv`,
raccourcis), dans les commits concernés.

## Vérification
1. `make re` sans warning.
2. Banc d'essai hors écran (scratchpad, **copie** de `data/`, fenêtre cachée, événements passés par `global_event`
   pour tester le conflit de S) :
   - chaque réglage changé, fenêtre fermée puis rouverte ; écran quitté puis rouvert ; appli relancée pour « Jusqu'où » ;
   - « Ce match » avec un match choisi par Tab : c'est bien lui qui est joué ;
   - partie et colonne épuisées (groupes, suisse, double élimination), « Fin du tournoi » puis retour à la partie ;
   - S, Entrée, Échap dans la fenêtre ; S pendant un renommage écrit « s » ; S ailleurs change toujours l'aléatoire ;
   - « Annuler la simulation » rend le tournoi d'avant ;
   - captures de la fenêtre, de la page et des Paramètres en 16:9 et 16:10.
3. `valgrind --leak-check=full` sur ce banc : 0 erreur, 0 fuite venant du projet.
4. Deux commits, sans push.
