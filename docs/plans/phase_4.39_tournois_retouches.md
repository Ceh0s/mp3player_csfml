# Phase 4.39 — Tournois : `Features_and_bugs.md` du 2026-12-08

## Contexte
L'auteur a ajouté à `data/Features_and_bugs.md` trois suggestions et un bug, tous sur les
tournois :
1. voir les manches d'un match (catégorie gagnée par qui, ce qui reste à jouer) ;
2. ronde suisse : savoir à l'avance à partir de quelle ronde on peut être éliminé ;
3. ajout rapide des participants selon le **tier** du tournoi (hiérarchie à la CS) ;
- bug : « simuler jusqu'à la fin d'un tour » n'a simulé que le match en cours (ronde 8 de
  la suisse).

Choix de l'auteur : fenêtre au clic (point 1) ; tiers en tranches avec refus au hasard
(point 3) ; le tier ne compte pas dans le VRS.

Plan copié dans `docs/plans/phase_4.39_tournois_retouches.md`, puis une section
« Phase 4.39 » ajoutée en tête du plan de CLAUDE.md (et les fichiers nouveaux dans
Architecture / Données). Cinq sous-étapes, chacune vérifiée (`make re` sans warning,
valgrind 0 erreur 0 fuite) et commitée à part.

## 0. Bug de la simulation (commit 1)
Données de l'auteur : « ESL Global Select », 310 joueurs, suisse modulable → 8 V / 8 D,
15 rondes ; ronde 8 (index 7) : 6 manches à la main puis 156 simulées, donc la simulation
a fini par passer. Dans `src/scene/tournament/tournament_sim_view.c`, `next_match` en
`SIM_UPTO` est correct ; mais `sim_scope` reste celui de la dernière fois (`SIM_MATCH` au
départ) et les flèches `<` `>` de la colonne (`scope_row`) changent `sim_col` **sans**
cocher « Jusqu'à » : choisir la colonne puis « Lancer » ne simule que « Ce match ».
- D'abord reproduire : copie de `data/` dans le scratchpad, petit programme de test (lié
  aux objets de `src/library/tournaments/`) qui rejoue la boucle de `tour_sim_update` en
  `SIM_UPTO` sur la colonne de la ronde 8, pour écarter une autre cause (BO3 des matchs
  décisifs, exempts). Si une autre cause apparaît, la corriger elle.
- Correction : `<`, `>` et le nom de la colonne cochent `SIM_UPTO` ; à l'ouverture
  (`tour_sim_open`), « Ce match » n'est gardé que si le mode clavier vise une rencontre,
  sinon on repart sur « Jusqu'à » la colonne du prochain match (= fin du tour en cours).

## 1. Manches d'un match (commits 2 et 3)
**Lecture** (`src/library/tournaments/tournament_game.c`) :
- `tournament_match_games(tour, st, index, out)` : indices des manches du match, dans
  l'ordre, par `st->first` / `st->order` (comme `tournament_sim_match`,
  `tournament_sim.c`).
- `tournament_left_categories(lib, tour, st, index, out)` : catégories de la pool
  (`tournament_in_pool`) pas encore jouées dans ce match (réutilise `played`) ; vide si
  la catégorie n'est pas tirée (`!tour->drawn`).

**Fenêtre d'un match fini** (`src/scene/tournament/tournament_match_info.c`, nouveau) :
- `match_box` (`tournament_bracket.c`) : un match joué (vainqueur, ni exempt ni caché)
  devient cliquable → `tourscene_t.info = index` (-1 = fermée). Le clic sur un match
  jouable joue toujours le match.
- Fenêtre par-dessus comme celle de la simulation (`tour_sim_panel` : même fond, croix à
  droite, clics avalés par `tour_bracket_view`) : nom du tour (`stage_round_name`), les
  deux noms et le score, puis une ligne par manche : « Manche n · catégorie · gagnant »,
  en bleu si simulée (`sim_color`). Échap la ferme (`escape` de `tournament_scene.c`),
  un clic hors d'elle aussi ; fermée par `tour_refresh` / changement de phase.

**Match en cours** (`tournament_match.c`) : sous l'en-tête, les manches déjà jouées
(même ligne que la fenêtre, partagée : `tour_game_line`) et « Reste : cat1, cat2… »
(coupé par `widget_fit`) quand le match a déjà une manche. Vérifier la place en 16:9 et
21:9 (cartes à `BATTLE_CARD_Y`).

