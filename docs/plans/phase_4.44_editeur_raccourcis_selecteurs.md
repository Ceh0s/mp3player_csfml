# Phase 4.44 — `Features_and_bugs.md` du 2026-12-08

## Contexte
L'auteur a ajouté 4 suggestions et 2 bugs à `data/Features_and_bugs.md` :
raccourcis clavier, saisie directe à la place des « < > », éditeur de bracket plus
simple à utiliser (Maj + clic, Suppr, déplacement, lignes), et double élimination à la
Liquipedia. Ses réponses aux questions :
- raccourcis **réglables**, avec par défaut les touches cachées de YT Music ;
  Q affiche ou cache le titre en grand, avec la file de lecture à droite ;
- lignes : ne plus les confondre ; une option cache **seulement les lignes
  encombrantes**, et les courtes (demi-finale → finale) restent toujours ;
- matchs déplacés en les glissant, aimantés sur une grille qu'on peut couper ;
- saisie / liste **partout**, avec un widget commun.

Le plan détaillé sera écrit dans `docs/plans/phase_4.44_<nom>.md`, comme pour les
phases d'avant. Il y aura un commit par étape. Chaque étape passe `make re` sans
warning et `valgrind` (0 erreur, 0 fuite), puis CLAUDE.md est mis à jour. On
commence par les bugs.

## Étape 1 — Bug : « Exempt / Exempt » en double élimination, affichage à la Liquipedia
Cause : `fill_lower` (`stage_double.c:183-189`) fait jouer au bas les perdants du
premier tour du haut. Quand deux matchs « tête de série contre exempt » se suivent,
leurs deux perdants sont des exempts, et le match du bas oppose donc deux exempts.
`tmatch_t.real` (`stage_double.c:167-213`) compte déjà les vrais joueurs d'un match,
mais seul le classement le lit.
- Le moteur ne change pas : places et manches restent les mêmes, et les tournois en
  cours sont rejoués à l'identique.
- Affichage (`tournament_bracket.c` `boxes()` / `links()`) : on cache un match qui a
  moins de 2 vrais joueurs (`real < 2`). Le joueur qualifié par un exempt apparaît
  directement au tour suivant, comme sur la capture. Ça vaut aussi pour l'élimination
  directe (`stage_single.c` remplit `real` de la même façon).
- Un titre de colonne qui ne contient plus aucun match visible est caché
  (`stage_column_name`, `stage_read.c:156`).
- Le prochain match et la navigation au clavier ne visent jamais un match caché.
  `stage_playable` les écarte déjà, car il faut deux ids ≥ 0.
- Vérification : un banc d'essai de 5 à 64 joueurs, en élimination directe et en
  double, ne doit afficher aucun « Exempt ». Mêmes places qu'avant.

## Étape 2 — Bug : nombre d'invités du VRS ≠ joueurs cochés
Aujourd'hui `scene->invites` met à jour les cases cochées (`tour_vrs_invite`), mais
cocher une case à la main ne change pas `invites`.
- En mode VRS, le « - N + » affiche `tour_checked(scene)`. « - / + » repart de ce
  nombre, puis appelle `tour_vrs_invite`. Après chaque `check_click` ou bouton rapide,
  on fait `invites = tour_checked`.
- Fichiers : `tournament_create.c` (`vrs_row`), `tournament_players.c`.

## Étape 3 — Éditeur de bracket : Maj + clic, Suppr
Dans `click_match()` (`tournament_bracket_edit.c:190-207`) :
- un clic gauche seul sélectionne le match et le côté, sans jamais lier ;
- Maj + clic gauche sur un match d'avant = son vainqueur, Maj + clic droit = son
  perdant. On réutilise `custom_link` et le test Maj de `tournament_scene.c:149`.
  Le clic droit seul ne fait plus rien dans le canevas.
- Clic sur le titre d'une colonne = la sélectionner (`bedit_t.col_sel`, cadre).
- Suppr : supprime le match sélectionné (`custom_remove`) ou la colonne
  sélectionnée. Une colonne non vide demande un second appui, ses matchs sont retirés
  et les colonnes suivantes reculent d'un cran. Pour ça, `custom_drop_column`
  (`custom_edit.c:207`) est étendu à n'importe quelle colonne. Échap désélectionne
  avant de fermer l'éditeur.
- La ligne d'aide en haut de l'éditeur est mise à jour (« Maj + clic … »).

## Étape 4 — Matchs glissés, grille
- `bmatch_t.y` : hauteur gardée, -1 = calculée. Elle est enregistrée comme 8ᵉ champ
  d'un match de la colonne `bracket` (`yN` ou `-`, absent des anciennes lignes). Il
  faut toucher `parse_match` / `write_bracket` (`db_formats.c`) et `format_copy`.
- `match_y` (`stage_custom.c:123`) prend `y` s'il est ≥ 0. Une phase en cours garde
  la mise en page de sa copie du format.
