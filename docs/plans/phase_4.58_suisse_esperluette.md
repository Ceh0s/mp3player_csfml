# Phase 4.58 — `Features_and_bugs.md` du 2026-12-10 (neuvième liste)

## Context
L'auteur a ajouté à `data/Features_and_bugs.md` trois suggestions (miniatures dans le tableau
de la ronde suisse, colonnes de la suisse centrées en forme « <> », « A & B » reconnu comme deux
artistes) et deux bugs (participants cochés remontés en haut de la liste à la création d'un
tournoi ; « Meilleure place » du Peak). Réponses de l'auteur : UND3RGROUND est bien 2e au VRS
aujourd'hui, donc le calcul du Peak est juste et seul le libellé trompe ; pour « & » : séparé
tout seul si chaque moitié est déjà un artiste, sinon à vérifier, avec les deux propositions
(artiste entier / artistes séparés).

Un commit par point, `make re` sans warning, valgrind 0 fuite. Plan copié dans
`docs/plans/phase_4.58_suisse_esperluette.md`, phase ajoutée en tête du plan de CLAUDE.md
(et ligne `artist_split` de l'architecture : « & » n'est plus « jamais coupé »).

## 1. Bug : cochés remontés en haut (création d'un tournoi)
Cause : `tour_cands_by_entry` (`src/scene/tournament/tournament_players.c:135`) range toute la
liste par `entry` décroissant ; avec des phases prévues, `tour_tier_fit`
(`tournament_draw.c:118-130`) donne `entry >= 1` à chaque tiré et 0 aux autres → tous les
cochés passent devant. Déclenché par « - N + » (`count_set` → `tour_plan_checks`), l'éditeur
des phases, le tier, les têtes de série.
Correction : ne réordonner **que les cases déjà occupées par des cochés** (`entry > 0`) : relever
leurs indices, trier ces seuls joueurs par `entry` décroissant (stable), les réécrire dans les
mêmes cases. Les non cochés ne bougent pas, les tirés d'une phase plus tardive restent devant
les autres cochés (têtes de série, 4.45). Vérifier avant que la tête de série = rang parmi les
cochés (sinon garder les entry ≥ 2 en tête des cochés uniquement, même idée).

## 2. Peak : libellé de « Meilleure place »
`src/scene/tournament/tournament_vrs.c:308` : `title(app, 1550, "Meilleure place", "Et son
tournoi")` → « Meilleure place VRS » / « Après le tournoi ». Aucun changement de calcul
(`vrs_peak.c` vérifié : même résultat que `vrs_build` au dernier tournoi).

## 3. Miniatures dans le tableau de la suisse
`row()` de `src/scene/tournament/tournament_groups.c:61-88` (partagé avec les groupes, ce qui
est voulu) : dans `if (rank)`, `widget_image(app, image_get(app, rank, 1), {rect[0] + 44,
rect[1] + 5, 26, 26}, rank->artist != NULL)` comme `side()` de `tournament_bracket.c:73`, nom
décalé à `rect[0] + 76`, largeur − 32. Lignes de 36 px : rien d'autre à bouger.

## 4. Colonnes de la suisse centrées (« <> »)
Les y viennent seulement de `swiss_place_round` (`src/library/tournaments/stage_swiss.c:83`,
toujours à partir de 0) ; dessin, liens, clavier, défilement lisent `m->y` / `st->height`
tels quels. Dans `swiss_build`, après la boucle des rondes (et l'appariement par bilan,
`swiss_bilan.c:264`) : passe finale = bas de chaque ronde jouée, `H = max(hauteur du tableau,
bas des rondes)` → `st->height`, puis chaque match de la ronde r décalé de `(H − bas_r) / 2`
(l'étiquette « 2-1 » suit, dessinée depuis la boîte). Phase découpée (`stage_split.c:156`
`join`) : chaque partie est centrée dans sa propre hauteur, déjà empilée par `part->height`.
Une ronde par bilan à moitié appariée se recentre quand le reste arrive (accepté).
Contrôle : `stage_read.c:84`, `stage_part.c:135` départagent par y dans une colonne : ordre
inchangé par un décalage uniforme.

## 5. « A & B » : deux artistes
`src/library/artists/artist_split.c` :
- `artist_split_parts` : séparateur `,` si le nom en a une, sinon ` & ` (découpe à la main
  sur la sous-chaîne). `artist_split_apply` et `download_split_view.c` en profitent tels quels.
- `artist_split_state` : porte d'entrée = virgule **ou** « & » (≥ 2 parties, lié). Choix gardé
  d'abord (`split_choice_find`) ; nom à virgule : règles actuelles ; nom à « & » sans
  virgule : 1 si toutes les parties existent (`all_known`), sinon 2 (« À vérifier »).
  « Becky Hill, Chase & Status » : la virgule d'abord, puis « Chase & Status » examiné à son
  tour (à vérifier).
- `artists_split_auto` : deux passes (virgules, puis « & ») pour que les parties créées par la
  première soient vues dans le même rafraîchissement.
- Commentaire d'en-tête mis à jour.
- `edit_main.c:21-23` : un nom à « & » enregistré à la main dans l'édition est aussi gardé
  (`split_choice_set(..., 1)`), comme un nom à virgule.
- **Deux propositions sur la page d'une musique** (`src/scene/edit/`, près de la ligne des
  suggestions de titre `edit_suggest.c`) : pour chaque artiste de la musique à l'état 2, une
  ligne « A & B » avec « Séparer » (« A », « B ») et « Garder entier », mêmes effets que
  « À vérifier » (`split_choice_set` puis `library_changed` / `db_save_splits`). Textes courts,
  rien d'autre.
Effet attendu sur les données : « Gost & Perturbator » séparé seul, les 14 autres noms à « & »
dans « À vérifier » (un clic chacun pour les duos).

## Verification
- `make re` (0 warning) ; `valgrind --leak-check=full ./MP3player` : 0 erreur, 0 fuite.
- Banc hors écran sur une copie de `data/` (mémoire « Driving the app ») :
  - création d'un tournoi avec phases prévues et « Selon le tier », puis « - N + » : les cochés
    restent à leur place VRS ; capture.
  - Classement VRS → Peak : nouveaux libellés.
  - tournoi en ronde suisse (existant + suisse à 16 / 32, et par bilan) : miniatures dans le
    tableau, colonnes centrées, navigation clavier ← / → / ↑ / ↓ et simulation inchangées ;
    tableau des groupes avec miniatures.
  - après lancement : « Gost & Perturbator » devenu deux artistes, 14 noms dans « À vérifier »,
    « Séparer » / « Garder entier » depuis la page d'une musique, choix gardé dans
    `artist_splits.tsv` ; Elo / stats d'artistes rejoués sans erreur.
- Un commit par point (5), sans push.
