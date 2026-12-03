# Phase 4.33 : retouches des tournois (`Features_and_bugs.md` mis à jour, 2026-12-03)

## Contexte
Après l'étape 1 (élimination directe, commit 80f2e27), tu as ajouté quatre retouches au fichier
de suggestions. On les fait **avant** l'étape 2 (double élimination, ronde suisse, groupes), parce
qu'elles touchent le bracket, que l'étape 2 réutilisera :
1. après un vote, le curseur va sur la rencontre jouée ;
2. plus de limite au nombre de participants ;
3. Tab, ou une « touche d'action » réglable, fait passer en mode navigation :
   - les flèches vont d'une rencontre jouable à une autre, la case choisie scintille et Entrée la
     joue ;
   - l'écran suit la case choisie ;
4. le nom du tournoi se change après sa création.

Un commit : `feat(tournament): bracket navigation, no limit, rename`.

## 1. Plus de limite (`include/tournament.h`, `src/library/tournaments/`)
- **Bracket alloué** :
  - `bracket_t` passe de `tmatch_t m[TOURNEY_MAX]` à `tmatch_t *m` et `int cap` ;
  - `bracket_build` fait un `realloc` seulement si `size` dépasse `cap` ;
  - le tableau `places` est alloué de la même façon (`int *places`, gardé dans le bracket) ;
  - `bracket_free(b)` est appelé dans `tour_destroy`.
  - `tournament_list.c` réutilise déjà `scene->bracket` comme brouillon : il n'y a donc pas
    d'allocation à chaque image.
- **Vitesse** : `settle` relit aujourd'hui toutes les manches pour chaque match, soit
  O(matchs × manches), trop lent à 4 000 joueurs et refait à chaque image de la liste.
  - On range d'abord les manches par match, par un tri par comptage sur
    `bracket_base(round) + match` (tableaux `first` et `order` dans le bracket).
  - `settle` ne lit plus que les manches de son match ; le résultat ne change pas.
- **Supprimés** :
  - `TOURNEY_MAX` ;
  - le plafond de `tournament_player_add` (`tournament.c:75`) ;
  - le message « 256 participants au plus » et le grisé dans `tournament_create.c:143-146` ;
  - la coche limitée aux 256 premiers dans `tournament_players.c:69` : tout est coché.
- **Affichage des grands brackets** :
  - les colonnes gardent au moins 240 px de large, `column_w` = `max(240, min(320, 1660 / tours))` ;
  - au-delà de 7 tours, le tableau défile aussi en **largeur** : nouveau champ `float x_pos, x_to`
    dans `tourscene_t`, glissement adouci comme `scroll_update` ;
  - en largeur, on le déplace avec Maj + molette, avec ← / → hors du mode navigation, et le
    bracket y suit la case choisie ;
  - les titres des tours et les boîtes sont décalés de `-x_pos` ;
  - une coupe (`clip`) limite le dessin à la zone du bracket, et les titres coupés à gauche ne
    sont pas dessinés.

## 2. Curseur sur la rencontre jouée
- Nouveau champ `int cursor` dans `tourscene_t` (indice dans `bracket.m`, -1 = aucun).
- Les deux sorties d'un match, `tour_match_leave` (Échap, Retour) et la fin de série dans
  `tour_vote`, mettent `cursor = scene->match` et appellent `tour_follow(app)`, qui :
  - centre l'écran sur la case par `scroll_snap(&list, center - hauteur/2)` en hauteur et le
    même calcul en largeur ;
  - utilise la fonction `center()` de `tournament_bracket.c`, qui devient publique sous le nom de
    `tour_box_center(b, round, match)`.
- La case du curseur a un cadre, même hors du mode navigation : on voit où on en est. Au mode
  navigation, ce cadre scintille.
- `tour_open` met `cursor = bracket_next()`, et `tour_follow` n'est appelé que si la case est hors
  de l'écran. Le bracket s'ouvre donc toujours en haut pour un petit tournoi.

## 3. Mode navigation et touche d'action
- **Réglage** :
  - `settings_t.action_key` : un `sfKeyCode`, `sfKeyTab` par défaut, gardé dans `settings.tsv`
    (clé `action_key`, `db_settings.c`) ;
  - dans les Paramètres, une ligne « Touche d'action : Tab » : un clic la met en attente
    (« Appuie sur une touche… »), la touche suivante est prise, Échap annule ;
  - `setscene_t.wait_key` ; la scène des Paramètres gère alors Échap elle-même (`own_escape` de
    `loop.c`).
  - Le nom d'une touche est écrit par une petite table `key_name(code)` (`src/core/key_names.c`) :
    lettres, chiffres, Tab, Maj, Ctrl, Alt, F1-F12, sinon « Touche n ».
