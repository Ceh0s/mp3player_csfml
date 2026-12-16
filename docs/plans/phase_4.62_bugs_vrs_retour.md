# Phase 4.62 — Bugs

Liste `data/Features_and_bugs.md` du 2026-12-16, découpée en quatre phases (4.62 à 4.65).

Décisions de l'auteur :
- boucle désactivée : l'aléatoire continue sans fin, la lecture dans l'ordre s'arrête au dernier titre ;
- stats des participants : classement au choix, gardé entre deux lancements ;
- simulation d'un tournoi VRS : même classement que ces stats ;
- « contre le top N » : le VRS juste avant le tournoi du match.

## Plan

1. **Volume sur J'aime / Je n'aime pas** : les deux sont dessinés à x = 1420. `library_play_modes`
   (`library_modes.c`) décale la barre de volume à droite des avis (x ≈ 1560, largeur ≈ 320).
2. **Ligne des qualifiés (suisse)** : `tournament_swiss.c` ne compte les qualifiés qu'une fois la
   phase finie. Avant la fin, prendre le nombre attendu avec `one_outgoing`
   (`phase_outgoing.c`) ; pas de ligne s'il est inconnu (victoires ≠ défaites).
3. **Stats vides** : un tournoi VRS lit le classement « Général » (43 battles par catégorie hors
   « Tout confondu », contre 640 dans celui de la Playlist du Gueux), et `app->arena` repart sur
   « Général » à chaque lancement.
   - Onglet Participants : `board_picker` (`board_bar.c`) à côté de « Tout déplier » ; stats lues
     dans `app->arena.board`, `stat_vals` remis à -3 quand il change.
   - Classement de l'arène gardé dans `settings.tsv` (`arena_board`), vérifié par `board_by_id`
     au chargement.
   - `tournament_sim.c` : `sim_t` reçoit le classement à lire (celui de l'arène pour un tournoi
     VRS, sinon la source). Qualité / défaut au vote : inchangé.
4. **Retour sur la page Participants** : `tour_init` rouvre toujours la phase. Garder dans `app`
   l'onglet, la phase, le défilement et les cartes dépliées (`tour_keep_t`, comme
   `ranking_keep`), rendus si c'est le même tournoi. Même défaut sur « Classement VRS » (retour à
   la liste) : corrigé avec.

## Vérification
captures de la barre de lecture et d'une suisse en cours ; stats remplies dès le
  lancement ; aller-retour Participants → page d'une musique.
