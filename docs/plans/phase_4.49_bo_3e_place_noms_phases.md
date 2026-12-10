# Phase 4.49 : BO de la 3e place, nom des phases

## Contexte
`data/Features_and_bugs.md` du 2026-12-10 (10:20), deux bugs des tournois :
1. le BO choisi pour la finale ne doit pas s'appliquer au match pour la 3e place ;
2. le nom d'une phase est dissocié de son type.

Un commit par bug, sans push.

## Commit 1 : fix, la 3e place se joue dans le BO des autres matchs

**Cause** : `layout` (`src/library/tournaments/stage_single.c`) fait du match pour la 3e place une copie de la finale,
BO compris.

**Correction** : il prend `fmt.bo` (ligne « Matchs »). Rien à changer pour un bracket libre (BO réglé match par match).

**Résultats déjà joués à protéger** : un bracket n'est pas enregistré, il est rejoué depuis ses manches. Dans
« Shift Frankfurt Major », la 3e place a été jouée en BO5 et gagnée 3-2 ; relue en BO3, elle changerait de vainqueur,
donc aussi le classement final, la récompense et le VRS.
- Après `stage_sort_games`, si un joueur a dans ce match plus de victoires que le BO normal ne le permet, le match a
  été joué avec l'ancienne règle : il garde `bo_final`.
- Aucune colonne ajoutée, aucun fichier réécrit.
- Limite acceptée : si on annule des votes de cette ancienne 3e place, elle repasse au BO normal.

## Commit 2 : fix, le nom d'une phase suit son type

**Cause** : une phase ajoutée copie le format de la précédente, et changer « Type » (`type_row`,
`tournament_format_panel.c`) ne touche pas au nom. La phase 4 de « Shift Frankfurt Major » est une élimination directe
nommée « Ronde suisse ». Même défaut avec les réglages : « Groupes de 4, 2 qualifiés » pour des groupes de 12 avec
4 qualifiés (« DreamHack Torino 2026 »), et un nom vide pour deux anciens tournois.

**Correction** : nom calculé à l'affichage, donc les tournois et modèles existants sont corrigés sans réécrire `data/`.

Nouveau fichier `src/library/tournaments/format_label.c` (ajouté au `Makefile`) :
- `format_origin(lib, fmt)` : format de la liste qui a le même nom **et** le même type, sinon `NULL` ;
- `format_label(lib, fmt, buf)` :
  - format de l'auteur du même type (« Hybrid Playoffs »), ou nom absent de la liste : ce nom ;
  - sinon (format d'origine, type changé, nom vide) : nom tiré des réglages : « Élimination directe » (« + 3e place »),
    « Double élimination », « Groupes de 12, 4 qualifiés » ou « 4 groupes, 2 qualifiés », « Ronde suisse »,
    « Bracket libre ».

Branché partout où le nom d'une phase est écrit : onglets (`tournament_tabs.c`), sections des participants
(`tournament_participants.c`), phases prévues et modèles (`tournament_plan_edit.c`, ligne et réglages), titre de
l'éditeur de bracket (`tournament_bracket_edit.c`).

Même confusion corrigée autour :
- **ajout d'une phase** (`tournament_phase_new.c`) : la liste n'encadre plus « Ronde suisse » une fois le type changé ;
- **« < » « > » d'une phase prévue** (`step_format`) : partent du format de même nom et type, sinon du premier du même type ;
- **« Sauvegarder le format »** (`tournament_format_save.c`) : si le type a changé, un nouveau nom est demandé au lieu
  d'écraser le format de l'auteur. La page « Formats », où l'on modifie le format lui-même, ne change pas.

## Documentation
`docs/plans/phase_4.49_bo_3e_place_noms_phases.md` (copie de ce plan) et `CLAUDE.md` (phase 4.49, architecture).

## Vérification
1. `make re` sans warning.
2. Banc d'essai hors écran sur une **copie** de `data/` :
   - classement final et vainqueur de chaque match des 9 tournois : identiques avant / après ;
   - nouvelle élimination directe BO1, BO3 et BO5 avec une finale différente : BO de la 3e place = celui des matchs,
     finale et « Match pour la 3e place » simulées jusqu'au bout ;
   - noms affichés des phases des 9 tournois et du modèle ; type changé dans une phase prévue, puis remis ;
   - « Sauvegarder le format » sur « Hybrid Playoffs » au type changé : format d'origine intact ;
   - captures des onglets, des participants, des phases prévues et de l'ajout d'une phase.
3. `valgrind --leak-check=full` sur ce banc : 0 erreur, 0 fuite.
