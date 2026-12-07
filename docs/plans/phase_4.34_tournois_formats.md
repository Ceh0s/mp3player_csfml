# Phase 4.34 : tournois, étape 2 — phases, formats, participants, classement final

## Contexte
L'étape 1 a fait une élimination directe unique par tournoi, et la phase 4.33 l'a retouchée.
L'étape 2 ajoute ce que tu as demandé :
- **Formats** : élimination directe, double élimination, groupes (poules), ronde suisse.
- **Liste globale des formats** : formats d'origine, plus des formats personnalisés. Un
  format personnalisé est **une phase réglée** : un type et ses réglages, nommé et réutilisable.
- **Phases** : un tournoi est fait de phases ajoutées au fil du tournoi, chacune avec son
  format pris dans la liste.
  - Les participants d'une phase sont les N premiers de la phase d'avant, modifiables.
  - S'y ajoutent les participants **qualifiés d'office**, qui attendent une phase suivante
    (modèle Major CS : stage 1 avec les 16 plus basses têtes de série, stage 2 avec le top 8
    et les 8 têtes de série au-dessus, etc.).
- **Option « modulable »** : le format s'ajuste au nombre de participants (groupes et
  suisse seulement).
- **Pool de catégories des manches** : choisie à la création, la même pour toutes les phases.
- **Onglet « Participants »**, à la Liquipedia : chaque participant a une liste dépliable,
  fermée par défaut, avec ses barres de stats dans les catégories de la pool. Un interrupteur
  déplie ou replie tout.
