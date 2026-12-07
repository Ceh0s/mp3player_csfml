# Phase 4.35 : cashprize, VRS, invitations par région, simulation

## Contexte
Il reste deux points dans `data/Features_and_bugs.md` : **2. simulation des résultats**
(probabilités tirées du VRS, des points de catégorie, ou des deux, jusqu'où l'auteur veut)
et **4. système VRS** (étape 3 de la phase 4.32 : « classement compétitif type VRS : decay,
tiers de tournoi, invitations, qualifs »). Les points 1 et 3 sont faits (4.34).

Choix de l'auteur (2026-12-07) :
- les deux dans un même plan, VRS d'abord, un commit par sous-étape ;
- VRS **proche de celui de Valve** : prime offerte (gains), prime collectée (valeur des
  adversaires battus), réseau d'adversaires, puis tête-à-tête ;
- **déclin par tournoi joué** (pas par date) ;
- un VRS par type (musiques / artistes) ; **régions = classements sources** (+ global) ;
  la performance d'une région donne ses **quotas d'invitation** ;
- colonne « Récompense » = **cashprize fictif** en $, qui sert de prime au VRS ;
- simulation = **vrais votes marqués « simulé »**, annulables, qui comptent pour le VRS ;
  portée : ce match, jusqu'à un tour choisi, fin de la phase, fin du tournoi.

Plan suivi depuis `docs/plans/phase_4.35_vrs_simulation.md`.

## Sous-étape 1 — Dotation et récompenses (commit)
- `tournament_t.prize` (dotation en $). Nouvelle colonne `prize` de `tournaments.tsv`
  (absente = défaut). Défaut : `VRS_PRIZE_PER_PLAYER` (1 000 $) × nombre de joueurs.
- Création (`tournament_create.c`) : ligne « Dotation » (champ chiffres, prérempli au
  défaut tant qu'il n'est pas tapé, suit le nombre de cochés).
- `src/library/tournaments/tournament_prize.c` : `tournament_prize(tour, place, last)` :
  places payées = la première moitié (au moins 2), part de la place p ∝ 1/p, une plage
  d'ex aequo [place, last] prend la moyenne des parts de sa plage ; arrondi au dollar.
- `tournament_standings.c` : colonne « Récompense » remplie (« 12 500 $ ») dès que la place
  est connue (`tfinal_t.place > 0`), « - » sinon.

## Sous-étape 2 — Calcul du VRS et écran « Classement VRS » (commit)
Calculé, jamais enregistré (comme les Elo) : refait à l'ouverture de l'écran VRS, du
classement final ou de la création, à partir des tournois et de leurs manches.

**Modèle** (`include/tournament.h`) :
```c
typedef struct vrs_s {     /* un joueur classé */
    int id;                /* id résolu (subject_resolve) */
    double offered;        /* prime offerte, 0..1 */
    double collected;      /* prime collectée, 0..1 */
    double network;        /* réseau d'adversaires, 0..1 */
    double seed;           /* 400 + 1600 × moyenne des trois */
    double points;         /* après le tête-à-tête */
    int place;
} vrs_t;
```
Constantes : `VRS_FULL 3`, `VRS_WINDOW 12`, `VRS_TOP 10`, `VRS_NORM 5`, `VRS_K 32`.

**Calcul** (`src/library/vrs/vrs.c`, `vrs_factors.c`, `vrs_h2h.c`) :
1. Fenêtre : tournois **finis** (`tournament_final` renvoie 1) du type, triés par date de
   leur dernière manche, le plus récent d'abord. Poids d'âge `w(i)` = 1 pour les
   `VRS_FULL` derniers, puis baisse linéaire jusqu'à 0 au `VRS_WINDOW`-ième.
2. Matchs de chaque tournoi : `stage_build` de chaque phase, matchs avec un vainqueur et
   deux vrais joueurs (ni exempt ni TBD) ; date = celle de leur dernière manche.
3. **Prime offerte** : somme des `VRS_TOP` meilleures récompenses × w, divisée par celle du
   `VRS_NORM`-ième joueur (plafond 1).