- Glisser : appui sur un match, déplacement au-delà de quelques px, puis relâchement.
  Le match change de hauteur, et de colonne si on le lâche sur une autre. Un
  changement de colonne passe par les mêmes contrôles que `custom_move` et est refusé
  si une source passait après. Comme pour le curseur à glisser, le relâchement n'est
  pas un clic (`app->scroll_held`).
- Grille d'une demi-boîte (`TOUR_UNIT / 2`). La bascule « Grille » de la barre du
  haut est gardée dans `settings.tsv` (`bracket_grid`).
- Panneau du match : « Auto » remet `y = -1`. ↑ / ↓ déplacent le match sélectionné
  d'un cran, ← / → le changent de colonne.

## Étape 5 — Lignes
- Chaque match a sa propre verticale, placée entre deux colonnes selon son rang dans
  la colonne. La ligne arrive au milieu du côté qu'elle remplit, et non plus au
  milieu de la boîte.
- Les lignes sont dessinées avant toutes les boîtes, pour ne plus passer dessus.
- Le dessin sert à l'éditeur et au vrai bracket. On corrige au passage le cas
  `from[0] < 0` sans ligne (`tournament_bracket.c:147`).
- « Encombrante » = une ligne qui saute une colonne ou qui traverse une autre boîte
  (test des rectangles de la colonne d'arrivée). La bascule « Lignes : toutes /
  courtes » est gardée dans `settings.tsv` (`bracket_lines`) et vaut pour l'éditeur
  et le bracket. Les lignes courtes restent toujours.

## Étape 6 — Raccourcis réglables
- Une table `const` des actions (`src/core/shortcuts.c`) : nom, touche par défaut,
  fonction. La touche choisie est gardée dans `settings.tsv` (`key_<nom>`). La touche
  d'action actuelle entre dans cette table.
- Touches par défaut, celles de YT Music (je les vérifierai sur le site) :
  - Espace : lecture / pause
  - J : suivant
  - K : précédent
  - H : −10 s
  - L : +10 s
  - `=` / `-` : volume
  - M : muet
  - S : aléatoire
  - R : boucle
  - Q : page « En écoute » (étape 7)
  - 0 : début du titre
- Ces touches marchent hors saisie (`typing(app)`) et après les touches propres à la
  scène. Elles réutilisent `player_seek`, `player_volume_step`, le muet, l'aléatoire
  et la boucle (`player_controls.c`) et le suivant / précédent du lecteur.
- Touches de l'éditeur dans la même table : Suppr, et les flèches de déplacement de
  l'étape 4.
- Paramètres : une liste « Raccourcis », avec une ligne par action, que l'on change
  comme la touche d'action (`take_key`, `settings_scene.c:88`). Une touche déjà
  prise est refusée, avec le nom de l'action qui l'a.

## Étape 7 — Page « En écoute » (Q)
- Nouvelle scène `NOW_PLAYING`, ouverte par Q ou par un clic sur la pochette de la
  barre de lecture. Q ou Échap la referment avec `scene_back`.
- À gauche : la pochette en grand, le titre et les artistes (`widget_song`), la
  barre de lecture.
- À droite : la file de lecture (`player_queue`), qui défile (`scroll_t`). Le titre
  en cours est mis en avant, un clic sur un titre le joue.

## Étape 8 — Sélecteur commun (saisie / liste)
- Un widget `widget_picker` (`src/ui/widget_picker.c`) remplace les deux
  `widget_button("<" / ">")` écrits à la main :
  - les flèches restent ;
  - un clic sur la valeur ouvre soit une liste par-dessus (modèle de
    `library_sort.c` `criteria`, défilement si elle est longue, un seul sélecteur
    ouvert à la fois, état dans `app`), soit, pour un nombre, un champ
    (`widget_field` + filtre des chiffres de `tour_create_text`), validé par Entrée
    ou un clic ailleurs et borné ;
  - Échap le ferme.
- Il se fait en deux commits :
  1. le widget, la création d'un tournoi (Tirés de, Modèle, catégorie du seeding,
     tier, nombre d'invités, entrants des phases) et le panneau des formats (type,
     tailles, qualifiés, victoires / défaites) ;
  2. le reste des « < » listés : `board_picker`, l'éditeur de bracket, le VRS, la
     simulation, l'éditeur de modèles, la barre des statistiques, les actions de la
     bibliothèque, la fusion de catégories.

## Vérification
- Après chaque étape : `make re` sans warning, puis
  `valgrind --leak-check=full ./MP3player` (0 erreur, 0 fuite).
- Étape 1 : banc d'essai sur les tailles. On recrée à l'écran le cas de la capture
  (16 places en double élimination, 12 joueurs).
- Étapes 3 à 5 : on refait « Hybrid Playoffs » (capture de l'auteur) sans
  clic dans le vide, en glissant M5 et M6 sous M1 et M2. On vérifie que les lignes ne
  se confondent plus, que la bascule cache seulement les longues, et que le format
  se relit après l'enregistrement.
- Étape 6 : on change une touche, on relance, elle est gardée. Une touche prise est
  refusée. Taper dans un champ ne déclenche rien.
- Étapes 7 et 8 : on parcourt chaque écran modifié, en mode sombre aussi.