- **Onglet « Classement »** : place finale (« 5-8 »), petite image, nom, et des colonnes
  provisoires pour les récompenses (« Récompense », « VRS », vides pour l'instant).

Le travail se fait en **cinq sous-étapes**, chacune vérifiée et commitée à part. Le plan sera
copié dans `docs/plans/phase_4.34_tournois_formats.md`.

## Modèle de données
- **`format_t`** (`include/tournament.h`) :
  - `name`, `type` (`FMT_SINGLE`, `FMT_DOUBLE`, `FMT_GROUPS`, `FMT_SWISS`) ;
  - `bo`, et `bo_final` : finale, grande finale, ou matchs décisifs en suisse (une victoire
    qualifie ou une défaite élimine) ;
  - `third` : match pour la 3e place, élimination directe seulement ;
  - `reset` : grande finale rejouée si le joueur venu du bas la gagne, double élimination ;
  - `group_size`, `nb_groups`, `advance` (qualifiés par groupe) : groupes ;
  - `wins` / `losses` : suisse ;
  - `modulable` ;
  - `tiebreaks[4]` : départages dans l'ordre, parmi victoires, confrontation directe,
    Buchholz, différence de manches, tête de série.
- **Formats d'origine** : tableau `const` (`src/library/tournaments/formats.c`) :
  - Élimination directe ;
  - Élimination directe + 3e place ;
  - Double élimination ;
  - Groupes de 4, 2 qualifiés ;
  - Ronde suisse 3 victoires / 3 défaites.
- **Formats personnalisés** : `lib->formats`, fichier `tournament_formats.tsv` (une ligne par
  format, départages par nom).
  - Une phase garde une **copie** de son format : modifier ou supprimer un format ne change
    aucun tournoi.
- **Modulable** :
  - groupes : la taille des groupes est fixe et leur nombre suit, sinon c'est l'inverse ;
  - suisse : victoires = défaites = max(1, ⌈log2 n⌉ − 1), ce qui donne 3/3 à 16 joueurs ;
  - éliminations : pas d'option, elles s'adaptent déjà avec les exempts.
- **`tournament_t`** :
  - garde le nom, le type, le classement source, les têtes de série (ordre global), `drawn` ;
  - gagne `pool` : catégories par nom ; vide avec `drawn = 0` = « Tout confondu » ;
  - gagne `phases[]` : `phase_t` = format copié + joueurs de la phase dans l'ordre de ses
    têtes de série.
  - Un joueur du tournoi qui n'est dans aucune phase **attend** : il est qualifié d'office
    pour une phase suivante.
- **`tgame_t.phase`** : `played()` et le vote en tiennent compte.
- **Fichiers** :
  - `tournament_phases.tsv` : tournoi, phase, format copié ;
  - `tournament_phase_players.tsv` : tournoi, phase, tête de série, id ;
  - `tournament_games.tsv` : + colonne `phase` en fin de ligne, absente = 0 ;
  - `tournaments.tsv` : + colonne `pool`, noms séparés par `|`.
- **Migration** : un tournoi sans phase (lu dans l'ancien fichier) prend une phase 0
  « élimination directe » avec son `bo` et son `third`, et tous ses joueurs. Tes tournois 1
  et 3 gardent donc exactement leur bracket.
- **Rien n'est enregistré d'autre** : chaque phase est rejouée depuis ses joueurs et ses
  manches, et les appariements de la suisse sont déterministes.

## Moteur (`src/library/tournaments/`)
- **`stage_t`** remplace `bracket_t` et sert à toutes les phases :
  - **matchs** : `tmatch_t`, avec `round`, `match`, et une place à l'écran `col` / `y`
    calculée par le format ;
  - **classement de la phase** : joueur, place ou plage de places, victoires, défaites,
    différence de manches, Buchholz, qualifié ou éliminé.
  - `stage_build(tour, phase, st)` choisit le format.
  - Les matchs sont alloués comme le bracket de la phase 4.33, avec le tri des manches par
    match.
  - Le dessin, la navigation au clavier (Tab) et le curseur deviennent **géométriques** :
    une colonne et une hauteur par match. `tournament_navigate.c` cherche la rencontre
    jouable la plus proche dans la colonne, ou dans la colonne voisine.
- **`stage_single.c`** : le code actuel de `tournament_bracket.c`.
  - Places : 1, 2, 3-4 (ou 3 et 4 avec le match pour la 3e place), 5-8…
- **`stage_double.c`** : bracket du haut, comme l'élimination directe.
  - **Bracket du bas** sur 2(R−1) tours :
    - les tours pairs opposent les gagnants du tour d'avant ;
    - les tours impairs reçoivent les perdants du tour k du haut, dans l'ordre inversé un tour
      sur deux, pour éviter les revanches immédiates.
  - Puis la grande finale, avec ou sans reset.
  - Les exempts se propagent dans le bracket du bas.
  - Places : 1, 2, 3, 4, puis des plages par tour du bas.
- **`stage_groups.c`** :
  - joueurs placés en serpentin (1→A, 2→B… puis retour) ;
  - toutes les rencontres de chaque groupe (méthode du cercle), jouables dans n'importe quel
    ordre ;
  - classement par les départages du format ;
  - les `advance` premiers de chaque groupe sont qualifiés.
- **`stage_swiss.c`** et **`swiss_pairs.c`** :
  - **Rondes** : la ronde r est appariée quand la ronde r−1 est finie.
  - **Appariement** :
    - joueurs groupés par bilan (« 2-1 ») ;
    - chaque groupe trié par Buchholz puis tête de série ;
    - le meilleur affronte le moins bon du groupe ;
    - sans revanche (petit retour en arrière, au besoin on emprunte au groupe voisin) ;
    - nombre impair = exempt (victoire) pour le moins bien placé qui n'en a pas eu.
  - **Fin** : `wins` victoires = qualifié, `losses` défaites = éliminé.
  - `bo_final` s'applique aux matchs décisifs.
- **`stage_rank.c`** :
  - départages communs (groupes, suisse) ;
  - ordre des qualifiés proposé à la phase suivante : 1ers de groupe, puis 2es…
- **`tournament_phase.c`** : ajout d'une phase et liste proposée :
  - les qualifiés d'office (par tête de série du tournoi), puis les N premiers de la phase
    d'avant (par place) ;
  - cochables ; deux clics sur des numéros = échange (comme à la création) ; boutons
    « Elo » et « Au hasard ».
  - Une phase ne s'ajoute que lorsque la précédente est finie.
- **`tournament_final.c`** : classement final.
  - Les joueurs de la dernière phase sont classés par ses places, puis ceux éliminés à la
    phase d'avant par leurs places, etc.
  - Le classement est provisoire tant que le tournoi n'est pas fini.
  - Le tournoi est fini quand sa dernière phase l'est et que personne n'attend.

## Écrans (`src/scene/tournament/`)
- **Création** (`_create`) :
  - « Matchs » (BO) et « Match pour la 3e place » passent dans le format ;
  - sous « Catégorie des manches », les catégories de la pool en cases, avec par défaut
    celles du total.
  - « Créer » ouvre directement l'écran **Nouvelle phase** pour la phase 1. Les joueurs y
    sont tous cochés ; « Les N premiers » et « Les N derniers » cochent une partie, les autres
    attendent.
- **Nouvelle phase** (`_phase_new`) :
  - liste des formats (d'origine puis les tiens) ;
  - bascule « Modulable », si le format l'accepte ;
  - les réglages du format choisi, modifiables pour cette phase seulement ;
  - « Enregistrer comme format… » (nom) ;
  - à droite, les participants proposés ;
  - le crayon d'un format personnalisé ouvre son édition ; « Supprimer » demande deux clics.
- **Éditeur de format** (`_format_edit`) :
  - nom, type, réglages en `−` / `+`, modulable ;
  - ordre des départages, avec des flèches haut et bas.
- **Page du tournoi** : en-tête comme aujourd'hui, puis une rangée d'onglets :
  - « Phase 1 : nom du format », « Phase 2 : … », « Participants », « Classement » ;
  - l'icône `+` (« Ajouter une phase ») quand la dernière phase est finie et qu'il reste des
    joueurs.
- **Vues des phases** :
  - éliminations : le dessin actuel, avec le bracket du bas sous celui du haut et la grande
    finale à droite ;
  - groupes : un tableau par groupe (place, nom, V-D, manches) et ses rencontres en cases ;
  - suisse : une colonne par ronde, les rencontres groupées par bilan, et le classement de la
    phase à droite (ou dans un onglet si la place manque).
  - Dans toutes les vues, le clic, la touche d'action, le curseur, le défilement en hauteur et
    en largeur, et le clic droit (page de la musique) restent les mêmes.
- **Participants** (`_participants`) :
  - une ligne par joueur : tête de série, petite image, nom, état (« Phase 2 »,
    « Éliminé en phase 1 », « Qualifié d'office ») ;
  - une flèche déplie ses barres de stats (`stat_bar`) dans les catégories de la pool, ou les
    barres affichées par défaut sur la page d'une musique si le tournoi est en « Tout
    confondu ». C'est le rang dans le classement source du tournoi.
  - Les valeurs sont lues au dépliage et gardées : `stat_values_read` prend le classement en
    argument.
  - L'interrupteur « Tout déplier » se dessine en pastille et disque (nouveau
    `src/ui/widget_switch.c`).
- **Classement** (`_standings`) :
  - place (« 1 », « 2 », « 3-4 »), petite image, titre et artistes, phase où le joueur s'est
    arrêté ;
  - colonnes « Récompense » et « VRS » (« - » pour l'instant) ;
  - « (provisoire) » tant que le tournoi n'est pas fini.

## Sous-étapes (un commit chacune)
1. **Phases et formats** :
   - modèle, fichiers, migration ;
   - liste des formats, formats personnalisés, éditeur, modulable ;
   - pool, création, écran Nouvelle phase, onglets ;
   - `stage_t` générique avec l'élimination directe portée.
2. **Double élimination.**
3. **Groupes**, avec les départages.
4. **Ronde suisse.**
5. **Onglets Participants et Classement**, avec l'interrupteur. (fait)

## Fichiers touchés (principaux)
- `include/tournament.h` (`format_t`, `phase_t`, `stage_t`), `include/scene.h`
  (`tourscene_t` : onglet, brouillon de phase et de format, participants dépliés et leurs
  valeurs), `include/song.h` (`lib->formats`), `include/mp3player.h`.
- `src/library/tournaments/` : `formats.c`, `stage.c`, `stage_single.c`, `stage_double.c`,
  `stage_groups.c`, `stage_swiss.c`, `swiss_pairs.c`, `stage_rank.c`, `tournament_phase.c`,
  `tournament_final.c` ; retouches de `tournament.c`, `_game.c`, `_rounds.c`.
- `src/data/db_tournaments.c`, `db_tournament_formats.c` (nouveau).
- `src/scene/tournament/` : `_create`, `_view`, `_bracket` (générique), `_navigate`,
  `_follow`, `_list`, `_open`, `_match` ; nouveaux `_tabs`, `_phase_new`, `_format_edit`,
  `_groups`, `_swiss`, `_participants`, `_standings`.
- `src/scene/pages/stat_panel.c` (classement en argument), `src/ui/widget_switch.c`.
- CLAUDE.md : architecture, nouveaux fichiers de `data/`, phase 4.34, et l'étape 2 de la phase
  4.32 marquée faite.

## Vérification
- À chaque sous-étape :
  - `make re` sans warning ;
  - valgrind : 0 erreur, 0 fuite ;
  - `battles.log` inchangé (md5).
- **Harnais C par format** : votes au hasard jusqu'à la fin, sur 2, 5, 8, 13, 16, 64 et 1 000
  joueurs. On vérifie :
  - chaque joueur a une place, et une seule ;
  - double élimination : on sort à la 2e défaite ;
  - suisse : aucune revanche, on s'arrête à `wins` ou `losses` ;
  - groupes : toutes les rencontres jouées ;
  - reconstruction rapide (< 5 ms à 1 000 joueurs).
- **Migration** : brackets des tournois 1 et 3 identiques avant et après, en comparant les
  sorties du harnais.
- **Dans l'appli**, avec le crochet de captures temporaire (retiré avant chaque commit) :
  - tournoi « Major » : 32 joueurs ; phase 1 suisse avec les 16 derniers ; phase 2 suisse avec
    le top 8 et les 8 qualifiés d'office ; phase 3 suisse ; phase 4 élimination directe ;
  - un format personnalisé enregistré puis réutilisé ;
  - onglets Participants (dépliage, interrupteur) et Classement ;
  - relance : tout est relu.
- Tournois de test et formats de test effacés de `data/` ensuite.