4. **Prime collectée** : pour chaque match gagné, prime offerte (normalisée) du perdant × w ;
   somme des `VRS_TOP` meilleures, normalisée de même.
5. **Réseau** : adversaires distincts battus, chacun compté au plus grand w de ses
   victoires contre lui, normalisé de même. (Le facteur « victoires en LAN » de Valve n'a
   pas d'équivalent : retiré.)
6. **Départ** = 400 + 1600 × moyenne des trois facteurs (fourchette de Valve).
7. **Tête-à-tête** : tous les matchs de la fenêtre rejoués dans l'ordre des dates, Elo
   standard partant du départ, K = `VRS_K` × w du tournoi (réutiliser la formule de
   `elo_update`, `src/elo/`).
8. Points = rating final ; places partagées si même arrondi (comme le leaderboard).
API : `int vrs_build(library_t *lib, elo_kind_t kind, vrs_t **out)` (renvoie le nombre,
tri par points), `vrs_t const *vrs_find(vrs_t const *v, int nb, int id)` (bsearch sur une
copie triée par id, ou recherche linéaire si simple suffit).

**Écran** : mode `TOUR_VRS` (`src/scene/tournament/tournament_vrs.c`), bouton « Classement
VRS » sous « Formats » dans la liste des tournois. En haut : « Musiques » / « Artistes »,
région « < Général > » (classements et playlists, `next_board` / `previous_board` ;
une région = les membres de ce classement, `pool_build`, places renumérotées dans la
région). Lignes de 64 px qui défilent (`scroll_t`) : place, image, `widget_rank`, points,
puis les trois facteurs en petit (« Prime », « Collectée », « Réseau », en %). Clic droit =
page (`page_open`). Retour = liste.
**Classement final** : colonne « VRS » = points VRS actuels du joueur (« - » s'il n'est
pas classé), lus à l'ouverture de l'onglet.

## Sous-étape 3 — Invitations par VRS et quotas des régions (commit)
- `entry_t` gagne `ENTRY_VRS` (`vrs` dans `tournament_players.tsv`).
- Création : « Tirés de » parcourt les classements puis **« VRS »**. Avec VRS :
  - candidats = joueurs classés au VRS du type, dans l'ordre des points ; têtes de série
    « VRS » (troisième choix à côté de « Elo » / « Au hasard », seul proposé ici avec
    « Au hasard ») ;
  - champ « Invités : N » ; bouton « Régions : … » qui ouvre à droite (à la place des
    joueurs, comme la pool) la liste des classements à cocher, chacun avec son quota ;
  - aucune région cochée = les N premiers du VRS ;
  - sinon **quotas** (`src/library/vrs/vrs_quotas.c`) : force d'une région = somme des
    points VRS de ses N meilleurs membres ; N places réparties au prorata (plus forts
    restes), jamais plus que ses membres ; puis chaque région, de la plus forte à la plus
    faible, invite ses meilleurs pas encore invités (un joueur de deux régions compte pour
    la première) ;
  - les invités sont cochés avec `ENTRY_VRS`, les autres restent dans la liste, décochés ;
    un joueur coché à la main reste « Invité ». Le modèle de tournoi garde sa règle
    (N = ses entrants).
  - `tournament_t.board` vaut `BOARD_VRS` (constante, jamais un id de classement) : la
    catégorie des manches et la simulation par catégories prennent alors le Général.
- Participants : bandeau « VRS » (et sa région) pour ces joueurs.

## Sous-étape 4 — Simulation (commit)
- `tgame_t.sim` ; colonne `sim` de `tournament_games.tsv` (absente = 0).
- Bouton « Simuler » (icône dé) en bas de la page d'un tournoi, si un match est jouable.
  Fenêtre par-dessus (croix à droite, Échap la ferme) :
  - **Base** : « Catégories » / « VRS » / « Les deux », gardée dans `settings.tsv`
    (`sim_base`) ;
  - **Jusqu'où** : « Ce match » (curseur clavier s'il est posé, sinon le prochain),
    « Jusqu'à : < nom de la colonne > » (`stage_column_name`, colonnes jouables de la
    phase), « Fin de la phase », « Fin du tournoi » (seulement avec un modèle qui a encore
    des phases : les suivantes sont ajoutées par `tournament_plan_next` +
    `tournament_phase_add`, sans modèle on s'arrête à la fin de la phase) ;
  - « Lancer ».
- Probabilité d'une manche (`src/library/tournaments/tournament_sim.c`) : catégorie tirée
  comme un vrai match (`tournament_category`) ; Elo attendu
  `1 / (1 + 10^((Rb - Ra) / 400))` avec :
  - Catégories : `elo_score` dans l'arène {type, classement source du tournoi, catégorie
    de la manche} (TOTAL non concerné, une manche a une vraie catégorie) ;
  - VRS : points VRS (non classé = 400, bas de la fourchette) ;
  - Les deux : moyenne des deux probabilités.
  Gagnant tiré par `rand()`. Manche ajoutée avec `sim = 1` (`tournament_game_add`), sans
  sauvegarde à chaque manche.
