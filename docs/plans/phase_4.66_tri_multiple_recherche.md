# Phase 4.66 — Tri sur plusieurs colonnes, Ctrl+F dans les tournois

## Contexte
`data/Features_and_bugs.md` (2026-12-17), deux demandes « Tournois » :
1. Stats de « Classement VRS » : trier par plusieurs colonnes (ex. Tournois gagnés, puis Gains
   croissants pour départager), l'ordre des colonnes actionnées faisant la priorité.
2. Un Ctrl+F dans les tournois et les classements : retrouver un titre dans une phase longue.

Choix de l'auteur : Maj + clic ajoute une colonne de départage ; Ctrl+F sur les phases, les
onglets Participants / Classement et « Classement VRS » ; partout **surligner + Entrée = suivant**
(pas de filtre). Deux commits, un par point. Plan copié dans
`docs/plans/phase_4.66_tri_multiple_recherche.md`, phase ajoutée à CLAUDE.md.

## 1. Tri sur plusieurs colonnes (`src/scene/tournament/tournament_records.c`)
- `rec_opt_t` (`include/scene.h`) : `sort` / `ascending` remplacés par
  `rec_sort_t keys[REC_KEYS]; int asc[REC_KEYS]; int nb_keys;` (`REC_KEYS` = 6, une par colonne).
  `rec_opt_clear` : une clé, Gains décroissant (comme aujourd'hui).
- `vrs_rec_t.key` (`include/tournament.h`) devient `double keys[REC_KEYS]` : `sort_rows` les
  remplit avec `sort_value` (× −1 si croissant), `by_key` les compare dans l'ordre, puis le
  départage actuel (gains, victoires, id). `tour_records_load` (tri par gains) passe par le même
  chemin.
- `column()` :
  - clic : colonne déjà seule clé → sens inversé ; sinon elle devient la seule clé, décroissante ;
  - Maj + clic (`sfKeyboard_isKeyPressed(sfKeyLShift/RShift)`, comme `wheel` de
    `tournament_scene.c`) : colonne absente → ajoutée en fin, décroissante ; présente → son sens
    inversé.
  - Dessin : colonne d'une clé en blanc avec sa flèche ; dès 2 clés, son rang (« 1 », « 2 »…) en
    petit après la flèche.
- Geste invisible → une ligne grise courte près des en-têtes : « Maj + clic : départager par une
  autre colonne » (règle des textes). Vue face-à-face inchangée (pas de colonnes triables).

## 2. Ctrl+F (surligner, Entrée = suivant)
### Champ et touches
- `search_t` (`include/scene.h`) gagne `int step` (+1 Entrée, −1 Maj + Entrée) et `int find`
  (l'écran se sert d'Entrée pour « suivant »). Dans `search_key` (`src/scene/pages/search_field.c`) :
  si `find`, Entrée garde le champ actif et pose `step` au lieu de rendre les touches.
- `global_event` (`src/core/loop.c`) : pas de raccourci du lecteur avec Ctrl tenu
  (`event->key.control`), pour que Ctrl+F ne déclenche jamais une touche « F » réglée.
- `tour_event` : Ctrl+F (page d'un tournoi ou « Classement VRS ») ouvre le champ avec le focus
  (`tourscene_t.find_open`) ; Échap le vide puis le ferme (ordre actuel de `search_key`, puis
  `escape()` ferme le champ avant le reste). Le texte suit `app->search` (vidé au changement
  d'écran comme ailleurs) ; changer d'onglet / de phase / de vue garde le texte, recalcule les
  résultats et revient au premier.
- Place du champ : page d'un tournoi = en bas, à la place de l'aide des gestes (620, y) tant qu'il
  est ouvert ; « Classement VRS » = en haut à droite de la liste, place à vérifier à l'écran. Nombre
  « 2 / 5 » (ou « 0 résultat ») écrit en gris juste après le champ. L'aide des gestes gagne
  « Ctrl+F : rechercher ».
- Panneaux de filtres des Stats VRS : leur champ filtre déjà leur liste, inchangé (Ctrl+F lui
  donne seulement le focus).

### Résultats (nouveau fichier `src/scene/tournament/tournament_find.c`)
- État dans `tourscene_t` : `find_open`, `find_cur` (index du résultat courant), `find_nb`.
- `tour_find_hits(app, float (*at)[2])` : selon l'écran, liste ordonnée des positions des
  résultats dans le contenu défilé (y, et colonne pour une phase), recalculée à chaque dessin tant
  que le texte n'est pas vide (mesurer sur le tournoi de 998 joueurs ; si > 1 ms, garder le
  résultat tant que texte / écran / onglet ne changent pas). Correspondance = `ranking_match`
  (`src/scene/ranking/ranking_search.c` : titre ou artistes, nom d'un artiste) sur
  `tour_rank(scene, id)` / `tour_rank_of`.
  - **Phase** : matchs non cachés (`stage_hidden`) dont un côté correspond, par colonne puis
    hauteur (`m[i].col`, `m[i].y`) : on suit le parcours du titre.
  - **Classement** (`tournament_standings.c`) : lignes `final[]`, y = hauteurs des blocs
    (`block_h`) + `BLOCK_PAD` + k × `ROW_H`.
  - **Participants** (`tournament_participants.c`) : `walk(…, 0)` note le haut de chaque carte
    (tableau dans `cards_t`), résultats dans l'ordre d'affichage.
  - **Classement VRS** (`tournament_vrs.c` vues VRS / Mixte / Historique / Peak,
    `tournament_records.c` Stats et face-à-face) : index × hauteur de ligne.
- Avance : `search.step` lu dans `tour_update` → `find_cur` ± 1 (boucle), puis la vue y va :
  `scroll_by` vers le haut du résultat moins un tiers de la zone ; pour une phase, généraliser
  `tour_follow` (`tournament_follow.c`) en `tour_follow_match(app, index, slide)` (y et largeur),
  `tour_follow` l'appelle avec `scene->cursor`. Texte modifié → `find_cur` = 0 et saut au premier.
- Dessin : chaque ligne / côté qui correspond prend un fond jaune pâle translucide (côté de match
  dans `side()` de `tournament_bracket.c`, lignes des tableaux de groupes / suisse
  `tournament_groups.c`, lignes du classement, cartes, lignes VRS) ; le résultat courant a en plus
  un cadre orange (distinct du cadre blanc du curseur et du jaune des matchs jouables). Le curseur
  clavier n'est pas déplacé.

## Fichiers touchés
`include/scene.h`, `include/tournament.h`, `include/mp3player.h`, `src/core/loop.c`,
`src/scene/pages/search_field.c`, `src/scene/tournament/` : `tournament_records.c`,
`tournament_scene.c`, `tournament_view.c`, `tournament_bracket.c`, `tournament_follow.c`,
`tournament_groups.c`, `tournament_standings.c`, `tournament_participants.c`, `tournament_vrs.c`,
nouveau `tournament_find.c` ; `CLAUDE.md` (architecture + phase 4.66).

## Vérification
- `make re` sans warning ; `valgrind --leak-check=full ./MP3player` : 0 erreur, 0 fuite.
- Banc hors écran sur une copie de `data/` (mémoire « Driving the app ») :
  - Stats VRS : clic « Tournois gagnés », Maj + clic « Gains » deux fois → capture : à tournois
    gagnés égaux, gains croissants ; rangs « 1 » « 2 » affichés ; clic simple = une seule clé.
  - Ctrl+F sur la suisse de 310 / le tournoi de 998 joueurs : texte tapé → surlignés, « 1 / n »,
    Entrée / Maj + Entrée défilent en hauteur et en largeur ; Échap vide puis ferme ; Ctrl+F avec F
    réglé comme raccourci ne lance rien. Idem Participants (cartes dépliées), Classement, VRS.
  - Temps de calcul des résultats mesuré sur le plus gros tournoi.
- Captures relues avant de rendre la main ; un commit par point.
