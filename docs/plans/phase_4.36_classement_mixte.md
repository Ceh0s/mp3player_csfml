# Phase 4.36 : classement mixte (VRS + Elo)

## Contexte
Dernier morceau de la phase 4.32 (décision de l'auteur du 2026-12-03 : « un troisième
classement mélangeant les deux scores »). La phase 4.35 a livré le VRS, les invitations par
région et la simulation ; `Features_and_bugs.md` n'a plus d'entrée ouverte.

Choix de l'auteur (2026-12-07) :
- mélange par **rangs en pourcentage** (insensible aux échelles : VRS 400–2000, Elo ~1500
  ou somme pour TOTAL), moyenne pondérée ;
- **poids réglable**, 50/50 par défaut, gardé dans `settings.tsv` ;
- poule = **joueurs classés au VRS** ; Elo = catégorie de l'arène (`app->arena.category`,
  TOTAL possible) ; sans battle dans la catégorie : 0 % côté Elo ;
- usages : écran « Classement VRS » (bascule « VRS / Mixte »), **simulation** (base
  « Mixte »), et **invitations / têtes de série** d'un tournoi tiré du VRS **seulement si
  la bascule de l'écran VRS est sur « Mixte »**.

Un commit, plan recopié dans `docs/plans/phase_4.36_classement_mixte.md`.

## Calcul (`src/library/vrs/vrs_mixed.c`)
- `vrs_t` gagne `double elo` (rating dans l'arène, `-1` sans battle) et `double mixed`
  (0 à 100).
- `void vrs_mix(library_t *lib, arena_t const *arena, int weight, vrs_t *vrs, int nb)` :
  1. Elo de chaque joueur : `rank_t` depuis l'id (`song_resolve(song_by_id)` /
     `artist_by_id`, comme `rating()` de `tournament_sim.c`), `elo_score(lib, arena,
     &rank)` ; `rank.battles == 0` → pas d'Elo.
  2. % VRS = part des autres joueurs du VRS sous lui (ex æquo pour moitié, 50 s'il est
     seul) — même règle que `elo_percent` (`src/elo/elo_percent.c`), calculée par tri +
     recherche (pas O(n²)).
  3. % Elo = même règle parmi ceux qui ont un Elo ; sans Elo : 0.
  4. `mixed = weight / 100 × %VRS + (1 − weight / 100) × %Elo` (`weight` = part du VRS).
- `void vrs_sort_mixed(vrs_t *vrs, int nb)` : tri par `mixed` décroissant (puis points).
- Arène utilisée : `{type, classement, app->arena.category}` avec classement = région
  affichée (écran), Général (création), `tournament_board(tour)` (simulation).

## Réglages (`settings_t`, `db_settings.c`)
- `vrs_mixed` (0/1, bascule de l'écran VRS) et `mix_weight` (0 à 100 par pas de 10,
  défaut 50) ; `sim_base` accepte `SIM_MIXED` (3).

## Écran « Classement VRS » (`tournament_vrs.c`)
- Ligne du titre, à droite : « VRS » / « Mixte » (`tour_choice`), enregistré.
- En mode Mixte, sur la même ligne : « - VRS 50 % + » (poids, pas de 10) et
  « < catégorie > » (catégorie de l'arène ; la fonction `next_category` de
  `tournament_create.c` devient publique, `tour_next_category`, pour être partagée).
- Colonnes en mode Mixte : place, image, nom, « Mixte » (« 78,4 % »), « VRS » (points),
  « Elo » (rating arrondi ou « - ») ; places partagées au même dixième ; lignes triées par
  `mixed` (le tableau `vrs_rows` est retrié, les places de région restent comptées entre
  ses membres). Recalcul à chaque changement de type, région, poids ou catégorie.

## Création depuis le VRS (`tournament_regions.c`, `tournament_create.c`)
- Si `vrs_mixed` : après `tour_vrs_load`, `vrs_mix` (Général, catégorie de l'arène) puis
  `vrs_sort_mixed` ; `cand->rank.rating = mixed`.
- `vrs_invite` choisit et pèse par une valeur : `vrs_invite_t.mixed` (1 = `mixed` au lieu
  de `points`) pour la force des régions ; l'ordre de parcours est celui du tableau, déjà
  trié.
- Têtes de série : bouton « Mixte » au lieu de « VRS » ; `seeding = 3` (`mixed` dans
  `tournaments.tsv`, `seeding_keys` passe à 4 entrées). Entrée des joueurs : `ENTRY_VRS`
  inchangée (invités par le système VRS).

## Simulation (`tournament_sim.c`, `tournament_sim_view.c`)
- Quatrième base « Mixte » (`SIM_MIXED`) ; boutons resserrés : « Catégories » / « VRS » /
  « Les deux » / « Mixte ».
- Au lancement avec cette base : `tour_vrs_load` puis `vrs_mix` (arène
  `{type, tournament_board(tour), app->arena.category}`).
- Chance = formule Elo sur `400 + 16 × mixed` (même fourchette que le VRS) ; non classé =
  400.

## Fichiers touchés
- `include/tournament.h` (`vrs_t.elo`, `vrs_t.mixed`, `vrs_invite_t.mixed`, `SIM_MIXED`),
  `include/song.h` (`settings_t`), `include/mp3player.h` (prototypes).
- Nouveau `src/library/vrs/vrs_mixed.c` ; retouches `vrs_quotas.c`,
  `tournament_sim.c`, `src/data/db_settings.c`, `tournament.c` (clés de seeding).
- Scène : `tournament_vrs.c`, `tournament_regions.c`, `tournament_create.c`,
  `tournament_sim_view.c` ; Makefile ; CLAUDE.md (phase 4.36, `settings.tsv`,
  `tournaments.tsv`, architecture `vrs/`, étape 3 de la 4.32 marquée faite).

## Vérification
- `make re` sans warning ; `valgrind --leak-check=full` : 0 erreur, 0 fuite ;
  `battles.log` inchangé (md5).
- Dans l'appli, crochet de captures temporaire (jamais commité) sur une copie de `data/`
  dans le scratchpad :
  - écran VRS en Mixte : poids 0 % = ordre de l'Elo, 100 % = ordre du VRS ; changer
    catégorie / région recalcule ;
  - création depuis le VRS avec la bascule sur Mixte : invités et têtes de série dans
    l'ordre mixte, bouton « Mixte » ; bascule sur VRS : retour à l'ordre des points ;
  - simulation base « Mixte » jusqu'à la fin d'une phase ;
  - relance : `vrs_mixed`, `mix_weight`, `sim_base` relus.