- Déroulé sur plusieurs ticks (`update` de la scène) : manches jouées tant que le tick a
  moins de 20 ms, « Simulation… n matchs » affiché, Échap arrête ; sauvegarde
  (`db_save_tournaments`) et `tour_refresh` à la fin. Évite le gel à 1 000 joueurs.
- Bracket : score d'un match dont une manche est simulée en bleu clair (`tournament_bracket.c`,
  groupes et suisse par le même dessin).
- Annulation : « Annuler le dernier vote » marche comme avant ; juste après une simulation,
  « Annuler la simulation » (session seulement : nombre de manches et de phases d'avant
  gardés dans `tourscene_t`) retire ses manches et les phases qu'elle a ajoutées.

## Fichiers touchés (principaux)
- `include/tournament.h` (`vrs_t`, `tgame_t.sim`, `tournament_t.prize`, `ENTRY_VRS`),
  `include/scene.h` (`TOUR_VRS`, état de l'écran VRS, création VRS, fenêtre de simulation),
  `include/mp3player.h` (constantes, prototypes), `include/song.h` (`settings_t.sim_base`).
- `src/data/db_tournaments.c` (colonnes `prize`, `sim`, entrée `vrs`), `db_settings`.
- Nouveaux : `src/library/tournaments/tournament_prize.c`, `tournament_sim.c` ;
  `src/library/vrs/vrs.c`, `vrs_factors.c`, `vrs_h2h.c`, `vrs_quotas.c` ;
  `src/scene/tournament/tournament_vrs.c`, `tournament_regions.c`, `tournament_sim_view.c`.
- Retouches : `tournament_create.c`, `tournament_players.c`, `tournament_list.c`,
  `tournament_standings.c`, `tournament_participants.c`, `tournament_view.c`,
  `tournament_bracket.c`, `tournament_scene.c` (update, Échap), Makefile.
- CLAUDE.md : architecture, colonnes de `data/`, phase 4.35, étape 3 de la 4.32.

## Vérification
- À chaque sous-étape : `make re` sans warning ; `valgrind --leak-check=full ./MP3player`
  0 erreur, 0 fuite ; `battles.log` inchangé (md5).
- **Harnais C** (scratchpad) : tournois de test créés en mémoire, simulés jusqu'au bout sur
  2, 8, 32, 1 000 joueurs et chaque format : chaque match a un vainqueur, la somme des
  récompenses ≈ dotation, VRS : un joueur qui gagne tout finit premier, déclin (un
  13ᵉ tournoi plus récent fait sortir le plus ancien), quotas = N au total, sans doublon.
- **Dans l'appli** (crochet de captures temporaire, retiré avant chaque commit) :
  dotation et récompenses du tournoi existant « AMC Inauguration Championship » ;
  écran VRS (types, régions) ; tournoi créé par VRS avec deux régions ; simulation « ce
  match », « jusqu'à », « fin de la phase », « fin du tournoi » avec un modèle, puis
  « Annuler la simulation » ; relance : tout est relu.
- Tournois de test effacés de `data/` ensuite (copie de `data/tournament*.tsv` avant).