## 2. Ronde suisse : rondes décisives (commit 4)
Avec V victoires et D défaites (format résolu par `format_resolve`, donc selon le nombre
de joueurs si modulable) : premier qualifié possible à la ronde V, premier éliminé à la
ronde D, au plus V + D − 1 rondes.
- `swiss_info(fmt, buf)` dans `stage_swiss.c` : « 8 V pour passer, 8 D pour sortir ·
  éliminations dès la ronde 8 · 15 rondes au plus ».
- Page d'un tournoi : ligne grise au-dessus du tableau de la suisse
  (`tournament_swiss.c`, `tour_swiss_draw`), visible dès la ronde 1.
- Ajout d'une phase (`tournament_format_panel.c`, `tour_format_settings`) : quand le
  format est une suisse et que le nombre de joueurs cochés est connu, même ligne calculée
  sur une copie résolue au nombre de cochés (sinon rien : la page « Formats » n'a pas de
  joueurs).

## 3. Tier du tournoi et ajout rapide (commit 5)
**Donnée** : `tournament_t.tier` (0 = aucun, 1..4 = S, A, B, C) ; nouvelle colonne en
fin de ligne de `tournaments.tsv` (absente des anciennes lignes = aucun ;
`src/data/` : lecture / écriture des tournois). Tableau `const` des tiers (lettre, rang
visé en part du classement : S 0 %, A 10 %, B 25 %, C 50 %) dans
`src/library/tournaments/tournament_tier.c` (nouveau).

**Création** (`tournament_create.c`) : ligne « Tier : < S > » (« aucun » par défaut).
Affiché ensuite à côté du nom du tournoi (page, liste des tournois).

**Ajout rapide** (`tournament_players.c`, `quick_rows`, à côté de « Les N premiers ») :
bouton « Selon le tier » (grisé sans tier) qui décoche tout puis coche N joueurs (N du
champ existant) :
- candidats dans l'ordre du classement source (`tour_cands_order`, Elo ; VRS quand
  « Tirés de » vaut VRS) ;
- `tier_accepts(tier, rank, nb)` : rang en part du classement p comparé au rang visé t ;
  au-dessus de t (trop fort pour le tier), chance qui baisse avec l'écart (refus) ; à
  partir de t, chance haute ; on parcourt jusqu'à N acceptés, puis on complète par les
  suivants s'il en manque ;
- têtes de série ensuite comme d'habitude (ordre des cochés).
Les invitations par région du VRS (`tournament_regions.c`) ne changent pas.

## Vérification
- `make re` sans warning ; `valgrind --leak-check=full ./MP3player` : 0 erreur, 0 fuite,
  en ouvrant la fenêtre d'un match, un match en cours, une suisse, une création avec tier.
- Bug : programme de test sur la copie de `data/` (avant / après) ; puis dans l'appli,
  sur une copie du tournoi : flèches de colonne puis « Lancer » = tout le tour simulé.
- Point 1 : BO3 de la suisse à 1-0 (catégorie jouée + reste), match fini simulé (bleu),
  match en « Tout confondu » (pas de « Reste »).
- Point 2 : suisse de 310 joueurs → « dès la ronde 8, 15 rondes au plus » ; non modulable
  3 / 3 → ronde 3, 5 rondes.
- Point 3 : tier S puis C sur la même source : les cochés se déplacent vers le bas du
  classement, avec quelques refus ; ancien `tournaments.tsv` relu sans tier, réécrit avec
  la colonne.

## Écarts à la réalisation
- Bug : banc d'essai (copie de `data/`) : le moteur simulait bien toute la ronde 8
  (155 manches) ; seule la fenêtre était en cause. Le nom de la colonne n'est pas
  cliquable (les flèches suffisent).
- Point 1 : un seul commit (fenêtre et écran du match). Ligne de l'écran du match :
  « catégorie : gagnant » à la suite, puis « Reste : ».
- Point 2 : la ligne de l'ajout d'une phase est à droite d'« Enregistrer comme format »
  (sur deux lignes) : au-dessus, elle chevauchait les départages d'une suisse fixe. Sous le
  nom du tournoi, cachée une fois le vainqueur écrit à droite.
- Point 3 : « Selon le tier » est sur l'écran de création (« - N + », 16 par défaut), pas à
  l'ajout d'une phase ; macro `NB_TOUR_TIERS` (`NB_TIERS` = tiers de la tier list).
