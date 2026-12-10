# Phase 4.50 : les joueurs tirés restent quand les phases changent

## Contexte
Bug (`data/Features_and_bugs.md` du 2026-12-10, 10:35) : à la création d'un tournoi, après un tirage « Selon le tier »,
créer des phases puis revenir à la liste montre les X premiers cochés au lieu des joueurs tirés.

**Cause** : rien ne retient comment les joueurs ont été choisis.
- `tour_create_phases_view` appelle `tour_plan_checks` dès que le total des entrants change (joueurs tirés du VRS).
  Ajouter la première phase suffit : le total passe de 0 à N. `tour_vrs_invite` recoche alors les N premiers.
- Même perte avec « - N + », un modèle choisi, ou les têtes de série changées (`tour_candidates` refait la liste).
- Les cases cochées à la main sont perdues de la même façon.

## Comportement voulu

| Joueurs choisis | Quand les phases, N ou le modèle changent |
|---|---|
| Par défaut | comme aujourd'hui (N premiers, ou invités des régions) |
| Tirés « Selon le tier » | même N, même tier : mêmes joueurs. Sinon le même tirage est ajusté : seuls quelques joueurs changent, et revenir au réglage d'avant redonne les mêmes |
| Cochés à la main (aussi après un tirage, « Tout cocher », « Aucun ») | jamais touchés par les phases ni le modèle ; « 32 / 40 joueurs » dit ce qui manque, comme aujourd'hui. « - N + » ajoute le meilleur non coché ou retire la dernière tête de série |

- Changer les têtes de série change l'ordre, plus les joueurs.
- Un nouveau clic sur « Selon le tier » refait un vrai tirage.
- Changer de source, de type (musiques / artistes) ou de régions repart du choix par défaut.

## Réalisation (un commit)
- `include/scene.h` : `tourscene_t.picked` (`PICKED_AUTO`, `PICKED_TIER`, `PICKED_HAND`) et `tour_cand_t.luck`, la part
  de hasard de chaque joueur, tirée au clic sur « Selon le tier » puis gardée.
- `src/library/tournaments/tournament_tier.c` : `tier_pick` reçoit ces valeurs au lieu de les tirer ; `noise()` devient
  `tier_luck()`. Probabilités inchangées.
- `src/scene/tournament/tournament_players.c` :
  - `tour_check_tier` séparé en deux : tirer les `luck` (bouton), puis appliquer (bouton et changements). L'application
    travaille sur une copie triée, et ne réordonne la liste que si les joueurs changent (échanges de têtes de série et
    ordre au hasard gardés) ;
  - `by_strength` départage les ex æquo par id : sans cela, le même tirage pourrait donner d'autres joueurs ;
  - `check_click` et `check_all` passent en `PICKED_HAND` ; `count_set` suit le tableau ci-dessus.
- `src/scene/tournament/tournament_create.c` : `tour_plan_checks` suit `picked` ; `seeding` refait la liste en reprenant
  cases, phase d'entrée et `luck` de chaque joueur par son id.
- `src/scene/tournament/tournament_create_phases.c` : en mode tiré, entrants ou tier d'une phase changés = tirage ajusté,
  quelle que soit la source.
- **Retour** (`escape` et flèche de la création) : ferme d'abord le panneau ouvert à droite (phases, régions, pool).
  Aujourd'hui, Échap depuis « Phases » quitte la création et perd tout le tournoi en cours.

Documentation : `docs/plans/phase_4.50_tirage_garde.md` et `CLAUDE.md`.

## Vérification
1. `make re` sans warning.
2. Banc d'essai hors écran sur une **copie** de `data/`, par de vrais clics, source VRS puis playlist :
   - tirage, ajout d'une phase, retour : mêmes joueurs (le bug, vérifié d'abord sur le code actuel) ;
   - deuxième phase avec entrants et tier propre : bon total, puis réglage remis : mêmes joueurs qu'au début ;
   - N + 1 puis N − 1, modèle, têtes de série changées : sélection gardée comme dans le tableau ;
   - cases à la main puis phases ; « Aucun » ; choix par défaut inchangé ;
   - tournoi créé : ses joueurs sont ceux affichés, chacun entre à sa phase ;
   - Échap et flèche depuis chaque panneau.
3. Répartition du tirage (310 joueurs, 32 invités, chaque tier) comparée avant / après.
4. `valgrind --leak-check=full` : 0 erreur, 0 fuite.
