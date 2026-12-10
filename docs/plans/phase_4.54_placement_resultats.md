# Phase 4.54 : placer les joueurs selon leur résultat dans la phase d'avant

## Contexte
Dans tes deux captures, la place dans la phase suivante est décidée par le résultat : « 1er du groupe A » va en haut,
« 2e du groupe B » commence en bas, le vainqueur du haut saute les quarts.

Aujourd'hui, `tournament_plan_next` donne les têtes de série de la phase suivante dans l'ordre du classement de la phase
d'avant. Les 1ers de groupe passent donc déjà devant les 2es, mais il manque trois choses :
1. **L'origine est perdue.** Les quatre 1ers sont ex æquo, départagés par leur ancienne tête de série : impossible
   d'écrire « A1 contre D1 » ou d'éviter que A2 retrouve A3.
2. **Un perdant ne peut pas se qualifier** (finale du haut de la capture à 2 groupes : ses deux joueurs passent).
3. **Faire commencer des joueurs en bas** demande de dessiner tout le bracket à la main.

## L'idée
Toute phase produit des **résultats** nommés : `A1`, `B2`… (groupes, ou parties d'une phase découpée par « Taille max »),
`1er`, `2e`… si elle est d'un seul bloc, `Entrant 1`… pour ceux qui arrivent à cette phase.
Toute phase reçoit des **têtes de série** : c'est déjà l'entrée commune des cinq formats.
Il suffit donc d'un réglage entre les deux, « tête de série n ← résultat », pour marcher de n'importe quel format vers
n'importe quel autre, sans toucher aux moteurs. « Plus ou moins loin » vient alors du format d'arrivée : exempts d'une
élimination, ou côté choisi dans un bracket libre.

## Ce qui change à l'écran

### 1. Réglage « Placement » d'une phase prévue (à partir de la 2e)
Dans les réglages de la phase (création d'un tournoi et modèles), sous ceux du format :

| Choix | Têtes de série |
|---|---|
| **Classement** (par défaut) | comme aujourd'hui |
| **Par groupe** | A1 B1 C1 D1 A2 B2 C2 D2 A3… (entrants d'abord) |
| **À la main** | liste « 1 ← A1 », « 2 ← B1 »… ; part de « Par groupe », choisir un résultat échange les deux lignes |

- **Aperçu** d'une phase prévue (onglet gris) : « A1 », « D2 » dans les boîtes à la place de « - ».
- **Éditeur de bracket libre**, ouvert depuis une phase prévue : « A2 » à la place de « Tête de série 5 », dans les
  boîtes et dans la liste des sources. On place donc directement « B2 contre A3 ».
- En « Classement » après des groupes, l'origine n'est pas connue d'avance : textes actuels gardés.
- **Écran d'ajout d'une phase** (sans phase prévue) : bascule « Classement / Par groupe » au-dessus des joueurs, et
  « Phase 1 : A2 » comme note. L'échange de deux têtes de série en deux clics y existe déjà. Une phase prévue y arrive
  dans l'ordre de son placement.

### 2. Perdants qualifiés
- **Double élimination** : « Qualifiés » accepte aussi 3, 6, 12… (2, 3, 4, 6, 8…). Avec 3 : vainqueur du haut, perdant
  de la finale du haut, vainqueur du bas, placés 1, 2, 3.
- **Bracket libre** : interrupteur « Qualifié » sur un perdant sans suite.
- Deux boîtes « Qualifiés » à droite d'un match dont les deux joueurs passent.

### 3. Départ dans le bracket du bas
« Partir de… » > double élimination, dans l'éditeur de bracket libre :
- « En bas dès le départ : 0 / 2 / 4 / 8… » (valeurs qui tombent juste avec le nombre de joueurs du haut) ;
- « Fin : grande finale / demi-finales croisées » (vainqueurs du haut contre vainqueurs du bas, comme ta capture).

Le résultat reste modifiable.

## Tes deux exemples
- **4 groupes de 4** : groupes, 3 qualifiés → bracket libre « 4 en haut, 8 en bas, demi-finales croisées », Par groupe.
  Le haut donne tout seul A1-D1 et B1-C1. Les paires du bas de la capture (B2-A3, C2-D3, A2-B3, D2-C3) se choisissent
  dans l'éditeur.
- **2 groupes en double élimination** : 16 joueurs, taille max 8, 3 qualifiés → élimination directe + 3e place, Par
  groupe. Les 6 joueurs donnent exactement la capture sans rien régler : A1 et B1 en demi-finale, quarts B2-A3 et A2-B3.

## Code
Trois commits, un par partie.

1. **Placement**
   - `include/tournament.h` : `origin_t {from, pos}` (`from` -1 = entrant, sinon groupe ou partie) ; `plan_phase_t` gagne
     `placement` et `origins` / `nb_origins` (alloués). Le réglage est sur la phase prévue, pas sur `format_t` : un
     format reste réutilisable après n'importe quelle phase.
   - Nouveau `src/library/tournaments/placement.c` :
     - résultats réels d'une phase jouée (`st->groups` + `places`, `parts[p].rank`, ou `st->rank` ; seulement `out == 2`) ;
     - résultats attendus d'une phase pas encore jouée, avec les tailles de `phase_outgoing.c` ;
     - mise en ordre commune aux deux, et texte d'un résultat.
     - À la main, un résultat absent est sauté, un résultat non prévu va à la fin (suisse au nombre de sortants incertain).
   - `tournament_plan_next` (`tournament_plan.c`) s'en sert : lancement, simulation et ajout suivent sans autre code.
   - `plans.c` : copie et libération d'une phase (aussi le retrait de `phase_row`, qui n'appelle que `format_clear`).
   - `db_plans.c` : colonne `placement` en fin de `tournament_plan_phases.tsv` et `tournament_planned.tsv` (`rank`,
     `group` ou la liste ; absente = `rank`). Une phase lancée garde déjà ses joueurs dans l'ordre : rien d'autre à écrire.
   - Écran : nouveau `tournament_placement.c` (ligne et liste défilante, avec `widget_pick_list` et `scroll_t`) ;
     branchements dans `tournament_plan_edit.c`, `tournament_phase_new.c`, `tournament_preview.c`,
     `tournament_bracket.c` (`side`), `tournament_bracket_edit.c` et `_panel.c` (`tour_source_text`).
2. **Perdants qualifiés**
   - `formats.c` (`resolve_qualify`), `stage_single.c` (`elim_last_round`), `stage_double.c` : pour 3w qualifiés, le haut
     va jusqu'à w vainqueurs (tour u) et le bas s'arrête au tour 2u − 2, sans prendre les perdants du tour u.
   - `bmatch_t.pass` : 10e champ d'un match de la colonne `bracket`, absent = non (`db_formats.c`, `format_same`).
     Une seule fonction dit qui se qualifie dans un bracket libre, à la place des trois calculs actuels
     (`stage_custom.c`, `stage_qualified.c`, `phase_outgoing.c`).
   - Seconde boîte : `stage_qualified.c`, `tournament_qualified.c`. « - + » : `tournament_format_panel.c` et `sizes`.
3. **Départ en bas** : `custom_from.c` (générateur), `gen_choices` de `tournament_bracket_panel.c`.

Documentation : `docs/plans/phase_4.54_placement_resultats.md`, `CLAUDE.md` ; nouveaux fichiers dans le Makefile.

## Non compris
- Pas de croisement automatique qui repousse au plus tard deux joueurs d'un même groupe. Avec 4 groupes de 2 qualifiés,
  « Par groupe » donne A1-D2 et D1-A2 dans la même moitié : à changer « À la main ».
- Une ronde suisse ou des groupes font commencer tout le monde au même point : le placement y règle les têtes de série,
  pas une avance (pas de départ à 1-0).
- Une phase ne reçoit que les qualifiés de la phase juste avant : pas d'éliminés envoyés dans un second tableau.

## Vérification
`make re` sans warning, puis banc d'essai hors écran sur une **copie** de `data/` :
1. **Rien ne bouge** : tous tes tournois rejoués à l'identique (places, qualifiés) et fichiers actuels relus sans perte.
2. **Placement** : chaque format vers chaque format, découpé ou non, 4 à 310 joueurs, résultats au hasard : chaque
   qualifié présent une seule fois, et « A2 » attendu = le vrai 2e du groupe A quand le nombre de sortants est sûr.
3. **3, 6, 12 qualifiés** : 4 à 128 joueurs, bon nombre de qualifiés, éliminés battus deux fois, boîtes = classement.
4. **Tes deux captures** recréées dans l'appli et simulées jusqu'au bout : mêmes rencontres de départ.
5. Captures d'écran en 16:9, 16:10 et mode sombre ; modèle enregistré puis relu après redémarrage.
6. `valgrind --leak-check=full` : 0 erreur, 0 fuite.