- **Dans le bracket** (`tournament_scene.c`, `key`) :
  - la touche d'action bascule `scene->navigate` ; le curseur va sur `bracket_next()` s'il n'est
    pas sur une case jouable ;
  - **en mode navigation**, nouveau fichier `src/scene/tournament/tournament_navigate.c` :
    - ↑ / ↓ : case jouable précédente / suivante dans la même colonne (tour) ;
    - ← / → : case jouable du tour d'avant / d'après la plus proche en hauteur du curseur ;
    - s'il n'y en a pas, rien ne bouge ;
    - Entrée = `tour_play(cursor)` ;
    - Échap quitte d'abord le mode navigation ;
    - chaque déplacement appelle `tour_follow` ;
  - en mode navigation, ↑ / ↓ ne font pas défiler la liste. `arrow_scroll` (`keys.c`) convertit
    les flèches en molette pour toutes les scènes : on ajoute une exception quand
    `scene == TOURNAMENT && tourscene->navigate`, comme `typing()` dans `loop.c` ;
  - hors du mode navigation, tout reste comme aujourd'hui : Entrée = prochain match, ↑ / ↓
    déplacent le tableau, plus ← / → en largeur.
- **Scintillement** :
  - `scene->blink` avance de `app->delta_us` dans `tour_update` ;
  - l'opacité du cadre jaune vaut `128 + 127 * sin(phase)`, une période de 1,2 s environ ;
  - le cadre est dessiné par `widget_rect` avec une couleur à alpha variable, autour de la boîte
    (comme `battle_frame`).
- **Aide** : une ligne en bas du bracket, à côté de « Clic droit sur un nom : sa page » :
  « Tab : choisir un match au clavier ». Elle prend le nom de la touche réglée. C'est un geste
  invisible, donc il est signalé.

## 4. Renommer un tournoi
- Dans la page du tournoi (`tournament_view.c`, `header`) :
  - icône crayon `widget_icon_tip` (« Renommer ») à droite du nom ;
  - un clic ouvre un champ `widget_field` sur une copie `scene->rename[TOURNEY_NAME]`, avec
    `scene->renaming = 1` ;
  - Entrée ou la coche enregistre (`db_save_tournaments`), si le nom n'est pas vide ;
  - Échap ou un clic ailleurs annule.
- `typing()` de `loop.c` devient vrai aussi pour `TOURNAMENT` quand `renaming` vaut 1 (Espace ne
  lance pas la lecture). Le texte tapé passe par `text_input_n`, comme à la création.

## Fichiers touchés
- `include/tournament.h`, `include/scene.h` (`tourscene_t` : `cursor`, `navigate`, `blink`,
  `x_pos`, `x_to`, `renaming`, `rename` ; `setscene_t.wait_key`), `include/song.h`
  (`action_key`), `include/mp3player.h` (prototypes).
- `src/library/tournaments/tournament_bracket.c`, `tournament.c`.
- `src/scene/tournament/` : `_scene`, `_bracket`, `_view`, `_open`, `_match`, `_create`,
  `_players`, `tournament_navigate.c` (nouveau).
- `src/scene/settings/settings_scene.c`, `src/data/db_settings.c`, `src/core/keys.c`,
  `src/core/key_names.c` (nouveau), `src/core/loop.c`, Makefile.
- CLAUDE.md :
  - architecture ;
  - `settings.tsv` (`action_key`) ;
  - nouvelle phase 4.33 ;
  - suppression de « 256 au plus » dans la phase 4.32.

## Vérification
- `make re` sans warning ; valgrind : 0 erreur, 0 fuite, avec `bracket_free`.
- **Harnais C sur `bracket_build`** :
  - mêmes résultats qu'avant sur 5 et 8 joueurs (places, exempts, 3e place) ;
  - 3 000 joueurs (12 tours) : construction rapide, moins de 10 ms mesurées.
- **Dans l'appli**, avec le crochet temporaire de captures de l'étape 1, retiré avant le commit :
  - grand tournoi « Tout cocher » sur toute la bibliothèque : défilement en largeur et en
    hauteur ;
  - Tab, flèches et scintillement : case suivie à l'écran, Entrée joue la bonne rencontre ;
  - après un vote, le curseur et l'écran sont sur la rencontre jouée ;
  - renommer, puis relancer : nom gardé ;
  - changer la touche d'action dans les Paramètres : gardée dans `settings.tsv` ;
  - `battles.log` inchangé (md5).
- Tournois de test effacés de `data/` ensuite.
- Puis l'étape 2 (double élimination, ronde suisse, groupes), dans un plan à part.
