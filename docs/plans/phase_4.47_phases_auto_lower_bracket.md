# Phase 4.47 — `Features_and_bugs.md` du 2026-12-10

## Contexte
Nouvelle liste de l'auteur, uniquement sur les tournois : 2 bugs et 5 suggestions. Un commit par point,
bugs d'abord, sans push. Au début du travail, ce plan est copié dans
`docs/plans/phase_4.47_phases_auto_lower_bracket.md`.

Choix de l'auteur : tirage par tier sur une zone **d'environ 1,5 × N** ; tour du bas **prérempli** ;
format modifié sans être sauvegardé = **gardé pour ce tournoi seulement**.

## 1. Bug : deux nombres de participants (source VRS)
Cause : `vrs_row` (`tournament_create.c`) utilise `scene->invites`, et `quick_count`
(`tournament_players.c`) utilise `scene->quick`. Rien ne les relie, ni aux entrants des phases prévues.
- Avec la source VRS, les deux boîtes montrent et changent le même nombre, par une seule fonction
  (`tour_count_set`). Elle invite les N joueurs, et « Selon le tier » en tire autant.
- Avec des phases prévues, ce nombre est leur total (`plan_total`), quelle que soit la source. Le changer
  ajuste les entrants de la phase 1 (minimum 2). Changer les entrants dans l'éditeur des phases
  réinvite les joueurs du VRS.
- Cocher à la main reste possible ; le message « 17 / 16 joueurs » reste dans ce cas.

## 2. Bug : phases prévues non enchaînées
`tour_plan_launch` (`tournament_phase_new.c`) ne sert qu'à la création.
- Une fonction commune est appelée quand la dernière phase vient de se finir : après un vote (`tour_vote`)
  et à la fin d'une simulation (`tour_sim_stop`, avant de noter `sim_after`, pour que « Annuler la
  simulation » retire aussi la phase ajoutée). La phase suivante est lancée et affichée ; le mode
  clavier est gardé.
- Si elle ne peut pas être lancée (bracket à problème, trop de joueurs), l'écran « Phase N » s'ouvre
  prérempli, avec la raison en rouge.
- Annulation (`take_back`, `tournament_view.c`) : sur une phase prévue sans vote, « Annuler le dernier
  vote » retire la phase **et** le dernier vote de la phase d'avant. « Retirer cette phase » reste pour
  la phase 1 et les phases ajoutées à la main.
- Le « + » reste pour ajouter une phase non prévue.

## 3. Colonnes du classement expliquées
`header` de `tournament_vrs.c` : une petite ligne grise sous chaque nom de colonne, toujours visible.
- VRS / Historique :
  - Points : « Score VRS »
  - Prime devient **Gains** : « Récompenses gagnées »
  - Collectée devient **Gains battus** : « Gains des joueurs battus »
  - Réseau devient **Adversaires** : « Joueurs différents battus »
  - « 100 % = niveau du 5e » écrit une fois
- Mixte : part du VRS et catégorie de l'Elo sous leurs colonnes.
- Peak : « Après » devient « Tournoi du record ».
- Classement final d'un tournoi (`tournament_standings.c`) : « VRS » devient « Points VRS actuels ».

## 4. Tirage par tier resserré (`tournament_tier.c`)
- Le centre de chaque tier reste le milieu de sa bande actuelle (S en haut, A 15 %, B 30 %, C 52 %,
  D 80 %). Autour, N rangs visés, décalés s'ils dépassent la liste.
- Chaque joueur reçoit `écart au bord des N rangs + bruit logistique × 0,15 N` ; les N plus petits
  viennent, donc toujours exactement N. Chances : environ 97 % au centre, 50 % au bord des N rangs,
  16 % au bord de la zone de 1,5 N, puis presque rien. Un bord collé au haut ou au bas de la liste ne
  pénalise personne : les tout premiers viennent presque toujours en tier S.
- `tier_pick` garde sa signature (aussi utilisée pour le tier propre à une phase). `weight`,
  `draw_one`, `TIER_ROOM` et `TIER_FALL` disparaissent.

## 5. Supprimer une zone sélectionnée
- `custom_group_remove` (`custom_group.c`) : `custom_remove` sur chaque match groupé, du dernier au premier.
- `tour_bedit_delete` : Suppr sur un groupe demande confirmation (« Suppr encore : les N matchs
  groupés »), comme une colonne. Corbeille à côté de « N matchs groupés » dans le panneau, en deux
  clics aussi. `del_ask` est remis à zéro quand le groupe change.

