# Phase 4.63 — Lecteur et clavier

Liste `data/Features_and_bugs.md` du 2026-12-16, découpée en quatre phases (4.62 à 4.65).

Décisions de l'auteur :
- boucle désactivée : l'aléatoire continue sans fin, la lecture dans l'ordre s'arrête au dernier titre ;
- stats des participants : classement au choix, gardé entre deux lancements ;
- simulation d'un tournoi VRS : même classement que ces stats ;
- « contre le top N » : le VRS juste avant le tournoi du match.

## Plan

1. **Titre précédent** : dans `player_skip`, au-delà de 3 s (`PREV_RESTART_MS`) ou sur le premier
   titre, revenir au début ; sinon, titre d'avant. Vaut pour le bouton et le raccourci.
2. **Icône boucle** : non = inchangée ; file = pleine ; titre = pleine avec un petit « 1 » au centre
   (`library_modes.c`, commun à « En écoute »).
3. **Barre du bas** : clic gauche hors des commandes = « En écoute » (pochette et titre compris),
   clic droit = page de la musique (`library_scene.c`, `bar_open_song`). Clic droit aussi sur le
   titre en cours de « En écoute ».
4. **Fin de file** (`next_song`, `listen_tracker.c`) : boucle désactivée + aléatoire = nouvel ordre
   tiré, sans rejouer tout de suite le même titre. « Écouter » d'une page = `player_t.single`,
   arrêt à la fin sauf si une boucle est active ; remis à 0 par tout autre lancement.
5. **Page Haut / Bas, Début / Fin** : `arrow_scroll` (`keys.c`) les change en cran de molette comme
   ↑ / ↓, et `scroll_wheel` avance d'une zone visible moins une ligne, ou va au bout. Toutes les
   listes en profitent. Début / Fin restent au curseur quand un texte est tapé, et gardent leur
   rôle dans les fenêtres au clavier ; Page Haut / Bas ajoutées aux listes de valeurs
   (`widget_pick.c`). Il s'agit des touches dédiées, pas des chiffres du pavé.
6. **Confirmation de fermeture** : nouveau `src/core/quit_ask.c`. `app_quit(app)` remplace les
   `sfRenderWindow_close` de `home.c`, `scene_nav.c`, `library_scene.c` et de la croix de la
   fenêtre (`loop.c`). Si une musique joue : fenêtre « Annuler » / « Continuer » (`widget_focus.c`),
   curseur sur « Annuler », flèches, Entrée, Échap = annuler ; elle prend tous les événements.
   En pause, ou sur Ctrl+C : fermeture directe.

## Vérification
précédent avant / après 3 s ; fins de file (aléatoire, dans l'ordre, titre seul, deux
  boucles) ; touches sur plusieurs listes et dans un champ ; fermeture en lecture et en pause.
