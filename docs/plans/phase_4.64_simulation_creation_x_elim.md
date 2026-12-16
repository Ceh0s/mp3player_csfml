# Phase 4.64 — Tournois : simulation, création, X élimination

Liste `data/Features_and_bugs.md` du 2026-12-16, découpée en quatre phases (4.62 à 4.65).

Décisions de l'auteur :
- boucle désactivée : l'aléatoire continue sans fin, la lecture dans l'ordre s'arrête au dernier titre ;
- stats des participants : classement au choix, gardé entre deux lancements ;
- simulation d'un tournoi VRS : même classement que ces stats ;
- « contre le top N » : le VRS juste avant le tournoi du match.

## Plan

1. **Simulation sans saut** : `tour_sim_stop` ne déplace le curseur et la vue que pour « Ce match ».
   « Jusqu'à » et « Fin de la phase » les laissent en place ; « Fin du tournoi » montre toujours
   les phases ajoutées.
2. **Réglages de création retenus** :
   - Nouveau tournoi : `tour_create_start` reprend ceux du dernier tournoi créé, déjà enregistrés
     (type, source, régions, seeding, catégories, tier, dotation si tapée, phases, nombre de
     joueurs). Pas de nouveau fichier ; nom et joueurs refaits.
   - Création quittée sans lancer : brouillon complet gardé dans `app` jusqu'à la fermeture ou au
     lancement (réglages, phases, joueurs cochés et leur ordre, par id). Les joueurs sont retrouvés
     comme dans `tour_candidates_again`. Vaut aussi au retour d'une page ouverte depuis la liste.
   - Une icône « Réinitialiser » abandonne le brouillon.
3. **X élimination** (éditeur de bracket libre) :
   - `bmatch_t.lower` devient le numéro du bracket de récupération (0 = haut, 1, 2, …) ; une zone
     par bracket dans l'éditeur et dans un tournoi. Fichiers : `b` inchangé, puis `b2`, `b3`… ;
     les noms des colonnes suivent. Les brackets existants se relisent à l'identique.
   - « Partir de… » : « Double élimination » devient « < X > élimination ». X = 2 garde le
     générateur actuel. Au-delà, les perdants du bracket k tombent dans le k + 1 et on sort après X
     défaites ; les vainqueurs remontent : finale du bas, puis grande finale (« Reset » : un match
     de plus par finale).
   - « Tour du bas » agit sur le bracket choisi ; « + Bracket » ajoute une zone. Limite technique :
     8 brackets de récupération.
   - Fichiers : `custom_from.c`, `custom_lower.c`, `custom_edit.c`, `custom_group.c`,
     `stage_custom.c`, `stage_part.c` (simulation « Bas 2 »), `format_copy.c`, `db_formats.c`,
     `tournament_bracket*.c`, `tournament_qualified.c`. La double élimination d'origine
     (`stage_double.c`) ne change pas.

## Vérification
les tournois existants rejoués à l'identique avant / après ; X = 2 identique à l'actuel ;
  X = 3 à 5 joués au hasard (4 à 64 joueurs) : un vainqueur, chaque éliminé a X défaites hors
  finales ; fichiers relus à l'identique.