## 6. Lower bracket dans l'éditeur
**Données**
- `bmatch_t.lower` : 9e champ d'un match (`b` ou `-`), absent des anciennes lignes = haut. Attention,
  `parse_match` borne aujourd'hui à 8 champs.
- `colname_t` gagne un second texte pour le bas. Dans la colonne `columns` : les `nb_cols` noms du
  haut, puis ceux du bas s'il y en a. Les fichiers actuels se relisent tels quels.
- Ordre des matchs : colonne, puis haut avant bas. À respecter dans `custom_add`, `custom_move`,
  `custom_order_ok` et `custom_group_shift`.

**Moteur** (`stage_custom.c`)
- Le haut est placé d'abord, puis `st->lower_y`, puis le bas, puis les lignes. `match_y` ne fait la
  moyenne que des sources du même bloc. La hauteur à la main d'un match du bas est comptée depuis
  `lower_y`, pour que le bas suive si le haut grandit.
- L'écran d'un tournoi dessine déjà « Bracket du bas » dès que `lower_y > 0`. `stage_round_name` lit le
  nom du bon bloc.
- Places automatiques : les vainqueurs sans suite du haut passent avant ceux du bas (règle de la 4.45).
  Aucun changement pour un bracket sans bas.

**Éditeur** (nouveau fichier `custom_lower.c` pour le calcul)
- Bouton « Tour du bas » à côté de « Colonne » ; chaque clic ajoute le tour suivant, relié :
  - premier tour : perdants de la première colonne du haut, deux par deux ;
  - autant de perdants libres que de vainqueurs du bas en attente : les uns contre les autres, croisés
    contre les revanches (`double_upper_feed` quand la taille s'y prête, sinon ordre inversé) ;
  - sinon, les vainqueurs du bas entre eux ;
  - nombre impair : un côté reste vide, signalé par `custom_problem` ;
  - plus rien à relier : la zone du bas est ouverte (si besoin) avec une colonne vide.
- La zone du bas a ses titres renommables et un « + » par colonne. Un match ou un groupe glissé d'une
  zone à l'autre change de bloc.
- « Partir de… » en double élimination (`custom_from.c`) marque ses tours du bas : la zone apparaît seule.

## 7. « Sauvegarder le format »
- Nouveau composant `tournament_format_save.c`, dans l'éditeur de bracket et dans les réglages d'une phase
  (création d'un tournoi, modèle). Il remplace « Enregistrer comme format » à l'ajout d'une phase.
- Format de l'auteur (retrouvé par id, sinon par nom, car les copies relues du disque n'ont pas d'id) :
  mis à jour sur place. Format d'origine ou nouveau : un nom est demandé, puis il est ajouté à la liste.
- Bouton estompé « Format sauvegardé » quand rien ne diffère (`format_same` dans `format_copy.c`, sans
  compter `grouped`).
- Un bracket à problème ne peut pas être sauvegardé par ce bouton.
- Sans sauvegarde, la modification ne vaut que pour le tournoi ou le modèle en cours. Les phases déjà
  lancées gardent leur copie.
- Saisie du nom : `tour_event` et `escape` (`tournament_scene.c`) la servent en premier.

## Vérification
- Toujours sur une **copie** de `data/` dans le scratchpad, jamais sur les vraies données.
- `make re` sans warning et `valgrind --leak-check=full` (0 erreur, 0 fuite).
- Bancs d'essai en C dans le scratchpad, liés aux objets du projet :
  - tirage : 60 / 310 / 1 000 joueurs, tous les tiers, 10 000 tirages : toujours N joueurs, chances qui
    décroissent, étendue comparée à l'ancienne ;
  - bracket libre : tournois existants rejoués à l'identique avant / après ; double élimination générée =
    format d'origine (4 à 64 joueurs) ; élimination directe + « Tour du bas » répété = chaque
    perdant repris une fois ;
  - suppression d'une zone : aucune référence vers un match disparu ;
  - écriture puis relecture d'un format avec bas et noms ; anciennes lignes relues ;
  - enchaînement : tournoi de 3 phases joué vote par vote et par simulation, puis annulation au passage
    d'une phase.
- Captures d'écran des écrans touchés (16:9 et 16:10). La souris ne peut pas être pilotée : clics et
  glisser sont testés en appelant les fonctions, et je dirai ce qui reste à essayer à la main.
- `CLAUDE.md` mis à jour dans chaque commit (architecture, format des données, phase 4.47).
