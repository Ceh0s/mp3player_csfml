# Phase 4.43 — Sortants des phases, éliminations qui qualifient N joueurs

## Contexte
L'auteur ne peut pas créer un tournoi au déroulé d'un régional RLCS : double élimination
310 → ronde suisse 32 → double élimination 16 (à la place du GSL) → élimination directe 8.
Deux causes :
1. **« Entrants » mal compris** : c'est le nombre de *nouveaux* joueurs qui arrivent à
   la phase (`plan_phase_t.entrants`), pas sa taille. 310 + 32 + 16 + 8 = 366 ≠ 310
   cochés, donc `count_ok` (`tournament_create.c`) grise « Créer le tournoi ».
2. **Une élimination ne qualifie que son vainqueur** (`out = 2` seulement pour le
   champion : `stage_single.c`, `stage_double.c`). Même avec 0 entrant ensuite,
   `tournament_plan_next` donnerait 1 joueur à la suisse.

Choix de l'auteur : double élimination qui qualifie N = **moitié par le haut, moitié par
le bas** ; garder « Entrants », afficher la taille de chaque phase et ajouter
**« Sortants »** (places qualificatives vers la phase suivante), distinct des
entrants (déjà qualifiés d'office pour la phase d'après).

Ce que j'ai décidé : « Sortants » n'est pas un champ à part du modèle mais se lit
dans le format de la phase. Il est réglable seulement là où le format le permet
(éliminations : nouveau réglage `qualify`) et calculé ailleurs (groupes, suisse,
bracket libre). Un seul endroit décide donc combien de joueurs passent, et le moteur
n'a pas deux nombres qui pourraient se contredire.

Plan copié dans `docs/plans/phase_4.43_sortants_qualifies.md`, section en tête du plan
de CLAUDE.md (Données : colonne `qualify`). Deux commits.

## 1. Éliminations qui qualifient N joueurs (commit 1)
- `format_t.qualify` (0 ou 1 = jusqu'au vainqueur, sinon une puissance de 2) : colonne
  `qualify` ajoutée **en fin** de `FORMAT_COLUMNS` (`db_format_parse` /
  `db_format_write`, absente = 0), donc pour les quatre fichiers de formats. Ajouter
  `, 0` dans les initialiseurs des formats d'origine (`formats.c`). `format_resolve` :
  ramené à au plus `size / 2` (taille du bracket = puissance de 2 ≥ joueurs) ; 0 si
  le bracket est trop petit.
- **Élimination directe** (`stage_single.c`) : avec N, le bracket s'arrête au tour r
  où `size >> (r + 1) == N`. Les tours suivants et la 3e place ne sont pas construits
  (`rounds`, `nb`, `cols` réduits). Les vainqueurs du tour r ont `out = 2` et les
  places 1 à N (partagées). Les places des éliminés ne changent pas (`size >> round`).
  `done` est vrai quand le tour r est joué.
- **Double élimination** (`stage_double.c`) : u = log2(size / N) (u ≥ 1,
  `elim_last_round`). Le haut s'arrête après le tour u (il reste N/2 joueurs). Le bas
  s'arrête après le tour 2u − 1 (même colonne, il reprend les derniers perdants du
  haut, il reste N/2 joueurs). Il n'y a ni finale ni reset. Les vainqueurs des deux
  derniers tours ont `out = 2` et les places 1 à N. Les éliminés du bas sont placés
  après N (`standings` : `alive` part de N au lieu de 2). Les matchs qualificatifs
  se jouent en BO de la finale (« Qualificatifs » dans le panneau).
- Les noms des tours restent ceux du bracket complet (« Huitièmes… »). `stage_part`
  (haut / bas) et la simulation par partie marchent sans changement : il n'y a plus
  de finales. Prochain match, navigation et défilement suivent les colonnes réduites.
- Panneau d'un format (`tournament_format_panel.c`) : pour une élimination directe ou
  double, ligne « Qualifiés : le vainqueur / N » (« - + », puissances de 2). La 3e
  place et le reset sont cachés quand N > 1.
- La phase ajoutée à la main (« + », `tournament_phase_new.c`) coche déjà les
  `out == 2` : les N qualifiés sont pris tout seuls.

## 2. Éditeur des phases : joueurs et sortants (commit 2)
`tour_plan_phases` (`tournament_plan_edit.c`, commun à la création et à la page
« Formats ») ajoute deux colonnes à droite des entrants :
- **Joueurs** (en gris) = entrants + sortants de la phase d'avant. En rouge si moins
  de 2.
- **Sortants** de chaque phase sauf la dernière :
  - éliminations : « - N + » qui règle `fmt.qualify` (1, 2, 4… jusqu'à joueurs / 2) ;
  - groupes : nombre de groupes × qualifiés (format résolu au nombre de joueurs), en
    gris ;
  - suisse : moitié des joueurs si victoires = défaites (format résolu), sinon « ? » ;
  - bracket libre : nombre de ses vainqueurs sans suite (`custom_places`, qualifiés
    déjà comptés par le moteur), en gris.
- Fonction commune `phase_outgoing(fmt, players)` (`src/library/tournaments/`, à côté
  de `plans.c`), qui résout le format comme `format_resolve`.
- Le contrôle de création reste « cochés = somme des entrants ». Une phase à moins de
  2 joueurs (prévue mais vide) grise aussi « Créer le tournoi » et le premier
  problème est écrit à côté, comme les problèmes de bracket (`format_playable`).
- Place : le bouton du format est resserré pour laisser de la place aux deux colonnes
  (en-têtes « Entrants », « Joueurs », « Sortants ») sans dépasser en 16:9.

Exemple attendu avec ton déroulé : entrants 310 / 0 / 0 / 0, sortants 32 / 16 / 8,
joueurs 310 / 32 / 16 / 8. Le modèle « BLAST.tv Helsinki Conference » déjà
enregistré (entrants 32 / 16 / 8) est à corriger à la main : il n'est pas modifié
tout seul.

## Vérification
- `make re` sans warning ; valgrind 0 erreur 0 fuite.
- Bancs d'essai sur une copie de `data/` :
  - élimination directe 310 joueurs, qualifiés 32 : 32 joueurs `out = 2`, aucun match
    après ce tour, `done` une fois joué ; places des éliminés comme avant ;
  - double élimination 310 → 32, 16 → 8, 8 → 4 : 16 + 16 / 4 + 4 / 2 + 2 qualifiés,
    personne d'éliminé qui n'a pas perdu deux fois, places des éliminés du bas à
    partir de N + 1 ; « Haut » seul s'arrête au dernier tour du haut ;
  - qualify 0 : double / simple rejouées à l'identique (somme de contrôle des
    tournois existants) ;
  - déroulé complet de l'auteur (310 → 32 → 16 → 8) créé puis simulé « Fin du
    tournoi » : chaque phase reçoit le bon nombre de joueurs, champion désigné ;
  - colonne `qualify` relue et réécrite (anciens fichiers sans la colonne = 0).
- À vérifier par l'auteur à l'écran : l'éditeur des phases (place des colonnes) et une
  double élimination qualificative.
