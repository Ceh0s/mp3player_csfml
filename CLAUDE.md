# MP3 Player (C / CSFML)

Lecteur MP3 personnel qui sert aussi de **carnet de statistiques** : temps d'écoute réel,
artistes, playlists, et classements Elo par « battles » entre deux musiques ou deux artistes
(inspiré d'une appli Reddit de classement : tier list + battle + activité).

À l'origine prévu pour tourner sur un **Raspberry Pi 4** : ce n'est plus d'actualité, mais
ça pourrait revenir. Garder le programme léger (CPU, mémoire, taille des assets).

## Règles de travail

### Langage
- **C + CSFML 2.6 uniquement** (installée dans `/usr/local`). Ne jamais proposer de
  changer de langage ou de bibliothèque graphique.
- Garder un niveau de code cohérent avec celui de l'auteur (étudiant Epitech) : pas
  d'astuces obscures, préférer le simple et lisible.
- Répondre en français.

### Norme Epitech (plus obligatoire depuis le 2026-11-24)
Décision de l'auteur : la norme (`/home/ceh0s/Documents/epitech_c_coding_style.pdf`,
vérifiée par epiclang via `make debug`) n'est **plus imposée**. La respecter coûtait du
temps et des ressources mieux employés ailleurs. Les écarts n'ont plus à être justifiés ni
signalés.
Restent **appréciés** (sans obligation) : un code lisible et facile à comprendre, des
fichiers qui font chacun leur tâche avec un nom qui la dit, des sous-dossiers par thème,
l'en-tête Epitech avec une description utile, pas de variable globale non `const`.

**Dépendance externe acceptée** : le téléchargement lance le programme `yt-dlp` (avec
`ffmpeg`), installé à part (`sudo pacman -S yt-dlp`). Ce n'est pas une bibliothèque liée :
sans lui, l'appli fonctionne et l'écran de téléchargement l'indique. De même, `curl`
(présent sur Arch, pacman en dépend) lit les pages d'une playlist sur YouTube Music ;
sans lui, aucune vidéo n'est remplacée (voir Téléchargement) et les albums restent
triés par titre. `ffmpeg` mesure aussi
l'intensité des fichiers (égalisation, `loudness.c`) ; sans lui, tout est joué tel quel.

### Textes de l'interface (depuis le 2026-11-25)
Décrire assez, sans prendre l'utilisateur pour un idiot. Pas de sous-titre, de parenthèse
explicative ni d'infobulle sur une action qui se comprend seule. Un texte n'a sa place que pour :
un format attendu, une conséquence impossible à deviner, un geste invisible (clic droit,
glisser), une icône sans texte, une donnée ; et en quelques mots. Ne jamais recopier dans
l'interface les exemples donnés par l'auteur pour expliquer une demande.

### Avant de rendre la main
1. `make re` sans warning (`-Wall -Wextra`).
2. `make debug` (epiclang) : facultatif, la norme n'est plus imposée.
3. `valgrind --leak-check=full ./MP3player` : 0 erreur, 0 fuite.
4. Commiter chaque tâche finie et vérifiée (un commit par tâche, sans push), sauf indication
   contraire de l'auteur (depuis le 2026-11-25). `music/` et `data/` sont ignorés par git.

## Architecture

```
main.c
include/   app.h (app_t)  scene.h (scènes, home_t, libscene_t, edit_t, battle_t, ranking_t,
           pledit_t, boards_t, dlscene_t, dupscene_t, setscene_t, selection_t,
           tourscene_t, albumscene_t)  song.h
           (song_t, fprint_t, artist_t, link_t, playlist_t, album_t, album_song_t, board_t, rule_t, rejected_t,
           source_t, note_t, period_t, video_alias_t, envelope_t, not_dup_t, dup_info_t, dup_pair_t, like_t, tie_order_t,
           suggest_t, sug_state_t, settings_t, library_t, id3_tag_t)  tournament.h
           (tournament_t, format_t, phase_t, tgame_t, tmatch_t, tplace_t, stage_t,
           tfinal_t)
           download.h
           (download_t, dl_options_t, dl_entry_t, dl_report_t)  elo.h (arena_t, elo_t,
           rank_t, ranked_t, pool_t)
           player.h  ui.h (ui_def_t, ui_t, widgets_t, image_t)  mp3player.h (constantes,
           prototypes)
src/core/              création/destruction de l'app, instance unique,
                       confirmation de fermeture (quit_ask.c : musique en cours
                       ou téléchargement),
                       raccourcis réglables (shortcuts.c),
                       boucle à tick, fenêtre, vue, signaux,
                       nom affiché d'une touche (key_names.c),
                       touches maintenues (keys.c : seuls Retour arrière et flèches répètent ;
                       ↑ / ↓ = un cran de molette, donc défilement de toutes les listes,
                       mais d'une ligne d'un coup : app->arrow_key, scroll_wheel ;
                       pas en mode clavier d'un bracket)
src/scene/             table des scènes
    now/               « En écoute » (Q) : titre en cours en grand, file de
                       lecture (ouverte sur le titre en cours, place gardée au
                       retour d'une page : app->now_scroll), barre de lecture
    albums/            « Albums » (bouton de la bibliothèque) : pochettes
                       (albums_grid), album ouvert (album_page : Lire /
                       Aléatoire, clic = jouer l'album depuis ce titre, clic
                       droit = sa page ; app->album_open et la place
                       (app->album_keep : grille, album) gardés au retour ;
                       crayon d'une piste = titre choisi à la main :
                       album_pick)
    home/              écran d'accueil (bouton play + menu Bibliothèque / Battle /
                       Tournois / Classements / Statistiques / Doublons / Paramètres)
    library/           liste des musiques + barre de lecture (pochette du titre en
                       cours, clic = sa page) + onglets de playlists
                       + barre de tri et glisser-déposer (library_scene.c, _list,
                       _view, _tabs, _bar, _layout, _sort, _drag), défilement fluide
                       et slider (_scroll), place gardée au retour (_keep), avis (_likes),
                       mode sélection (_select, _select_view) et ses actions en lot
                       (_actions, _action_rows, _bulk, _insert)
    edit/              écran d'édition (page principale, lignes d'artistes, sous elles
                       provenance et barres de stats qui défilent (edit_summary), recherche/fusion,
                       saisie, page des suggestions de titre, page artiste (clic sur
                       un de ses titres = sa page dans la même scène, retour à
                       l'artiste : edit_trail.c), page « Découverte » :
                         edit_notes, edit_periods, edit_periods_save)
    battle/            face-à-face de deux musiques ou deux artistes (scène, vue, vote,
                       battle_listen : avis, écoute sous la carte
                       pour ne jamais voter en la réglant, cadre du choix au clavier)
    ranking/           tier list (noms ou images : ranking_tiles.c ; clic sur un tier =
                       lui seul en grand), leaderboard (ex æquo « - », vue par défaut, ouvert
                       en bas : découverte sans spoiler),
                       départage (ranking_ties, _drag, _order), reset (_reset),
                       historique des battles (ranking_history.c : dernière en
                       haut, Elo et places avant / après en vert / rouge / gris,
                       face à face ; aussi ouvert par le bouton « Historique » de
                       la battle), clic droit = page de la musique ou de
                       l'artiste, état gardé au retour (_open, app->ranking_keep)
    settings/          paramètres (aide au survol, touche d'action : la touche
                       suivante est prise, Échap annule)
    tournament/        tournois : liste (_list), création à gauche (_create) et
                       participants à droite (_players : cases, Maj + clic = plage,
                       deux clics sur des numéros = échange de têtes de série ;
                       tirage selon le tier : _draw) ou
                       pool des catégories des manches (_pool), nouvelle phase
                       (_phase_new : liste des formats, réglages _format_panel,
                       « Sauvegarder le format » : _format_save ;
                       page « Formats » : _format_page, ouverte depuis la liste
                       des tournois ou le crayon d'un format, modèles de tournoi :
                       _plan_edit (format d'une phase choisi aussi dans ses
                       réglages : « < > » ou liste ; « - N + » phases, corbeille
                       par ligne, liste qui défile, « Phase N » glissé = phase
                       déplacée : _plan_drag), aussi phases prévues à la création :
                       _create_phases, têtes de série d'une phase :
                       _placement ; joueurs : qualifiés
                       d'office puis classement de la phase d'avant, N premiers /
                       derniers), onglets des phases (_tabs, prévues comprises : aperçu
                       vide _preview ; « + » quand la dernière est finie), tableaux des groupes (_groups, aussi
                       celui de la suisse : _swiss), page d'un tournoi
                       (_view : prochain match ou vainqueur, annuler le dernier
                       vote, suppression en deux clics, crayon = renommer ;
                       Ctrl+F, aussi dans « Classement VRS » : _find), bracket
                       éditeur d'un bracket libre (_bracket_edit : aperçu,
                       clic puis Maj + clic, Suppr, noms des colonnes ;
                       joueurs de départ à placer : _bracket_starts ;
                       matchs glissés, zone glissée dans le vide = groupe
                       déplacé ensemble : _bracket_drag ; lignes : _links ; _bracket_panel :
                       match choisi, condition, « Partir de… »),
                       (_qualified : boîtes des qualifiés ;
                       _bracket : curseur en cadre blanc, défilement en largeur
                       au-delà de 7 tours : _follow, Maj + molette, ← / →),
                       choix d'un match au clavier (_navigate : touche d'action,
                       flèches entre rencontres jouables, Entrée), match
                       (_match : cartes de la battle, catégorie tirée ; manches
                       jouées et catégories restantes : _match_info, aussi
                       fenêtre au clic sur un match fini), passage
                       d'un mode à l'autre (_open ; curseur sur la rencontre jouée
                       au retour d'un match), tournoi ouvert gardé au retour
                       d'une page (app->tourney_open), onglets Participants
                       (_participants : cartes sur 4 colonnes, en sections par
                       phase d'entrée puis « En attente », bandeau = moyen
                       d'invitation (« Invité ») ;
                       carte dépliée = onglets Stats (barres dans le classement
                       source, lues au premier dessin) et Artistes / Titres ;
                       « Tout déplier ») et Classement (_standings : places finales,
                       en blocs par place à la Liquipedia : place et
                       récompense une fois, centrées sur la partie visible,
                       fonds alternés, 1er / 2e / 3e en pastille, barre et
                       fond or / argent / bronze ;
                       « provisoire » tant qu'il n'est pas fini ; Récompense et
                       VRS : points actuels) ; « Classement VRS » (_vrs : musiques
                       ou artistes, par région ; vue « Stats » : _records, ses
                       filtres : _records_filter) ; brouillon d'une création
                       quittée (_draft) ; création depuis le VRS
                       (_regions : invités, régions cochées et leurs quotas) ;
                       simulation (_sim_view : fenêtre, déroulé par tick, annulation)
    stats/             statistiques d'écoute : leaderboard des titres ou artistes, par
                       playlist, entre deux dates, Elo à côté si voulu (_bar, _dates,
                       _build, _view)
                       ; clic droit sur une ligne = page de la musique ou de
                       l'artiste (pages/page_open.c)
    playlist/          édition d'une playlist (nom, titres cochés, suppression, import des dates :
                         pledit_takeout.c)
    boards/            gestion des classements personnalisés (liste, règles, ajout)
    download/          écran de téléchargement (adresse, options : durée, playlists de
                       réception, lien ; progression, résumé) et liste par-dessus
                       (download_popup : hors durée / refusés / retirés / exclus /
                       indisponibles / bilan ; refusés et exclus : _refused_view,
                       _excluded_view, archivage commun : _archive_view ; noms
                       d'artistes à vérifier : _split_view)
    duplicates/        doublons : analyse du son une musique par tick, groupes
                       (_row, _block), fusions à la main et automatiques (_merge),
                       fichiers au son identique (_same), tri après un choix (_refresh)
    pages/             morceaux d'écran réutilisables (artist_page, category_bar,
                       board_bar : classement + musiques/artistes, image_box : import,
                       like_buttons : J'aime / Je n'aime pas, listen_bar : écoute hors
                       lecteur, curseur à glisser, volume_bar : volume
                       (icône muet, curseur en dB), search_field : champ de recherche,
                       category_list : liste des catégories, category_edit :
                       fenêtre d'une catégorie, stat_panel : barres de stats d'une page)
src/ui/                tables d'éléments (atlas), collisions, formes, widgets, coupe d'une
                       zone de l'écran (clip.c), défilement commun des
                       listes (scroll.c : calcul ; scroll_bar.c : coupe
                       et barre), icônes de
                       l'atlas (widget_icon.c : contour, disque plein = état actif,
                       estompé = inactif), interrupteur (widget_switch.c), ligne de titre (widget_song.c : titre en
                       gros, artistes dessous), « … » (text_fit.c), champ de
                       saisie (widget_field.c : curseur cliquable, texte qui défile ;
                       field_select.c : sélection en glissant, double-clic = mot),
                       polices de secours (text_fallback.c : un caractère absent de
                       font.ttf prend Noto Sans JP puis FreeSerif, caractère par
                       caractère ; tout texte passe par text_draw / text_width /
                       text_char_x),
                       valeur d'un sélecteur cliquée : liste ou nombre
                       tapé (widget_pick.c),
                       fenêtre utilisée au clavier (widget_focus.c),
                       widgets image / infobulle (widget_help : seulement si l'aide au
                       survol est activée), cache des textures d'images
src/elo/               catégories (valeurs par défaut), calcul Elo, score (TOTAL),
                       artistes par moyenne de leurs titres (elo_mean.c),
                       rang en pourcentage (elo_percent.c), pool d'une arène, paires,
                       reset (ligne « reset » dans battles.log), historique d'une
                       arène (elo_history.c : battles.log rejoué pour ce type et ce
                       classement, places comptées dans la poule actuelle)
src/audio/             lecteur (un sfMusic ouvert, plus le titre suivant amorcé
                       10 s avant la fin et lancé à la fin exacte : player_next.c),
                       file de lecture (aléatoire :
                       player_shuffle.c, boucle), temps d'écoute,
                       écoute en battle (preview.c : second sfMusic, jamais compté),
                       stop, ±10 s, volume en dB et muet (player_controls.c),
                       égalisation des fichiers forts mesurés par ffmpeg
                       (loudness.c)
src/download/          téléchargement par yt-dlp : lancement (liste ou vidéo), suivi à
                       chaque tick, lecture de la liste, tri des vidéos, ajout du mp3,
                       titres hors durée, titres retirés d'une playlist du site, bilan
                       (download_report.c), raisons des échecs en français (dl_reason.c),
                       ordre de la playlist du site (download_order.c), nouvelle
                       version d'un réupload retrouvée (download_reupload.c),
                       vidéo jouée à la place par YouTube Music (download_swap.c,
                       lecture des pages : swap_parse.c)
src/library/           chargement / rafraîchissement / destruction de la bibliothèque
    albums/            albums trouvés dans les tags (voir phase 4.67), refaits à
                       chaque library_refresh, jamais enregistrés ; ordre des
                       pistes et année lus sur YouTube Music (album_fetch.c,
                       réponses : album_json.c, rattachement : album_order.c,
                       album_tracks.tsv : album_infos.c ; phase 4.68),
                       pistes associées à la main (album_links.c,
                       album_links.tsv ; phase 4.71)
    file/              fichiers sur disque : validation mp3, empreinte audio, scan du
                       dossier, durées, fichiers au son identique à un autre
                       (same_files.c : même empreinte, gardés à part), oubli des
                       fichiers effacés sans rescan (missing_files.c), corbeille (trash.c)
    id3/               lecture des tags ID3 et de la pochette (APIC)
    images/            images des musiques/artistes : miniatures, import, nettoyage du
                       chemin, réparation unique des images décalées (cover_check.c)
    playlists/         playlists, vue des musiques présentes, tri (critère, sens,
                       ordre personnalisé), filtre par texte (view_filter.c)
    boards/            classements, règles inclure/exclure, appartenance d'une musique,
                       classement auto par playlist, ordre de départage
    notes/             où et quand une musique a été trouvée (textes de l'auteur)
    periods/           périodes des musiques dans les playlists : suivi (periods_sync.c),
                       résumé (periods_sum.c), import Takeout (takeout.c, _songs)
    likes/             avis (+1/-1) et playlists auto « Titres likés / dislikés »
    categories/        réglages des catégories (category_opts.c : total,
                       affichée, qualité / défaut, description), catégories de
                       l'auteur (category_custom.c : créer, renommer, supprimer),
                       stats réglées à la main (manual_stats.c), qualité / défaut
                       propre à un classement (board_flaws.c), anciennes catégories
                       fusionnées (category_merge.c), ordre d'affichage
                       (category_order.c)
    suggest/           suggestions de titre (règles indépendantes, sûres seulement ;
                       « X feat. Y - Titre » : artiste X, Y en featuring),
                       états cacher/supprimer, application (titre + artistes)
    songs/             chansons, empreintes connues, résolution des alias, édition, fusion,
                       suppression des fichiers (demandée seulement), oubli d'un
                       exclu (song_forget.c, _refs : références, _logs : journaux)
    videos/            vidéo d'origine d'un fichier (id), vidéos jouées sous un autre id
                       (video_alias.c), titres refusés, exclus
                       (musique d'un exclu retrouvée dans edits.log : excluded_song.c),
                       indisponibles, adresses liées aux playlists
    duplicates/        doublons : titre nettoyé, artistes (uploader compris), paires
                       regroupées (dup_groups.c), enveloppe sonore et comparaison,
                       paires « pas un doublon »
    artists/           artistes, liens, noms affichés, stats et détail par artiste,
                       renommage (artist_rename.c : un nom déjà pris = fusion), noms
                       en liste séparés, « A & B » si A et B sont connus
                       (artist_split.c, choix gardés :
                       split_choices.c), ordre des artistes d'une musique
                       (link_order.c)
    stats/             statistiques : lecture de listens.log, sommes (compteurs ou
                       période), tri
    tournaments/       tournois : liste, joueurs, manches (tournament.c), phases
                       (tournament_phase.c : ajout, retrait, joueurs en attente),
                       formats (formats.c : ceux d'origine, ceux de l'auteur,
                       modulable), modèles de tournoi (plans.c ; phase suivante
                       prévue : tournament_plan.c ; ses têtes de série tirées
                       des résultats : placement.c), phase rejouée depuis ses joueurs et ses manches
                       (stage.c, coupée en parties au-delà de sa taille
                       max : stage_split.c, matchs qui qualifient :
                       stage_qualified.c, élimination directe : stage_single.c, double
                       élimination : stage_double.c, groupes : stage_groups.c,
                       bracket libre : stage_custom.c, ses matchs alloués
                       (format_copy.c : copie propre à chaque format qui
                       les garde ; nom affiché d'une phase :
                       format_label.c), fait d'une élimination
                       d'origine : custom_from.c (départs en bas, demi-finales
                       croisées : custom_hybrid.c), modifié : custom_edit.c,
                       matchs groupés déplacés ensemble : custom_group.c,
                       tour suivant d'un bracket du bas : custom_lower.c,
                       X élimination : custom_multi.c,
                       ronde suisse : stage_swiss.c, appariements :
                       swiss_pairs.c (par bilan : swiss_bilan.c), classement : swiss_standings.c,
                       départages communs : stage_rank.c), lecture
                       (prochain match, noms des tours, places : stage_read.c),
                       classement final (tournament_final.c : dernière phase,
                       puis qualifiés d'office, puis éliminés des phases
                       d'avant ; places inconnues tant que quelqu'un attend,
                       sauf celles des éliminés des phases d'avant),
                       catégorie d'une manche (dans la pool) et vote (_game),
                       dotation et récompense de chaque place
                       (tournament_prize.c : première moitié payée, part en 1 / p),
                       manche simulée (tournament_sim.c), sortants d'une
                       phase et taille des phases prévues
                       (phase_outgoing.c), parties simulées
                       seules (stage_part.c : haut / bas, groupe, bilan),
                       tier d'un tournoi et
                       joueurs qui viennent (tournament_tier.c)
    vrs/               VRS (vrs.c) : fenêtre des tournois finis (ou tous, ou jusqu'à une
                       date : vrs_span_t), lus une seule fois (vrs_tours.c), peak (vrs_peak.c),
                       statistiques des joueurs (vrs_records.c), prime
                       offerte, collectée, réseau (vrs_factors.c), tête-à-tête
                       et places (vrs_h2h.c), quotas d'invitation des régions
                       (vrs_quotas.c), classement mixte (vrs_mixed.c : rangs en %
                       du VRS et de l'Elo de l'arène, moyenne pondérée), réserve (vrs_reserve.c :
                       membres d'une playlist absents du VRS du jour ajoutés à 400 points)
src/data/              lecture/écriture TSV, migration, journaux
src/utils/             UTF-8 (pas à pas : utf8_step.c), chaînes, découpage en mots,
                       saisie de texte au curseur (text_caret.c : flèches, Début, Fin,
                       Suppr, Maj = sélection, Ctrl = mot par mot ; text_input.c :
                       Ctrl+A / C / X / V, la frappe remplace la sélection)
assets/       atlas.png (47 icônes 256 px sur 10 colonnes : contours, puis les mêmes
              en disque plein à l'indice + NB_ICONS, enum icon_e de ui.h ; refait par
              tools/atlas/make_atlas.sh), fonds JPEG, font.ttf,
              font_jp.otf (Noto Sans JP Medium, licence OFL : japonais, chinois,
              cyrillique, grec), font_serif.otf (FreeSerif, GPL avec exception
              pour les polices : thaï, « ⧸ », maths), no_cover.png (image par
              défaut, provisoire : l'auteur fournira la sienne), alsoft.conf (lu par
              OpenAL via `ALSOFT_CONF`, posé au début de `main` : pas de HRTF sur un
              casque, qui amincissait les basses ; phase 4.70)
tools/atlas/  make_atlas.sh (magick + rsvg-convert) : les 25 premières icônes viennent
              de base.png (atlas dessiné à la main), les suivantes de icons/<nom>.svg
              (symbole blanc en currentColor, viewBox 256) dans l'ordre de icons.txt.
              Nouvelle icône = un SVG, une ligne dans icons.txt, une valeur en fin
              d'enum icon_e, puis relancer le script depuis la racine.
```

Principes en place :
- **Boucle à tick** (reprise de wolf3d) : 33 ms par tour, `sfSleep` du reste.
- **Vue étendue** : coordonnées de design 1920×1080, la vue garde au moins cette zone et
  s'agrandit selon le ratio (1920×1200 en 16:10, plus large en 21:9), sans déformation.
  Souris convertie avec `sfRenderWindow_mapPixelToCoords`.
- **Tables `const` d'éléments** (idée de myworld) : `{id, anchor, {x, y, w, h, tx, ty, tw, th}}`,
  ancrage `ANCHOR_TOP` / `ANCHOR_CENTER` / `ANCHOR_BOTTOM`. La même table sert à l'affichage
  et aux clics.
- **Table de scènes** (comme `st_update` de wolf3d) : `init / event / update / draw / layout /
  destroy`, `update` peut être `NULL`. Seule la scène affichée est chargée.
- **Navigation comme un chemin de dossier** (`src/scene/scene_nav.c`) : `app->path` garde les
  scènes parentes depuis l'accueil. `scene_open` descend (`cd battle`), `scene_back` remonte
  (`cd ..`) et ferme l'appli depuis l'accueil. Échap appelle `scene_back` (dans `global_event`,
  sauf l'édition et la gestion des classements, qui remontent d'abord leurs sous-pages, et
  le téléchargement, qui ferme d'abord sa liste par-dessus ;
  Espace = lecture/pause sauf dans les écrans de saisie). Ne jamais écrire `next_scene`
  directement.
- **Widgets en mode immédiat** (écran d'édition) : une fonction décrit l'écran, appelée en
  `WG_DRAW` pour dessiner et en `WG_CLICK` au clic ; un seul `sfText`, un seul rectangle,
  une forme image carrée et une ronde réutilisés. L'infobulle (`widget_tip`) est mémorisée
  puis dessinée en dernier (`widget_tip_draw`).
- **Icônes plutôt que boutons texte** (allègement des écrans) : `widget_icon_tip` = icône
  seule + son nom en infobulle (toujours affichée), pour une action évidente ou répétée sur
  chaque ligne ; `widget_icon_button` = icône à gauche du texte pour les actions principales ;
  le texte reste pour une confirmation en deux clics ou une bascule qui écrit son état.
  « Retour » = flèche `widget_back` en haut à gauche de chaque écran (Échap fait pareil),
  « Fermer » d'une fenêtre par-dessus = croix juste à sa droite.
- **Mode sombre** (Paramètres, `src/ui/dark_mode.c`) : appliqué à chaque image aux points
  communs, sans toucher aux couleurs des écrans : pas de fond (`background_draw`), textes
  (`text_draw`) et rectangles (`widget_rect`) à 80 % (`dark_soften`), icônes estompées,
  images et sprites teintés (`dark_tint`), boutons gris foncé opaques (`widget_box`). Les
  éléments noirs sont inversés : image par défaut (`no_cover_dark`, inversée au lancement),
  lettres des tiers en blanc sur une case assombrie.
- **Images** : chargées à la demande (`image_get`) et libérées à chaque changement de scène.
  Musiques carrées, artistes ronds (comme YT Music).
- **Téléchargement** : `fork` + `execvp("yt-dlp")` dans son propre groupe de processus,
  sortie lue sans attendre (tube `O_NONBLOCK`) et fin détectée par `waitpid(WNOHANG)` à
  chaque tick : ni thread ni variable globale. Annulé à la fermeture.
  Plusieurs liens séparés par `;` (découpés par `stwa_delimiter`, `src/utils/str_split.c`,
  repris de la wlib de l'auteur) forment une file : un seul yt-dlp à la fois
  (`src/download/download_queue.c`). Chaque lien est d'abord **listé** (`--flat-playlist
  -O`, une ligne par vidéo : id, durée, état live, adresse, titre ; rien n'est téléchargé),
  puis chaque vidéo est triée (`download_sort.c`) : déjà dans `music/` (retrouvée par son
  id, `song_by_video`) → seulement ajoutée aux playlists ; privée, supprimée ou live →
  ignorée ; hors de la durée choisie → mise de côté (`flagged`) ; sinon téléchargée **une
  par une**. Une vidéo finie est ajoutée seule à la bibliothèque (`download_add.c`, sans
  rescanner tout le dossier) puis aux **playlists de réception** (`dl_options_t.targets`,
  la playlist ouverte dans la bibliothèque est présélectionnée). Un échec est compté et la
  file continue. Options copiées au démarrage d'une file (`dl_options_t`), donc modifier
  l'écran ne change pas une file en cours.
  **Durée min / max** (vide = sans limite, la dernière tapée est gardée jusqu'à la
  fermeture, `app->dl_range`) : les titres hors plage attendent une décision
  dans la liste « Hors durée » (ouverte seule à la fin de la file, ou à la main) :
  télécharger (rejoint la file, ou en démarre une sans lien) ou refuser. Un refus est gardé
  dans `rejected.tsv` et écarte la vidéo **tant qu'elle reste hors de la plage**. Revenue
  dans la plage, elle n'est pas téléchargée seule : elle repasse dans « Hors durée »
  (« Déjà refusé ») ; « Télécharger » efface le refus, « Refuser » l'écarte pour de bon
  (`in_range`, annulable dans « Refusés »).
  **Lien adresse ↔ playlist** (un seul lien, une seule playlist de réception) : gardé dans
  `playlist_sources.tsv` avec la plage et l'option « Signaler les titres retirés » ;
  « Synchroniser » (bibliothèque, onglet de la playlist) rouvre le téléchargement rempli et
  le lance (`app->sync_playlist`). **Ordre du site** : pour un seul lien vers une seule
  playlist, liste réussie de plus d'une vidéo, la playlist locale prend l'ordre de la liste
  de yt-dlp à la fin de la file (pas si elle est annulée) ; les titres sans vidéo listée
  restent après, dans leur ordre. L'ordre personnalisé n'est pas touché.
  **Réuploads** : une vidéo « not available » (déjà connue ou qui vient d'échouer) est
  cherchée parmi les musiques présentes avec les règles des doublons (même cœur de titre
  et version, chaîne de la vidéo parmi les artistes, durée à 15 s près ; la liste de
  yt-dlp donne la chaîne même pour une vidéo indisponible). Une seule correspondance, ou
  une seule auto-générée : elle est ajoutée aux playlists à la place, à sa place dans
  l'ordre du site (« réupload : remplacé par … » dans le bilan).
  **Versions jouées par YouTube Music** : une playlist garde l'id d'une vidéo qui n'est
  plus servie, et le site joue une autre version à sa place ; yt-dlp ne liste que
  l'ancien id. Après la liste d'une adresse `list=`, l'étape `DL_STEP_SWAP` lance `curl`
  sur l'API web de YouTube Music (`youtubei/v1/browse`, client `WEB_REMIX`, pages de
  100, jeton `continuationCommand`, au plus 20 pages), page écrite dans
  `data/ytm_page.json` puis effacée. Chaque titre y donne l'id gardé (cible du bouton
  J'aime) puis l'id joué (`playlistItemData`) : l'entrée listée prend l'id joué
  (`dl_entry_t.swapped`, « version jouée par YouTube Music » dans le bilan), avant le
  repérage des titres retirés et le tri. L'ancien id est gardé s'il est déjà dans
  `music/`, ou si une autre version **auto-générée** y est retrouvée par les règles des
  réuploads (sauf si c'est la version jouée) : pas de doublon téléchargé. Un clip ou
  l'upload d'une autre chaîne ne retient rien : la version jouée est téléchargée
  (phase 4.71). API interne : si elle change
  ou échoue (réseau, playlist privée), rien n'est remplacé.
  Les titres de la playlist locale dont la vidéo n'est plus listée sont proposés (garder / retirer de la playlist / supprimer le fichier, demandé
  deux fois) ; seulement si la liste a réussi et n'est pas vide, et jamais un titre sans
  vidéo connue. Progression « élément x / n » sur les vidéos retenues. Bascule « Cookies
  firefox » (`DL_BROWSER`, session seulement) pour les playlists privées
  (`--cookies-from-browser`). Taille et temps restant de toute la file estimés à partir de
  la moyenne des éléments finis, lus dans les lignes de progression de yt-dlp
  (`src/download/download_stats.c`, affichage `download_stats_view.c`).
  Fichiers nommés `titre [id].mp3` (deux vidéos au même titre ne s'écrasent plus,
  `--no-overwrites`) ; l'id YouTube est retiré du nom affiché (`scan_music.c`). Avant
  chaque file, `data/downloads.archive` est réécrit depuis les mp3 présents (tag `purl`
  écrit par yt-dlp, gardé dans `fprint_t.source`) : yt-dlp saute ces vidéos sans les
  télécharger (`--download-archive`), l'écran compte les vidéos ignorées.
- **Doublons** (scène `DUPLICATES`, depuis l'accueil, ou depuis le résumé d'un téléchargement
  avec `app->dup_since` = début de la file : seulement les nouveaux titres). Les paires
  trouvées sont regroupées (A ~ B et B ~ C = un groupe de trois). Deux étapes :
  1. métadonnées (`src/library/duplicates/`) : même cœur de titre (sans « Artiste - »,
     parenthèses/crochets, featurings, « official video »…), mêmes mots de version (remix,
     live, slowed, extended… : un remix n'est pas l'original), un artiste en commun (liens,
     tag = souvent la chaîne, nom avant « - » ; « - Topic », « VEVO », « Official » retirés),
     durées à 15 s près ;
  2. son, seulement pour ces paires : enveloppe = volume toutes les 100 ms (décodage
     `sfSoundBuffer`, un fichier par tick, pas au-delà de 20 min), comparée par corrélation
     des **variations** de volume avec un décalage jusqu'à 16 s. Mesuré sur la bibliothèque :
     musiques différentes < 30, mêmes enregistrements 74 à 99. ≥ 70 « même enregistrement »,
     40 à 69 « probable », < 40 écartée (deux homonymes). Cache `envelopes.tsv`.
  Chaque musique est comparée à la **référence** du groupe : la version auto-générée par
  YouTube (« Auto-generated by YouTube. » dans la description, `song_t.autogen`, relu à
  chaque scan), sinon la plus écoutée. Chaque ligne dit « Auto-généré » ou « Clip / autre
  upload » et peut être écoutée (`preview.c`, rien n'est compté). Un autre upload au son
  identique à ≥ 99 % (`DUP_AUTO`) à une version auto-générée y est **fusionné tout seul** à
  la fin de l'analyse.
  Choix : « Garder celui-ci » (les autres y sont fusionnés, `song_merge`), avec bascule
  « Supprimer le fichier en trop » (gardée dans `settings.tsv`, vaut aussi pour les fusions
  automatiques), ou « Pas un doublon » (la ligne sort du groupe, `not_duplicates.tsv`).
  Deux fichiers au son identique à l'octet (même empreinte, deux vidéos du même
  enregistrement) : le second n'est pas une musique, il est gardé dans `lib->same_files`
  (sa vidéo compte comme présente) et l'écran propose de l'effacer (« Fichiers
  identiques », demandé deux fois).
- **Lignes de titre** (bibliothèque, classements, statistiques, doublons, playlists,
  titres retirés, recherche de l'édition) : titre en gros, artistes en gris dessous
  (`widget_song`), coupés par « … » si le paramètre `ellipsis` est actif. Les lignes de
  la bibliothèque font 64 px ; un clic est cherché par la position de la souris. Avis
  à droite de chaque ligne (les deux icônes au survol, l'avis donné toujours visible).
  Tri : bouton « Tri : … » qui ouvre la liste des critères, sens par une icône.
- **Défilement** (`scroll_t`, `src/ui/scroll.c`, `scroll_bar.c`) : toute liste plus haute que
  sa zone défile en pixels, en douceur, avec une barre à droite (saisie, glissée, clic sur la
  piste). À chaque dessin, la liste donne sa zone et la hauteur de son contenu
  (`scroll_frame`), place ses lignes avec `scroll_y`, saute celles hors de vue
  (`scroll_seen`) et les entoure de `scroll_rows_begin` / `_end` (coupe ; au clic, rien
  hors de la zone ; `mouse_in_rect` ignore la souris hors de la coupe). Molette =
  `scroll_wheel` (deux lignes en douceur ; une flèche ↑ / ↓ va d'un coup au haut de la ligne
  suivante ou précédente, `scroll_snap` ; doublons : bords des groupes et de leurs lignes),
  remise en haut ou place gardée = `scroll_jump`. Dans
  `update` : `scroll_grab` (appui sur la barre) puis `scroll_update` ; le relâchement qui
  suit est avalé par `loop.c` (`app->scroll_held`). Listes : bibliothèque, classements
  (leaderboard, départage avec défilement auto en glissant, historique, tier ouvert),
  statistiques, doublons, playlist, listes du téléchargement, page « Découverte » (une
  barre par colonne), titres de la page artiste, classements personnalisés et leurs règles.
- **Échap** remonte aussi : classements (fenêtre de reset), bibliothèque (liste des
  tris, fenêtre des actions, puis mode sélection), statistiques (champ de date). Les écrans avec saisie gèrent Espace eux-mêmes.
- **Recherche** (`search_field.c`, `app->search`, vidée à chaque changement d'écran, sauf
  au retour dans la bibliothèque) :
  bibliothèque (la file de lecture suit le filtre, `player_t.filter`), doublons,
  classements (trois onglets, vrai rang gardé), liste du téléchargement. Clic dessus = elle
  reçoit les touches (Espace compris), Entrée ou un clic ailleurs les rend ; Échap la vide
  d'abord. Le glisser-déposer est coupé pendant une recherche.
  **Ctrl+F des tournois** (`tournament_find.c`, page d'un tournoi et « Classement VRS ») :
  rien n'est filtré, les lignes et côtés de match trouvés sont surlignés ; le résultat
  courant (cadre orange) est amené en vue, Entrée = suivant, Maj + Entrée = précédent
  (`search_t.find` / `step`), « 2 / 5 » dans le champ, placé en bas de l'écran. Les écrans
  donnent leurs résultats en se dessinant (`tour_find_add`), une phase les siens par colonne
  puis hauteur ; changer d'onglet ou de vue repart du premier. Pas de raccourci du lecteur
  avec Ctrl tenu.
- **Arène** (`app->arena`) : type (musiques/artistes) + classement + catégorie, partagée par
  les scènes battle et classements.
- **Catégories** : le tableau `const` de `elo_categories.c` donne les `NB_BUILTIN` catégories
  d'origine et leurs valeurs par défaut, copiées dans `lib->cats` (nom compris) ; les
  catégories créées par l'auteur suivent (`custom`, `lib->nb_cats` en tout, au plus
  `MAX_CATEGORIES`). Toute stat se renomme (colonne catégorie de `battles.log` et
  `battles_undone.log` réécrite, `db_category_rename.c` ; une catégorie d'origine est
  retrouvée par son nom d'origine, `cat_opt_t.def`, `stat_find_default`). Toute catégorie
  sauf « Tout confondu » se supprime (une d'origine est notée `removed` dans
  `categories.tsv`, `lib->builtin_gone`, et retirée au chargement par
  `category_drop_gone` ; deux clics ; les
  suivantes reculent d'un cran, Elo rejoués, ses battles restent dans le log et sont
  ignorées : la recréer au même nom les retrouve). Noms toujours lus par
  `category_name(lib, cat)` / `stat_name(lib, stat)`. `lib->cats` (`categories.tsv`) garde
  aussi les choix de l'auteur : compté dans TOTAL
  (et tiré par « Catégorie aléatoire », `category_rated(lib, cat)`), barre affichée,
  qualité ou défaut (un défaut compté dans TOTAL compte à l'envers, `2 * 1500 - R`),
  description. Qualité / défaut peut aussi être réglé **par classement** (fenêtre de la
  catégorie, second bouton quand l'arène n'est pas sur « Général » ; `board_flaws.c`,
  `category_flaw(lib, board, cat)` : TOTAL et couleur des barres), par exemple
  « Agression auditive » en qualité dans le classement d'une playlist de titres
  désagréables exprès. Les stats réglées à la main (« Biais de récence ») suivent les catégories
  dans `lib->cats` (indices `MAX_CATEGORIES` et plus, places libres entre les deux,
  `stat_exists`) : leur nom est donné par `stat_name`, car `category_name(CAT_TOTAL)` vaut
  « TOTAL ». Le bouton de catégorie (`category_bar`) ouvre une liste par-dessus
  (`category_list`, état dans `app->catlist`, deuxième colonne au-delà de 16 lignes) :
  clic = choisir, case = total, survol = description, clic droit = fenêtre de la catégorie
  (`category_edit.c` : nom, description, qualité / défaut, « Fusionner… »,
  « Supprimer »), dernière ligne « Nouvelle catégorie ». « Fusionner… »
  (`category_fuse_view.c`, `category_fuse.c`) donne les battles de la catégorie à une
  autre : copiées (chaque ligne de `battles.log` / `battles_undone.log` suivie de sa
  copie, `db_category_copy`) ou déplacées (« Vider la source », renommage), source
  supprimée ou non (supprimer force vider), trois clics, Elo rejoués. La liste prend
  les clics avant l'écran (`category_overlay` en tête de la vue au clic, en fin au dessin)
  et ses touches par `catlist_event`, appelé en premier par les scènes.
- **Barres de stats** (`stat_panel.c`, bouton « Stats » de la page d'une musique ou d'un
  artiste) : rang en pourcentage (`elo_percent`) dans le classement de l'arène (celui
  choisi en battle et dans les classements), parmi les présents avec au moins une battle
  dans la catégorie ; rouge → jaune → vert, inversé pour un défaut ; « - » sans battle.
  Valeurs lues à l'ouverture de la fenêtre. Le classement est nommé au-dessus des barres
  (page d'une musique) et dans l'en-tête de la fenêtre, avec « < » « > » pour en changer
  (`board_picker`, `board_bar.c`) : c'est celui de l'arène, donc aussi de la battle et des
  classements ; la page relit ses valeurs quand il change (`edit_t.stat_board`).

## Données (`data/`, format TSV v2)

Les fichiers mp3 ne sont **jamais modifiés** ; tout ce qui est édité vit dans `data/`.
Rien n'est jamais supprimé : une musique retirée garde ses stats (`present = 0`). Seule
exception, demandée explicitement : « Supprimer le fichier » (titre retiré d'une playlist du
site), « Supprimer le fichier en trop » (doublon fusionné, aussi automatiquement si la
bascule est sur oui), « Effacer ce fichier » (son identique), « Exclure » et « Supprimer du
lecteur » (mode sélection, édition) déplacent le mp3 de `music/` dans la corbeille
`data/trash/` (`song_delete_files`, `trash_file` ; ligne « (corbeille) » dans `edits.log`),
où il est nommé « <date> <nom> » et effacé pour de bon après 30 jours (`trash_purge`, au
lancement) ; la musique garde ses stats et passe `present = 0`. Ajouté le 2026-12-07 après la
perte d'un fichier dont la vidéo n'était plus disponible.
Une seule appli à la fois sur un même `data/` (`instance_lock.c`, verrou `data/.lock`) :
deux instances écrasaient mutuellement leurs sauvegardes ; la seconde quitte tout de suite.
Seule exception à la conservation des stats : **« Oublier »** (liste « Exclus » du
téléchargement, demandé deux fois, `song_forget`) efface tout d'une musique exclue dont
le fichier n'est plus là : musique, empreintes, enveloppes, liens, playlists, ordres,
avis, départage, paires, suggestions, règles, images, ses lignes de `listens.log` et
`battles.log` (Elo rejoués). Seule la vidéo reste dans `excluded.tsv`. Impossible si
d'autres musiques y sont fusionnées. Son id n'est jamais redonné (`next_song` dans
`settings.tsv`).

| Fichier | Contenu |
|---|---|
| `songs.tsv` | une ligne par musique : id, merged_into, titre édité, tags ID3 d'origine, compteurs |
| `fingerprints.tsv` | empreinte audio d'un fichier → id de musique |
| `artists.tsv` / `song_artists.tsv` | artistes, et liens musique ↔ artiste avec rôle (main/feat/remix) |
| `listens.log` | une ligne par écoute : date, id, ms réellement écoutées, fin (complete/skip/quit) |
| `edits.log`, `merges.log` | historique des modifications et fusions/séparations |
| `battles.log` | une ligne par battle : date, type (song/artist), classement, catégorie, gagnant, perdant (ids bruts), Elo d'avant |
| `battles_undone.log` | battles annulées, retirées de `battles.log` (mêmes colonnes, ligne telle quelle) |
| `elo.tsv` | copie lisible des Elo calculés (jamais relue) |
| `playlists.tsv` / `playlist_songs.tsv` | playlists, et leurs musiques dans l'ordre (ids bruts) |
| `playlist_sorts.tsv` | tri choisi par playlist (0 = « Tous les titres ») : critère (par nom), asc/desc |
| `custom_orders.tsv` | ordre personnalisé de chaque playlist (ids bruts), à part de `playlist_songs.tsv` |
| `boards.tsv` / `board_rules.tsv` | classements personnalisés et leurs règles (include/exclude, all/playlist/artist/song) |
| `downloads.archive` | vidéos YouTube déjà dans `music/` pour yt-dlp (`youtube <id>`), réécrit avant chaque téléchargement (sécurité : les vidéos présentes sont déjà écartées après la liste) |
| `rejected.tsv` | vidéos refusées pour leur durée : id, durée (s), date, titre, refusée aussi dans la plage, archivée (« Vider la liste » ; colonnes absentes des anciens fichiers) |
| `playlist_sources.tsv` | adresse liée à une playlist : playlist, adresse, durée min/max (-1 = aucune), signaler les retirés |
| `loudness.tsv` | intensité intégrée d'un fichier (empreinte → LUFS, `-` si illisible), mesurée par ffmpeg, écrite avec les sauvegardes quand elle a changé |
| `envelopes.tsv` | enveloppe sonore d'un fichier (empreinte → octets en hexadécimal, vide si illisible), écrite en quittant l'écran des doublons |
| `not_duplicates.tsv` | paires marquées « Pas un doublon » (ids bruts) |
| `tie_orders.tsv` | ordre de départage des ex æquo par classement et type (ids bruts, position) |
| `likes.tsv` | avis : type, id brut, like/dislike (titres seulement pour l'instant) |
| `categories.tsv` | choix de l'auteur sur chaque stat (par nom, dans l'ordre d'affichage) : compté dans TOTAL, barre affichée, `quality` / `flaw`, description, `builtin` / `custom` (créée par l'auteur, dans l'ordre du fichier), nom d'origine d'une catégorie du tableau (`-` pour une de l'auteur) ; ces deux colonnes sont absentes des anciens fichiers ; une catégorie d'origine supprimée = ligne `removed` en fin ; absente = valeurs par défaut, barres affichées = celles du total |
| `board_flaws.tsv` | qualité / défaut d'une catégorie propre à un classement : id du classement, catégorie (par nom), `flaw` / `quality` ; seuls les classements qui diffèrent de la catégorie, ceux supprimés retirés à l'écriture |
| `manual_stats.tsv` | stats réglées à la main (« Biais de récence ») : id brut, nom de la stat, valeur de 0 à 100 |
| `song_notes.tsv` | où et quand une musique a été trouvée (id brut, deux textes libres) |
| `playlist_history.tsv` | périodes d'une musique dans une playlist : playlist, id brut, début (0 = inconnu), fin (0 = en cours, -1 = inconnue), origine du début (unknown/auto/import/hand), « depuis le début » (auto/yes/no) |
| `video_aliases.tsv` | vidéo gardée par une playlist du site → vidéo jouée à sa place (lue à la synchronisation, sert à l'import Takeout) |
| `album_tracks.tsv` | pistes des albums lues sur YouTube Music : ligne `album` (tag nettoyé, artiste principal (0 = compilation), id de la page `MPREb_…` ou `-` si introuvable, année ou 0, date de l'essai), puis une ligne `track` par piste dans l'ordre (mêmes clés, vidéo jouée ou `-`, titre) ; écrit avec les sauvegardes quand un album a été cherché |
| `album_links.tsv` | pistes d'album associées à la main : tag nettoyé, artiste principal (comme `album_tracks.tsv`), vidéo de la piste (`-` si aucune), cœur de son titre, id brut de la musique ; écrit à chaque changement |
| `excluded.tsv` | vidéos exclues, jamais retéléchargées : id, date, titre, archivée (absente des anciens fichiers) |
| `unavailable.tsv` | anciennes versions de titres republiés (seul « This video is not available », souvent Home, NCS…) : id, date, titre, ligne d'erreur de yt-dlp, archivée (« Vider la liste », absente des anciens fichiers) ; sautées aux téléchargements suivants, « Retenter » dans l'onglet « Indisponibles » ; les autres échecs sont retentés |
| `downloads.log` | bilan de chaque file : date, statut (added/present/excluded/refused/flagged/unavailable/failed/interrupted), titre, détail |
| `suggestions.tsv` | suggestions de titre cachées ou supprimées : id brut, règle (par nom, dont `artist_first` / `title_first` = suppositions « X - Y »), texte retiré, état |
| `artist_splits.tsv` | noms d'artistes écrits en liste (« A, B ») : nom, `split` ou `keep` (garder entier ; aussi quand un nom à virgule est enregistré dans l'édition) |
| `tournaments.tsv` | tournois : id, nom, type (song/artist), classement source (playlist = id négatif, -1000000 = VRS), catégorie des manches (`random` / `all` = Tout confondu), têtes de série (`elo` / `random` / `vrs` / `mixed`), catégorie du seeding (par nom), date, pool (noms séparés par `\|`, `-` = celles du total), modèle (id, 0 = aucun ; absent des anciennes lignes), dotation en $ (-1 ou absente = 1 000 $ par joueur), tier (0 aucun, 1 à 4 = S à C ; absent = aucun). Ancienne ligne (avec BO et 3e place) : une phase d'élimination directe avec tous les joueurs, réécrite au format actuel |
| `tournament_phases.tsv` | phases d'un tournoi dans l'ordre : tournoi, phase, copie de son format (nom, type single/double/groups/swiss, BO, BO de la finale, 3e place, reset, taille et nombre de groupes, qualifiés par groupe, victoires / défaites de la suisse, modulable, départages, puis bracket, noms des colonnes et `pairing` : suisse appariée par bilan, 1, absente = 0, puis `qualify` : joueurs qualifiés par une élimination, puissance de 2, aussi 3, 6, 12… en double élimination, absente ou 0 = jusqu'au vainqueur, puis `split` : joueurs au plus par partie, absente ou 0 = sans limite) |
| `tournament_phase_players.tsv` | joueurs d'une phase : tournoi, phase, tête de série dans la phase, id brut ; un joueur du tournoi dans aucune phase attend (qualifié d'office) |
| `tournament_formats.tsv` | formats de l'auteur (id, puis les colonnes du format, dont `bracket` et `columns` d'un bracket libre : voir phases 4.37, 4.38, 4.44, 4.47 et 4.64) ; une phase garde sa copie |
| `tournament_plans.tsv` / `tournament_plan_phases.tsv` | modèles de tournoi (id, nom) et leurs phases dans l'ordre (modèle, phase, entrants, puis les colonnes du format, puis `tier` (0 = celui du tournoi, absent des anciennes lignes), puis `split`, puis `placement` : `rank`, `group` ou la liste faite à la main `bloc:rang,…`, bloc -1 = entrant ; absente = `rank`) |
| `tournament_planned.tsv` | phases prévues par un tournoi (réglées à la création ou copiées de son modèle) : tournoi, phase, entrants, puis les colonnes du format, puis `tier` (0 = celui du tournoi, absent des anciennes lignes), puis `split`, puis `placement` (comme les modèles) ; absent = celles du modèle `plan` |
| `tournament_players.tsv` | joueurs d'un tournoi : tournoi, tête de série, id brut, moyen d'invitation (`invited` = choisi à la main, `vrs` = par le VRS ; absent des anciennes lignes = `invited`), région de son quota (id de classement, -1000001 = aucune ; absente des anciennes lignes) |
| `tournament_games.tsv` | manches votées : tournoi, date, tour, match (3e place = dernier tour, match 1), catégorie (par nom), gagnant, perdant (ids bruts), phase (absente = 0), simulée (1, absente = 0) ; le bracket n'est jamais enregistré, il est rejoué ; « Annuler le dernier vote » retire la dernière ligne ; jamais écrit dans `battles.log` |
| `settings.tsv` | paramètres (clé, valeur) : `help` = aide au survol, `dup_remove` = bascule « Supprimer le fichier en trop » des doublons, `shuffle` = lecture aléatoire, `repeat` = boucle (0 non, 1 file, 2 titre), `volume_db` (0 à 100, échelle en dB ; l'ancien `volume` linéaire est converti), `mute`, `ellipsis` = « … » sur les textes trop longs, `dark` = mode sombre, `next_song` / `next_artist` = premier id de musique / d'artiste jamais donné, `battle_match` = rencontres équilibrées en battle, `battle_random` = catégorie tirée à chaque battle, `links_ordered` = réparation unique de l'ordre des artistes faite, `periods_started` = suivi des playlists commencé, `action_key` = touche d'action (code `sfKeyCode`, Tab par défaut), `key_<action>` = touche de chaque raccourci (`shortcuts.c`), `sim_base` = probabilités de la simulation des tournois (0 catégories, 1 VRS, 2 les deux, 3 mixte), `sim_scope` = jusqu'où elle va (0 ce match, 1 une colonne, 2 la phase, 3 le tournoi), `vrs_mixed` = « Classement VRS » en mixte (invitations et têtes de série des tournois tirés du VRS par le score mixte), `mix_weight` = part du VRS dans le mixte (0 à 100), `vrs_reserve` = playlist de réserve du VRS (id, 0 = aucune), `arena_board` = classement de l'arène (battle, classements, stats), `bracket_grid` = matchs d'un bracket libre aimantés sur une grille, `bracket_lines` = ses lignes qui traversent une boîte tracées |
| `trash/` | fichiers retirés par l'appli, « <date> <nom> », effacés après 30 jours |
| `.lock` | verrou de l'instance en cours (vide) |
| `images/.covers_checked` | marque la réparation unique des images décalées (faite) |
| `images/songs/`, `images/artists/` | `<id>.jpg` (400 px) et `<id>_s.jpg` (120 px), carrés |

- **Identité** : id interne fixe + empreinte audio (FNV-1a des 256 premiers Ko après le tag
  ID3, plus la taille audio). Un fichier renommé ou re-tagué reste reconnu.
- **Fusion** : la source devient un alias (`merged_into`) ; rien n'est recopié, les stats
  sont additionnées à l'affichage (`song_total_listen`), donc « Séparer » annule exactement.
- **Stats par artiste** : calculées à partir des liens actuels, jamais stockées. Changer
  l'artiste d'une musique déplace tout son historique. Détail (`artist_stats`) : somme des
  durées des musiques présentes où il apparaît (le temps d'écoute, `listen_ms`, reste sur la
  carte de battle et dans l'édition), dont original / auteur d'un titre remixé par un autre /
  remixeur / featuring. Affiché par la page artiste (clic sur un artiste dans l'édition).
- **Elo** : `battles.log` est la source de vérité, rejoué au chargement et après chaque
  fusion/séparation avec les ids résolus. Une fusion regroupe donc les Elo et « Séparer »
  les restaure exactement ; une battle entre deux musiques fusionnées depuis est ignorée,
  comme une catégorie retirée du tableau ou un classement supprimé (la ligne reste dans le
  log, l'id d'un classement supprimé n'est jamais redonné). Catégories enregistrées par
  leur nom. Le premier `battles.log` (sans type ni classement) a été archivé en
  `battles.log.v1.bak` : reset de tous les Elo le 2026-11-20.
- **Classements** : chacun a ses propres Elo. Le « Général » (id 0) contient toutes les
  musiques présentes, n'est ni enregistré ni modifiable. Une musique est dans un classement
  si une règle l'inclut et aucune ne l'exclut (règle artiste = tous rôles). Les artistes
  d'un classement sont ceux liés à ses musiques. Vue « Moy. des titres » (écran
  Classements seulement, `app->ranking_mean`, `ranking_mean()`) : chaque artiste prend la
  moyenne des scores de ses titres votés dans le classement et la catégorie de l'arène
  (tous rôles, un titre compté une fois ; battles et victoires = leurs sommes ; aucun titre
  voté = 1500, « Non classé » ; colonne « Titres » : votés / total, `rank_t.voted` /
  `songs`) ; ni historique ni reset dans cette vue. Moyenne pondérée, pour qu'un seul
  bon titre ne suffise pas : chaque titre est rapproché de la moyenne `m` des titres votés
  de la poule tant qu'il a peu de battles (`MEAN_PRIOR_BATTLES` = 10 battles fictives à
  `m`, × nombre de catégories du total sur TOTAL), puis l'artiste part de
  `MEAN_PRIOR_SONGS` = 3 titres fictifs à `m` (`elo.h`). Le % de victoires n'entre pas
  dans le poids (déjà dans l'Elo).
- **Playlists** : ids bruts résolus à l'usage ; « Tous les titres » = musiques présentes.
  Le lecteur joue dans la file de la playlist choisie (`player_queue`), dans l'ordre affiché
  (ou au hasard, le titre en cours en tête, ordre gardé quand la file est reconstruite ;
  boucle de la file ou du titre, boutons de la barre de lecture) :
  liste et file passent toutes deux par `playlist_sorted_view` (tri fusion stable écrit à la
  main, valeurs inconnues toujours en fin). Critères : ajout à la playlist (= ordre de
  `playlist_songs.tsv`, les ajouts se font en fin ; « Ordre playlist »), date d'ajout
  (`date_added`, passage en cours), personnalisé (glisser-déposer), titre, artiste, durée, écoute, ajout au logiciel (`first_seen`), parution (tag année). Défaut :
  ordre de la playlist, titre pour « Tous les titres ». Durée mesurée une fois par CSFML
  pour chaque musique qui n'en a pas (`durations.c`, -1 si illisible), puis sauvegardée. Supprimer une
  playlist retire les règles de classement qui l'utilisent.
- **Images** : la pochette ID3 est extraite une fois au chargement si l'image n'existe pas ;
  remplaçable depuis l'édition (chemin collé) ou reprise du mp3. Image d'une fusion = celle
  de la musique résolue.
- Écriture dans `<fichier>.tmp` puis `rename()` (pas de corruption en cas de crash).
- Sauvegarde : au lancement, toutes les 30 s, à chaque changement de musique, à la fermeture
  (y compris Ctrl+C).
- L'ancien format v1 est converti automatiquement (originaux gardés en `*.v1.bak`).

## Plan de développement

### Phase 4.73 — Enchaînement sans blanc (faite)
- Entre deux titres d'un album qui s'enchaînent (« Excursions » de C418), environ 70 ms
  de blanc : fin vue au tick suivant, `db_save_all`, ouverture du fichier puis premiers
  tampons décodés. Les fichiers n'ont pas de silence (SFML retire délai et remplissage
  de l'encodeur : 347,5 s comme ffprobe). Le titre suivant connu sans tirage
  (`player_next_index`) est ouvert `NEXT_OPEN_MS` avant la fin et amorcé (joué muet,
  mis en pause à 0 : `sfMusic_play` le lance ensuite en quelques µs) ; dans les
  `NEXT_JUNCTION_MS` derniers, la boucle attend le cycle suivant de la carte son
  (`getPlayingOffset` n'avance que toutes les ~10,7 ms), puis la fin exacte, et le
  lance ; l'ancien finit ses dernières millisecondes (`player_t.ending`), écoute
  enregistrée après. Mesuré : il reste 2,7 ms à l'ancien quand le suivant part. Un
  vrai flux enchaîné (`sfSoundStream`) aurait demandé de décoder chaque titre en entier
  (CSFML n'a pas `sfInputSoundFile`) : 90 Mo pour 8 min.

### Phase 4.72 — Place gardée, titres hors de la page d'un album (`Features_and_bugs.md` du 2026-12-18, suite, faite)
Un commit par point :
- **Place gardée** au retour d'une page (clic droit) : grille des albums et album ouvert
  (`app->album_keep`, aussi la grille au retour d'un album), file d'« En écoute »
  (`app->now_scroll`, sinon ouverte sur le titre en cours).
- **Titres hors de la page** : un titre au tag de l'album mais absent de sa page YouTube
  Music (« For Me (VIP) » dans « Where U Are ») n'en fait plus partie (`reorder`,
  `album_order.c`) ; tous restent si aucune piste n'est trouvée. Il peut être associé à
  une piste par le crayon.

### Phase 4.71 — Réuploads, pistes d'album à la main (`Features_and_bugs.md` du 2026-12-18, faite)
Un commit par point :
- **Bug** : à la synchro, une version jouée par YouTube Music (piste officielle) n'était
  jamais téléchargée si la bibliothèque avait un réupload d'une autre chaîne (« Floating
  Trees » de NycrypticProject) : `keep_old` (`swap_parse.c`) ne garde plus l'ancien id
  que pour une version auto-générée déjà là. L'ancien réupload passe ensuite dans
  « Retirés » et dans les Doublons.
- **Albums** : crayon au survol d'une piste (manquante ou trouvée) = fenêtre de choix
  (`album_pick.c` : titres présents, ceux au même titre en tête, recherche ; clic =
  associer, « Automatique » = retirer). Le titre choisi prend la piste avant les
  rattachements automatiques (`album_by_hand`, appelé par `album_order`), même sans le
  tag de l'album (titre seulement en vidéo : « Beton »).

### Phase 4.70 — Basses perdues au casque (faite)
- OpenAL Soft passe seul en HRTF quand la sortie est un casque (PipeWire : `headset`) :
  les deux canaux deviennent deux haut-parleurs virtuels filtrés par un modèle de tête,
  graves amincis par rapport à YouTube Music. `assets/alsoft.conf` (`stereo-encoding =
  basic`, `hrtf = false`), donné par `setenv("ALSOFT_CONF", …, 0)` avant toute ressource
  audio (un `ALSOFT_CONF` de l'utilisateur garde la priorité). Vérifié par les journaux
  d'OpenAL (`ALSOFT_LOGLEVEL=3`) : « Stereo rendering » au lieu de « Full HRTF ».

### Phase 4.69 — Dotation, phases sans limite (`Features_and_bugs.md` du 2026-12-17, faite)
Un commit par point :
- **Dotation** (`tournament_prize_pool`) à droite de chaque ligne de la liste des tournois
  et sur la ligne des en-têtes de l'onglet Classement (« Dotation : 256 000 $ »).
- **Phases** d'un modèle ou d'un tournoi en création (`tournament_plan_edit.c`) : plus de
  limite de 7 (64 au plus, `PLAN_MAX`), lignes dans une liste qui défile
  (`tourscene_t.plan_rows`) ; « - N + » au-dessus (N tapable : copies de la dernière
  ajoutées, ou les dernières retirées), corbeille sur chaque ligne (`plan_phase_remove`).
  Glisser « Phase N » sur une autre ligne la déplace (`tournament_plan_drag.c`, choix de
  l'auteur ; trait jaune, défilement près des bords, Échap annule ; `plan_phase_move`) :
  entrants et tier suivent leur phase, une liste de têtes de série « À la main » dont la
  phase d'avant change repasse à « Classement ». Le déplacement est fait au dessin
  suivant, par l'éditeur, pour que la création voie ses phases changer comme sur un clic.

### Phase 4.68 — Ordre des pistes des albums (faite)
Plan : demande de l'auteur du 2026-12-17 (récupérer l'ordre comme celui d'une playlist).
- **Récupération** (`album_fetch.c`, toute seule, en tâche de fond comme `loudness.c` : un
  `curl` à la fois, suivi à chaque tick, jamais pendant un téléchargement, 2 s entre deux
  albums) : `youtubei/v1/next` sur la vidéo d'un titre de l'album (une auto-générée
  d'abord) donne l'id de la page de l'album (`MPREb_…`), puis `youtubei/v1/browse` sur
  cette page donne l'année (en-tête « Album • 2005 ») et les pistes dans l'ordre (titre,
  `videoId` de `playlistItemData`), réponse écrite dans `data/ytm_album.json` puis
  effacée. Gardé dans `album_tracks.tsv` (jamais redemandé) ; échec réseau : rien
  d'écrit, nouvel essai 5 min après ; album sans page : `-`, retenté après 30 jours.
- **Rattachement** (`album_order.c`, dans `albums_build`) : un titre est la piste dont
  la vidéo est celle d'un de ses fichiers (ou jouée à sa place, `video_aliases.tsv`),
  sinon dont le titre a le même cœur (`dup_core`) : la vidéo d'un album diffère souvent
  de celle téléchargée. `list.songs` suit les pistes ; le lecteur joue donc l'album
  dans l'ordre. Les titres absents de la page ne font plus partie de l'album (4.72),
  sauf si aucune piste n'est trouvée.
- **Écran** : pistes manquantes en gris à leur place (ni pochette ni clic), « 2005 ·
  2 / 15 titres · 8 min », « 2 / 15 titres » aussi sur la grille.
  Mesuré sur la bibliothèque : 33 albums sur 34 trouvés en 100 s (« The Losers Club »
  n'a pas de page).

### Phase 4.67 — Fermeture pendant un téléchargement, albums (`Features_and_bugs.md` du 2026-12-17, faite)
Un commit par point :
- **Fermeture** : un téléchargement en cours (`download.queue` non vide) demande aussi
  « Annuler / Continuer » (`app_quit`).
- **Albums** (`src/library/albums/`, calculés, jamais enregistrés) : tag album d'origine
  (`song_t.album`, écrit par yt-dlp pour les versions de YouTube Music), sinon celui
  d'une musique fusionnée dedans. Par tag nettoyé (`dup_clean`) : les titres qui
  partagent un artiste principal sont groupés ; un groupe de 2 titres ou plus est un
  album, sauf si chaque titre (sans parenthèses, `dup_core`) est le nom de l'album (un
  single et ses versions : « All I Need » + « Extended Mix ») ; les titres restés seuls
  au titre différent, à 2 ou plus, forment une compilation (« Artistes variés »). Mesuré
  sur la bibliothèque : 34 albums, 0,9 ms. Les homonymes (« Voodoo » de Lil Texas et de
  Martin Garrix) restent des singles. `album_t.list` est une playlist (id à partir de
  `ALBUM_FIRST`, gardé tant que l'album est retrouvé) : le lecteur la joue
  (`playlist_or_album`) ; son tri n'est pas écrit dans `playlist_sorts.tsv`. Les tags
  n'ont ni numéro de piste ni année de sortie (seulement la date de mise en ligne) :
  ordre et année viennent de YouTube Music (phase 4.68).

### Phase 4.66 — Tri sur plusieurs colonnes, Ctrl+F (faite)
Plan : `docs/plans/phase_4.66_tri_multiple_recherche.md` (`Features_and_bugs.md` du
2026-12-17), un commit par point :
- **Stats du VRS** : clic sur une colonne = tri par elle seule (encore : l'autre sens),
  Maj + clic = colonne ajoutée pour départager celles d'avant (encore : son sens), jusqu'à 6
  (`rec_opt_t.keys` / `asc` / `nb_keys`, `vrs_rec_t.keys`) ; rang de chaque colonne écrit
  à côté de sa flèche dès qu'il y en a deux.
- **Ctrl+F** dans les phases, Participants, Classement et « Classement VRS » (voir
  « Recherche »).

### Phase 4.65 — Statistiques du VRS (faite)
Plan : `docs/plans/phase_4.65_stats_vrs.md`. Vue « Stats » de « Classement VRS », calculée,
jamais enregistrée :
- **Calcul** (`vrs_records.c`) : tous les tournois finis lus une fois à l'ouverture avec le VRS
  d'après chacun (`vrs_hist_t` ; 75 tournois : environ 220 ms, puis 2 ms par filtre). Un
  tournoi gagné = 1er seul (une dernière phase en groupes ou en suisse peut finir sans
  vainqueur unique). Gains comptés au jour de fin du tournoi, matchs à leur propre date. Temps
  dans le top N : du VRS d'après un tournoi jusqu'au suivant (jusqu'à maintenant pour le
  dernier) ; il ne suit que la période, pas le choix des tournois ni des adversaires.
- **Colonnes** triées par un clic : gains, tournois gagnés / joués, matchs, % de victoires, temps
  dans le top N et tournois après lesquels on y était.
- **Filtres** (`rec_opt_t`, `app->rec_opt`, gardés jusqu'à la fermeture) : période, tournois (un
  tier ou cochés), joueurs (top actuel ou cochés, plus la région), adversaires (top du VRS juste
  avant le tournoi du match, ou cochés). Les adversaires ne comptent que pour les matchs.
- **Face-à-face** : clic sur un joueur = son bilan contre chaque adversaire, mêmes filtres (Échap
  revient) ; clic droit = sa page.

### Phase 4.64 — Simulation, création retenue, X élimination (faite)
Plan : `docs/plans/phase_4.64_simulation_creation_x_elim.md` :
- **Simulation** : « Jusqu'à » et « Fin de la phase » laissent le curseur et la vue en place
  (`tour_sim_stop`).
- **Création** (`tournament_draft.c`) : quittée sans lancer, elle est gardée telle quelle
  (`app->tour_draft`, joueurs et ordre compris) jusqu'au lancement ou à la fermeture ; sinon une
  nouvelle création reprend les réglages du dernier tournoi. Flèche à côté du titre = tout
  réinitialiser (deux clics).
- **X élimination** (bracket libre) : `bmatch_t.lower` = numéro du bracket du bas (0 = haut, 8 au
  plus, `LOWER_MAX`), chacun sa zone, ses noms de colonnes et sa partie à simuler (« Bas 2 »).
  Fichier : `b` inchangé pour le premier, puis `b2`, `b3`… ; noms des colonnes : haut, puis bas
  1, bas 2… « Partir de… » : « < X > élimination » (2 à 9, `custom_multi.c` ; X = 2 =
  l'ancienne double élimination). Le perdant du bracket k tombe dans le k + 1 ; les vainqueurs
  remontent par des finales, jouées en un match (deux avec « Reset ») : seuls les finalistes
  peuvent sortir avant X défaites. Bouton « Bracket » = une zone vide de plus, « Tour du bas N » =
  son tour suivant. Banc d'essai : 384 tournois au hasard (X de 2 à 9, jusqu'à 64 joueurs),
  tournois existants identiques.

### Phase 4.63 — Lecteur et clavier (`Features_and_bugs.md` du 2026-12-16, faite)
Un commit par point :
- **Titre précédent** : au-delà de 3 s (`PREV_RESTART_MS`) ou sur le premier titre, retour au début
  du titre ; avant, titre d'avant (comme YouTube Music).
- **Fin de file** : en aléatoire, boucle désactivée, un nouvel ordre est tiré (`queue_draw_again`,
  jamais le même titre deux fois de suite) et la lecture continue ; dans l'ordre, elle s'arrête.
  « Écouter » de la page d'une musique (`player_t.single`) : arrêt à sa fin, sauf boucle active.
- **Icône boucle** : estompée = non, pleine = file, pleine avec « 1 » au centre = titre.
- **Barre du bas** de la bibliothèque : clic hors des commandes = « En écoute », clic droit = page
  de la musique (aussi dans « En écoute », titre en cours et file).
- **Page Haut / Bas, Début / Fin** : un cran de molette spécial (`app->page_key`, keys.c,
  `scroll_page`), donc toutes les listes ; Début / Fin restent au curseur d'un champ actif.
- **Fermeture** : `app_quit` (`src/core/quit_ask.c`), seul moyen de fermer depuis l'interface :
  demande « Annuler / Continuer » si une musique joue. Ctrl+C ferme directement.

### Phase 4.62 — Bugs (`Features_and_bugs.md` du 2026-12-16, faite)
- Barre de volume à droite des avis ; ligne des qualifiés d'une suisse dès le début
  (`one_outgoing`).
- **Stats des participants vides** : un tournoi du VRS lisait le « Général », qui n'a presque pas
  de battles par catégorie. Elles sont lues dans le classement de l'arène, choisi au-dessus de la
  liste (`board_picker`) et gardé dans `settings.tsv` (`arena_board`). La simulation aussi pour un
  tournoi du VRS (`tour_elo_board`, `sim_t.board`) ; qualité / défaut au vote inchangés.
- **Retour d'une page** (`tournament_keep.c`, `app->tour_keep`) : page, phase, défilement, cartes
  dépliées, ou écran « Classement VRS », retrouvés.

### Phase 4.61 — Réserve du VRS (faite)
- Le VRS ne connaît que les joueurs des 12 derniers tournois finis : un titre de la Playlist du
  Gueux qui n'y a pas joué en sortait, et les tournois tirés du VRS ne pouvaient plus
  l'inviter. « Réserve : playlist » (écran Classement VRS, vue du jour, `vrs_reserve` dans
  `settings.tsv`) : ses membres absents du VRS du jour y entrent à 400 points (`VRS_LOW`,
  départ d'un joueur sans résultat ; `vrs_reserve.c`, appelé par `vrs_build`), places
  recalculées (`vrs_sort_places`). Ni l'historique ni le peak ; rien tant qu'aucun tournoi
  du type n'est fini. Un joueur tombé sous 400 en jouant reste derrière eux.

### Phase 4.60 — Tirage par le tier refait à la création (faite)
- Un ajustement des phases prévues (entrants, modèle, « - N + », source) coche les N premiers
  tant que rien n'a été tiré ni coché à la main (`tour_plan_checks`), à l'encontre du tier.
  Noté dans `tourscene_t.first_n` ; si « Selon le tier » n'a pas été cliqué depuis,
  « Créer le tournoi » tire d'abord les joueurs par le tier (`tier_redraw`,
  `tournament_players.c` ; pas avec des régions cochées, leurs quotas viennent du VRS).

### Phase 4.59 — Format d'une phase prévue choisi dans ses réglages (faite)
- Les réglages d'une phase prévue (création, modèles) ne disaient que « Bracket libre » pour
  tous les brackets de l'auteur, et il fallait les fermer pour en changer. Leur titre est
  devenu « Phase N < format > » : nom du format (`format_label`), « < > » comme sur la
  ligne de la phase, clic = liste de tous les formats (`format_pick`,
  `tournament_plan_edit.c`).

### Phase 4.58 — `Features_and_bugs.md` du 2026-12-10 (neuvième liste, faite)
Plan : `docs/plans/phase_4.58_suisse_esperluette.md`, un commit par point :
- **Bug** : à la création d'un tournoi avec des phases prévues, les tirés « Selon le tier »
  passaient tous en haut de la liste : `tour_cands_by_entry` ne réordonne plus que les cases
  des tirés (ceux d'une phase plus tardive devant), les autres ne bougent pas.
- **Peak** : « Meilleure place VRS » / « Atteinte après » (c'est la place au VRS par points
  après un tournoi, pas la place finale du tournoi ; calcul vérifié).
- Miniature de chaque joueur dans les tableaux des groupes et de la ronde suisse.
- Rondes d'une suisse centrées sur la hauteur de la phase (forme « <> », `center_rounds`,
  `stage_swiss.c`).
- **« A & B »** : un nom sans virgule est coupé à ses « & » quand chaque partie est déjà un
  artiste (« Gost & Perturbator »), sinon il attend dans « À vérifier » (duos : « Chase &
  Status ») ; « Séparer » / « Garder entier » aussi sur la ligne de l'artiste dans la page
  d'une musique. Un nouveau nom à « & » tapé dans l'édition est gardé entier.

### Phase 4.57 — Peak du VRS sans attente (faite)
Plan : `docs/plans/phase_4.57_peak_rapide.md`. Chaque entrée dans « Peak » figeait l'écran
300 ms : le VRS de chaque jour relisait tous les tournois depuis zéro.
- Chaque tournoi est rejoué une seule fois (`vrs_tours.c` : `vrs_tour_t` garde ses récompenses
  et ses matchs), puis `vrs_from_tours` bâtit un VRS (`vrs_build_span`) ou celui de chaque
  jour (`vrs_peak`) : 41 ms avec 18 tournois, mêmes valeurs. Toujours recalculé à l'entrée,
  rien n'est gardé.
- Changer de région refiltre seulement les lignes (4 ms), sauf en « Mixte » (Elo de la région).

### Phase 4.56 — `Features_and_bugs.md` du 2026-12-10 (huitième liste, faite)
Un commit par bug :
- **Page d'une musique** : la pochette couvrait l'icône du volume ; boutons du haut et barre
  remontés, tag et fichier sur deux lignes coupées avant la barre.
- **Battle** : au retour d'une page, les deux musiques étaient « 1er » : la poule gardait les
  scores d'une catégorie tirée entre-temps (`battle_reload`) ; `battle_restore` la recalcule.
- **« Matchs » d'un bracket libre** ne valait que pour les matchs ajoutés ensuite : il change
  maintenant tous ses matchs, sauf ceux réglés autrement (une finale en BO5) ; valeur
  affichée = celle de la plupart (`custom_bo`, `custom_set_bo`).
- **Bouton gauche tenu** (`app->left_down`, loop.c) : suivi par les événements, plus demandé
  au système (`sfMouse_isButtonPressed`, à ne plus utiliser). Le système pouvait annoncer le
  relâchement avant son événement, qui comptait alors comme un clic : la zone de l'éditeur
  de bracket était défaite. Vaut pour tous les glisser (barres, listes, volume).
- **Éditeur de bracket** : l'aperçu va jusqu'en bas quand aucun match n'est choisi
  (`tour_bedit_bottom`), une zone peut y commencer, même avec Maj ; un match choisi que son
  panneau cacherait est ramené en vue (`tour_bedit_follow`).

### Phase 4.55 — Remplir les départs d'un bracket libre (faite)
Plan : `docs/plans/phase_4.55_departs_bracket.md` (l'auteur bloquait sur les playoffs des
RLCS Worlds 2026 : matchs reliés, mais aucun moyen visible d'y mettre les équipes) :
- **« À placer »** (`tournament_bracket_starts.c`, ligne « Joué » du panneau) : un bouton par
  tête de série qu'aucun côté ne prend (« A1 », ou son numéro) ; un clic la met dans le côté
  choisi, sinon le premier vide, puis le côté vide suivant attend. Ceux qui ne tiennent pas
  arrivent à mesure. Têtes de série proposées : celles prises + les côtés vides
  (`tour_bedit_seeds`), plus une seule à la fois.
- **Placement** « Classement / Par groupe » aussi dans l'éditeur, rien de choisi
  (`bedit_t.plan`, `plan_phase`) ; un bracket sans aucun départ, après des groupes, passe de
  « Classement » à « Par groupe » à l'ouverture.
- **Bug** : un bracket incomplet rouvert perdait ses noms « A1 » (pris pour un petit bracket
  joué plusieurs fois) ; seul un bracket complet peut l'être (`tour_bedit_origins`).

### Phase 4.54 — Placement selon les résultats de la phase d'avant (faite)
Plan : `docs/plans/phase_4.54_placement_resultats.md`, trois commits :
- **Placement** d'une phase prévue (à partir de la 2e, `plan_phase_t.placement`, sous ses
  réglages) : ce qui donne ses têtes de série. « Classement » (par défaut, comme avant),
  « Par groupe » (entrants, puis A1 B1 C1 A2 B2…), « À la main » (liste « 1 ← A1 », un
  résultat choisi échange les deux lignes, premier match écrit à droite :
  `tournament_placement.c`). Un résultat (`origin_t`) = bloc de la phase d'avant (groupe, ou
  partie d'une phase découpée) et rang dans ce bloc ; « 3e » d'une phase d'un seul bloc,
  « Entrant 1 ». Moteur commun `placement.c` : résultats réels (`placement_real`) ou
  attendus d'après le format (`placement_expected`). À la main, un résultat qui n'existe
  pas est sauté, un résultat non prévu va à la fin. Les moteurs des formats ne changent
  pas : une phase lancée garde ses joueurs dans l'ordre. Origines écrites dans l'aperçu
  d'une phase prévue et dans l'éditeur de bracket libre ouvert depuis elle (« A2 » au lieu
  de « Tête de série 5 ») ; ajout d'une phase : ordre « Classement » / « Par groupe ».
- **Perdants qualifiés** : double élimination à 3, 6, 12… qualifiés (`double_both` :
  vainqueurs et perdants du dernier tour du haut, puis vainqueurs du bas, arrêté au tour
  2u − 2) ; bracket libre : « Qualifié : oui » sur un perdant sans suite (`bmatch_t.pass`,
  10e champ d'un match : `q` ou `-`, absent = non), règle unique `custom_qualifies` ; deux
  boîtes « Qualifiés » pour un même match (`tmatch_t.out_both`).
- **« Partir de… » double élimination** (`custom_hybrid.c`) : joueurs qui commencent en bas
  (moitié de ceux du haut, doublée par « + ») et fin en « Demi-finales croisées ».
- Non fait : croisement automatique des groupes, avance au départ d'une suisse, éliminés
  envoyés dans un second tableau. Une ronde suisse à 64 qualifie parfois 33 joueurs au lieu
  des 32 annoncés (déjà avant).

### Phase 4.53 — `Features_and_bugs.md` du 2026-12-10 (septième liste, faite)
Plan : `docs/plans/phase_4.53_boites_qualifies.md` :
- **Fait** : à droite de chaque match d'un bracket qui envoie à la phase suivante, son
  vainqueur seul dans une boîte (« - » avant), colonne « Qualifiés », comme Liquipedia.
  Moteur `stage_qualified.c` (fin de `stage_play`) : `tmatch_t.out_col` (colonne de la boîte,
  0 = aucune), `stage_t.view_cols` (colonnes affichées ; `cols` = celles des matchs, seules
  vues par la simulation et le clavier), `stage_t.follows` (une phase suit). Éliminations
  avec qualifiés, bracket libre (vainqueurs sans suite qualifiés, première colonne libre à
  cette hauteur) ; un vainqueur unique seulement si une phase suit. Dessin :
  `tournament_qualified.c`. Un perdant peut aussi se qualifier depuis la 4.54.
  Banc d'essai : 2 112 phases au hasard, boîtes = qualifiés du classement.

### Phase 4.52 — `Features_and_bugs.md` du 2026-12-10 (sixième liste, faite)
Plan : `docs/plans/phase_4.52_peak_images_place_vrs.md`, un commit par point :
- **Fait** : place au VRS de chaque candidat (« VRS 12 », « VRS - » si non classé) à droite de
  sa tête de série, à la création d'un tournoi et à l'ajout d'une phase, quelle que soit la
  source des joueurs (`tour_cands_places`, `tour_cand_t.place`) ; rien tant qu'aucun tournoi
  de ce type n'est fini.
- **Fait** : peak « Combiné » (par défaut), « Points » (l'ancien), « Avance »
  (`vrs_peak.c`, `peak_by_t`) : avance = points − moyenne des 5 meilleurs autres
  (`VRS_RIVALS`) du VRS entier après un tournoi, combiné = points + avance du même jour ;
  chaque joueur garde le jour de son record. Cause : après le premier tournoi, huit titres
  étaient déjà à 1 985 points ou plus, au coude-à-coude. L'écart avec les seules places
  voisines a été mesuré et écarté (il récompense un trou au milieu du tableau), et le
  premier tournoi reste compté (le retirer ne change pas le premier).
- **Fait** : image de chaque joueur (26 px, ronde pour un artiste) entre sa tête de série et
  son nom dans les boîtes de matchs, tous types de phase (`side`, `tournament_bracket.c`),
  et dans la fenêtre des manches. Boîte resserrée pour que 7 colonnes (ronde suisse à 16)
  tiennent toujours à l'écran ; un peu plus large à partir de 100 joueurs (têtes de série
  à trois chiffres).

### Phase 4.51 — `Features_and_bugs.md` du 2026-12-10 (cinquième liste, faite)
Plan : `docs/plans/phase_4.51_phases_clavier_taille.md`, un commit par point :
- **Fait** : toutes les phases prévues sont en onglets dès le début, en gris tant qu'elles ne
  sont pas lancées (noms raccourcis en « Phase 3 » s'ils ne tiennent pas) ; un clic montre
  leur aperçu vide (`tournament_preview.c` : joueurs inconnus, nombre tiré de la phase
  d'avant). Une phase finie reste affichée : « Continuer » ou Entrée lance la suivante
  (`tour_phase_follow`, remplace l'enchaînement seul de la 4.47), le mode clavier est
  retrouvé ; crayon après les onglets = modifier la phase suivante. « Retirer cette
  phase » n'annule plus le vote d'avant. Un tournoi à qui il reste une phase prévue n'est
  pas fini (`tournament_planned_left`) : ni vainqueur, ni places finales, ni VRS.
- **Fait** (bug vu en testant) : changer le type d'un format lui donne les départages de ce
  type (`set_type`). Une élimination n'en a aucun : changée en groupes, elle les classait par
  tête de série, sans compter les victoires. « ESL Goldrush Challenger », joué avant, garde
  son résultat.
- **Fait** : fenêtre au clavier (`src/ui/widget_focus.c`) : pendant son dessin (entre
  `focus_begin` et `focus_end`), les boutons notent leur place ; les flèches déplacent un
  cadre blanc, Début / Fin = premier / dernier bouton, Entrée = le clic de la souris
  (`focus_click`). Branché sur « Simuler » (ouverte sur « Lancer », donc S puis Entrée
  lance) et sur les manches d'un match. Listes de valeurs (`widget_pick.c`, toute l'appli) :
  ↑ / ↓, Début / Fin, Entrée.
- **Fait** : taille maximale d'une ronde suisse ou d'une élimination (`format_t.split`,
  « Taille max » à droite du type, 0 = sans limite) : au-delà, la phase est coupée en
  N / taille parties jouées côte à côte (`stage_split.c`), joueurs répartis en serpentin
  comme les groupes, mêmes réglages pour toutes. Un bracket libre est joué plusieurs fois
  quand il a moins de places que de joueurs (avant : refusé). Chaque partie est construite
  par le moteur de son type (`stage_t.parts`) puis copiée dans la phase (`tmatch_t.part`,
  tours à la suite) : les manches gardent leurs colonnes. Classement une fois tout joué :
  qualifiés, puis place dans la partie, partagée entre parties (1-2). Une dernière phase
  coupée n'a pas de vainqueur unique. Simulation : « Partie » = une partie entière. Banc
  d'essai : 3 à 310 joueurs, 1 320 phases jouées au hasard, tournois existants identiques.

### Phase 4.50 — `Features_and_bugs.md` du 2026-12-10 (quatrième liste)
Plan : `docs/plans/phase_4.50_tirage_garde.md` :
- **Fait** : à la création d'un tournoi, les joueurs tirés « Selon le tier » ne sont plus
  remplacés par les N premiers quand les phases, N ou le modèle changent. L'écran retient
  comment ils ont été choisis (`tourscene_t.picked`) : par défaut (comme avant), tirés (la
  chance de chacun est gardée, `tour_cand_t.luck`, et le même tirage est ajusté :
  `tour_tier_fit`, `tournament_draw.c` ; mêmes réglages = mêmes joueurs, il suit aussi le
  tier ; un nouveau clic retire), ou à la main (jamais touchés par les phases ni le modèle ;
  « - N + » ajoute le meilleur non coché ou retire la dernière tête de série). Changer les
  têtes de série ne change que l'ordre (`tour_candidates_again`).
- **Fait** : Échap et la flèche de la création ferment d'abord la colonne ouverte à droite
  (phases, régions, pool), `tour_create_back`.

### Phase 4.49 — `Features_and_bugs.md` du 2026-12-10 (troisième liste)
Plan : `docs/plans/phase_4.49_bo_3e_place_noms_phases.md`, un commit par bug :
- **Fait** : le match pour la 3e place se joue dans le BO des matchs (`bo`), plus dans celui
  de la finale. Une 3e place d'avant qui a plus de victoires que ce BO n'en permet garde
  celui de la finale, donc son résultat (`third_games`, `stage_single.c`).
- **Fait** : le nom affiché d'une phase suit son type et ses réglages (`format_label.c`) :
  le nom d'un format de l'auteur est gardé tant que le type est le même, sinon il est tiré
  des réglages (« Élimination directe + 3e place », « Groupes de 12, 4 qualifiés »).
  Calculé à l'affichage, `data/` n'est pas réécrit. Une phase dont le type a changé ne
  vient plus d'un format de la liste (`format_origin`) : plus encadré à l'ajout d'une
  phase, et « Sauvegarder le format » demande un nouveau nom au lieu de l'écraser.

### Phase 4.48 — `Features_and_bugs.md` du 2026-12-10 (deuxième liste)
Plan : `docs/plans/phase_4.48_simulation_raccourci.md`, un commit par point :
- **Fait** : la fenêtre « Simuler » garde ses réglages : « Jusqu'où » dans `settings.tsv`
  (`sim_scope`, « Ce match » compris), colonne et partie jusqu'à la fermeture pour la même
  phase du même tournoi (`app->sim_keep`). Colonne déjà jouée : celle du prochain match ;
  partie sans match à jouer : la suivante qui en a un (`stage_part_follow` : Groupe A →
  Groupe B, Haut → Bas), sinon « Tout ». Le match choisi au clavier reste celui de « Ce
  match » (la fenêtre ne réaffiche plus la phase si elle l'est déjà).
- **Fait** : raccourci « Tournois : simuler » (`SC_SIMULATE`, S par défaut, réglable, écrit
  dans le bouton) : sur la page d'un tournoi, S ouvre ou ferme la fenêtre, Entrée lance
  (`tour_sim_key`). S reste « Lecture aléatoire » partout ailleurs, match compris : cette
  touche seule peut être partagée avec un raccourci du lecteur (`shortcut_taken`), et le
  lecteur l'ignore sur la page d'un tournoi (`shortcut_run`).

### Phase 4.47 — `Features_and_bugs.md` du 2026-12-10 (faite)
Plan : `docs/plans/phase_4.47_phases_auto_lower_bracket.md`, un commit par point :
- **Fait** : un seul nombre de participants à la création d'un tournoi (`tour_count`,
  `tour_count_row`) : « - N + » à côté du VRS et au-dessus de la liste montrent et changent
  le même ; avec des phases prévues, c'est leur total, la phase 1 prend la différence, et
  changer des entrants réinvite les joueurs du VRS. Un nombre tapé remplace bien l'ancien :
  le champ « Nom » reprenait le curseur (`widget_field`), « 40 » donnait « 1640 ».
- **Fait** (remplacé en 4.51) : les phases prévues s'enchaînent seules (`tour_phase_follow`) : le dernier vote
  d'une phase, ou la fin d'une simulation, lance et affiche la suivante (mode clavier
  gardé) ; si elle ne peut pas l'être, son écran s'ouvre prérempli avec la raison. Sur une
  phase prévue sans vote, « Annuler le dernier vote » la retire avec le vote qui l'a lancée.
- **Fait** : sous chaque colonne de « Classement VRS », ce qu'elle compte (« Gains »,
  « Gains battus », « Adversaires » à la place de Prime, Collectée, Réseau ; 100 % = niveau
  du 5e) ; « Points VRS actuels » dans le classement final d'un tournoi.
- **Fait** : tirage « Selon le tier » resserré (`tournament_tier.c`) : N rangs visés autour
  du milieu de la bande du tier (S : depuis le premier), clé = écart au bord + bruit
  logistique × 0,15 N, les N plus petites viennent. Chance d'environ 96 % au centre, 50 %
  au bord, 16 % un quart de N plus loin. 32 joueurs sur 310 en tier B : rangs 64 à 123
  (36 à 152 avant), 71 % d'invités communs entre deux tirages (28 % avant).
- **Fait** : une zone sélectionnée se supprime (`custom_group_remove`) : Suppr ou le bouton
  du panneau, deux fois. Suppr, les flèches et Échap ne faisaient rien dans l'éditeur tant
  qu'aucun tournoi n'avait été ouvert (`tourscene_t.info` partait de 0).
- **Fait** : bracket du bas d'un bracket libre (`bmatch_t.lower`, 9ᵉ champ d'un match : `b` ou
  `-`, absent des lignes d'avant = haut), dessiné sous celui du haut, dans l'éditeur comme
  dans un tournoi. Dans une colonne, les matchs du haut sont avant ceux du bas ; une hauteur
  à la main est comptée depuis le haut de son bloc. « Tour du bas » (`custom_lower.c`)
  ajoute le tour suivant déjà relié : perdants libres de la première colonne du haut, entre
  eux puis contre les vainqueurs du bas (croisés comme une double élimination), sinon les
  vainqueurs du bas entre eux ; plus personne à relier = la zone du bas, puis une colonne
  vide. La zone du bas a ses noms (`colname_t.low`, écrits après ceux du haut dans
  `columns`) et un « + » par colonne ; Suppr sur un de ces noms ne retire que ce tour. Un
  match ou un groupe glissé d'une zone à l'autre change de bloc. Places automatiques : les
  vainqueurs sans suite du haut avant ceux du bas. « Partir de… » double élimination et la
  simulation par partie s'en servent. Banc d'essai : élimination directe + « Tour du bas »
  répété = la double élimination d'origine (3 à 64 joueurs), tournois existants identiques.

### Phase 4.47 — `Features_and_bugs.md` du 2026-12-10
Plan : `docs/plans/phase_4.47_phases_auto_lower_bracket.md`, un commit par point :
- **Fait** : « Sauvegarder le format » (`tournament_format_save.c`), dans l'éditeur de bracket
  et sous les réglages d'une phase (ajoutée, prévue, d'un modèle), à la place d'« Enregistrer
  comme format » : un format de l'auteur (retrouvé par son id, sinon son nom) est mis à jour
  dans la liste ; un format d'origine ou inconnu demande un nom (Entrée ou la coche ; Échap ou
  un clic ailleurs annule ; nom déjà pris refusé). « Format sauvegardé » estompé si la liste a
  déjà les mêmes réglages (`format_same`) ; estompé aussi si le bracket a un problème. Sans
  lui, les changements ne valent que pour le tournoi ou le modèle en cours.

### Phase 4.46 — `Features_and_bugs.md` du 2026-12-09 (deuxième liste)
Plan : `docs/plans/phase_4.46_historique_tiers_volume.md`, un commit par point :
- **Fait** (peak complété en 4.52) : classements historique et peak (écran « Classement VRS » : VRS / Mixte /
  Historique / Peak, `tourscene_t.vrs_view`) : historique = VRS de tous les tournois finis
  comptés en plein (`vrs_span_t.whole`, `vrs_build_span`) ; peak = VRS rebâti au jour de
  fin de chaque tournoi, du premier au dernier (`vrs_span_t.until`, `vrs_peak.c`) :
  meilleurs points et meilleure place atteints, avec le tournoi après lequel ce fut
  (`vrs_t.peak_tour` / `place_tour`). Rien n'est enregistré.
- **Fait** (tirage remplacé en 4.47) : tier D et tirage par bandes (`tournament_tier.c`) : chaque tier invite une
  bande du classement en % de la liste (S 0-10, A 5-25, B 15-45, C 35-70, D 60-100),
  élargie autour de son milieu à 1,25 × N joueurs au moins ; tirage pondéré sans
  remise (poids 1 dans la bande, e^(−5 × écart / N) au-dessus et en dessous).
  Classement du tirage (`strength_order`) : joueurs du VRS par leurs points d'abord,
  puis les autres par l'Elo. Banc d'essai (60 / 310 / 1 000 joueurs) : 310 et 32
  joueurs = médianes S 24, A 48, B 93, C 164, D 244.
- **Fait** : volume en décibels (`player_volume_level` : 100 = le fichier, 0 = muet,
  50 dB de plage ; `volume_db` dans `settings.tsv`, l'ancien `volume` linéaire est
  converti à la lecture) et barre de volume commune (`volume_bar.c` : icône muet,
  curseur cliqué ou glissé, valeur) dans la barre de lecture (donc « En écoute »), la
  battle de musiques, les doublons et la page d'une musique.
- **Fait** : égalisation comme YouTube (`src/audio/loudness.c`) : intensité intégrée
  (LUFS) de chaque fichier mesurée une fois par `ffmpeg -af ebur128` (`nice -n 19`, un
  processus à la fois, le titre en cours d'abord, pas pendant un téléchargement, lu à
  chaque tick comme yt-dlp), gardée par empreinte (`fprint_t.loud` / `lufs`,
  `loudness.tsv`). Un fichier au-dessus de −14 LUFS (`LOUD_TARGET`) est joué plus bas
  jusqu'à −14, un plus faible tel quel (`loudness_gain`, lecteur et écoutes hors
  lecteur). Échantillon de la bibliothèque : médiane −8,6 LUFS (9 titres sur 10
  baissés, d'environ 5 dB). Sans ffmpeg, rien n'est mesuré.

### Phase 4.45 — `Features_and_bugs.md` du 2026-12-09
Plan : `docs/plans/phase_4.45_seeding_qualifiers_zone.md`, un commit par point :
- **Fait** : seeding entre deux phases : les qualifiés d'une double élimination
  qualificative ne partagent plus 1-N : ceux du haut 1-N/2, ceux du bas N/2+1-N
  (`qualified`, `stage_double.c`), donc un favori passé par le bas est tête de série
  après eux dans la phase suivante (tête de série du tournoi inchangée). Bracket libre :
  qualifiés placés par colonne (places à la main pour un GSL). Banc d'essai : 5 à 64
  joueurs, 2 à 16 qualifiés, 995 tournois joués au hasard.
- **Fait** : tier propre à une phase prévue (`plan_phase_t.tier`, 0 = celui du tournoi ;
  colonne « Tier » de l'éditeur des phases, création et modèles) : un qualifier d'un
  tier plus bas. « Selon le tier » tire les entrants de chaque phase avec son tier, de la
  dernière à la première, parmi ceux pas encore pris (`tour_check_tier`) ; les tirés
  d'une phase plus tardive restent devant en tête de série (`tour_cand_t.entry`,
  `tour_cands_order`), donc chacun entre à sa phase. Onglet « Phase 1 (Tier C) : … ».
- **Fait** : sélection de zone dans l'éditeur de bracket : glisser depuis un endroit vide
  de l'aperçu dessine un rectangle ; ses matchs sont groupés (`bmatch_t.grouped`, jamais
  écrit ; un seul = simplement choisi). Un groupe se déplace (et se supprime, 4.47) : glissé
  (hauteurs gardées entre eux) ou flèches, colonnes changées tous ensemble ou pas du tout
  (`custom_group.c`) ; ni Suppr, ni Maj + clic, ni panneau du match (« N matchs
  groupés ») ; un clic hors du groupe ou Échap le défait.

### Phase 4.44 — `Features_and_bugs.md` du 2026-12-08 (faite)
Plan : `docs/plans/phase_4.44_editeur_raccourcis_selecteurs.md`, un commit par étape :
- **Fait** : bug « Exempt / Exempt » en bas d'une double élimination ; un match
  d'élimination contre un exempt n'est plus dessiné (`stage_hidden`, aussi l'élimination
  directe et le bracket libre, pas la suisse) : le joueur passé apparaît au tour suivant,
  comme sur Liquipedia ; titre d'une colonne sans match visible caché, lignes depuis un
  match caché non tracées. Moteur inchangé (banc d'essai 3 à 300 joueurs : chaque joueur
  affiché, chaque match visible a deux vrais joueurs).
- **Fait** : bug du VRS à la création : « - N + » suit les joueurs cochés (aussi à la
  main), « - / + » repartent de ce nombre.
- **Fait** : éditeur de bracket : un clic choisit seulement (côté d'un match, ou une
  colonne par son nom) ; Maj + clic sur un match d'avant = son vainqueur, Maj + clic
  droit = son perdant ; Suppr retire le match ou la colonne choisie (avec ses matchs,
  deux appuis, `custom_drop_column` : n'importe quelle colonne, les suivantes reculent) ;
  Échap désélectionne avant de fermer.
- **Fait** : matchs placés à la main (`tournament_bracket_drag.c`) : un match tenu et
  bougé suit la souris et change de colonne au relâchement (refusé si une source passait
  après) ; ↑ / ↓ le déplacent d'un cran, ← / → de colonne. Hauteur gardée
  (`bmatch_t.y`, 0 = calculée ; 8ᵉ champ d'un match de la colonne `bracket` : `y120`
  ou `-`, absent des lignes d'avant), « Hauteur auto » la rend. Bascule « Grille »
  (demi-boîte, `bracket_grid` dans `settings.tsv`, oui par défaut).
- **Fait** : lignes (`tournament_links.c`, commun au bracket et à l'éditeur) : chaque
  ligne arrive sur le côté qu'elle remplit, par sa propre verticale (`tmatch_t.lane`,
  la plus proche libre parmi les 12 matchs d'avant de la colonne, bracket libre), et
  toutes les lignes passent sous les boîtes ; une ligne d'un bracket libre qui traverse
  la boîte d'un autre match (`crowded`) n'est tracée qu'avec « Lignes longues »
  (`bracket_lines`, oui par défaut).
- **Fait** : raccourcis réglables (`src/core/shortcuts.c`, table `const` : nom dans
  `settings.tsv`, libellé, touche par défaut) : ceux du lecteur partout où rien n'est
  tapé (`typing`), touches de YouTube Music par défaut : Espace lecture / pause, J / K
  titre suivant / précédent, H / L −10 s / +10 s, 0 début, = / - volume, M muet,
  S aléatoire, R boucle ; la touche d'action et Suppr (bracket libre) en font partie.
  Paramètres : liste « Raccourcis », clic puis la touche (Échap annule) ; une touche
  d'un autre raccourci est refusée en le nommant, comme Entrée, Échap, les flèches,
  F11 et Retour arrière.
- **Fait** : page « En écoute » (scène `NOW_PLAYING`, `src/scene/now/`, raccourci Q,
  comme YouTube Music ; Q ou Échap la referment) : pochette en grand, titre et
  artistes à gauche, file de lecture à droite (titre en cours encadré, clic = le jouer,
  ouverte sur lui), barre de lecture en bas. Pas ouverte par-dessus un travail qui
  serait perdu (éditeur de bracket, formats, doublons) ; la paire d'une battle est
  gardée (`battle_keep_pair`).
- **Fait** (1/2) : sélecteur commun (`src/ui/widget_pick.c`) : la valeur entre « < > »
  ou « - + » se clique (fond au survol) : liste de toutes les valeurs par-dessus
  (`widget_pick_list`, 14 lignes, molette) ou nombre tapé (`widget_pick_number`, Entrée
  ou un clic ailleurs le gardent, borné ; Échap annule). État `app->picker` (le widget
  est reconnu par sa place et reçoit la valeur à son appel suivant), événements pris
  avant l'écran (`picker_event`, loop.c) et dessin par-dessus (`picker_draw`), fermé à
  chaque changement d'écran. Branché sur la création d'un tournoi (source, invités du
  VRS, catégorie du seeding, modèle, tier, « N premiers »), les entrants des phases et le
  panneau des formats (type, tailles, qualifiés, victoires / défaites).
- **Fait** (2/2) : aussi le classement (`board_pick` : barre des classements et de la
  battle, page d'une musique, fenêtre Stats, région du VRS), la catégorie et la part du
  VRS du classement mixte, la partie et la colonne de la simulation, la source d'un côté
  et la condition d'un match du bracket libre (seulement les sources libres), la
  playlist des statistiques et des actions de la bibliothèque, la catégorie d'arrivée
  d'une fusion.

### Phase 4.43 — Sortants des phases, éliminations qualificatives (faite)
Plan : `docs/plans/phase_4.43_sortants_qualifies.md`. L'auteur ne pouvait pas créer
son régional RLCS (double élimination 310 → suisse 32 → double élimination 16 →
élimination directe 8) : il avait lu « Entrants » comme la taille de chaque phase
(366 ≠ 310 cochés), et une élimination ne qualifiait que son vainqueur. Deux commits :
- **Éliminations qualificatives** (`format_t.qualify`, colonne `qualify`, ligne
  « Qualifiés » du panneau ; 0 = jusqu'au vainqueur) : l'élimination directe s'arrête
  au tour qui laisse N joueurs ; la double élimination arrête son haut à N/2
  (`elim_last_round`) et son bas au tour qui prend ses derniers perdants (2u − 1, même
  colonne), sans finale : moitié par le haut, moitié par le bas (choix de l'auteur).
  Tours suivants cachés (`skip`), matchs qualificatifs en BO de la finale, éliminés
  placés après N. Banc d'essai : 5 à 512 joueurs, N qualifiés, chaque éliminé a perdu
  une ou deux fois ; tournois existants rejoués à l'identique.
- **Éditeur des phases** (création et modèles) : colonnes « Joueurs » (entrants +
  sortants de la phase d'avant, « ≈ » si probable, rouge sous 2) et « Sortants »
  (`phase_outgoing.c` : réglés par « - + » pour une élimination, calculés pour les
  groupes, la suisse à victoires = défaites, le bracket libre ; « ? » sinon). Une
  phase prévue à moins de 2 joueurs grise « Créer le tournoi » (`plan_sizes`).
  Déroulé de l'auteur simulé jusqu'au bout : 310 / 32 / 16 / 8 joueurs.

### Phase 4.42 — Double élimination, simulation par partie, suisse par bilan (faite)
Plan : `docs/plans/phase_4.42_double_suisse_simulation.md`, trois commits :
- **Double élimination** : le tour r du haut est en colonne `r == 0 ? 0 : 2r − 1`,
  au-dessus du tour du bas qui prend ses perdants (finale du haut au-dessus de la finale
  du bas) ; idem pour les brackets libres générés ensuite (« Partir de… »). Banc d'essai
  4 à 64 joueurs : mêmes places qu'avant, bracket libre = format d'origine.
- **Simulation par partie** (`stage_part.c`) : ligne « Partie » de la fenêtre : haut ou
  bas d'une double élimination (finales dans aucun), un groupe, un bilan jouable d'une
  ronde suisse ; « Fin du tournoi » toujours en entier.
- **Suisse par bilan** (`format_t.pairing`, interrupteur « Par bilan » à côté de
  « Modulable », `swiss_bilan.c`) : un bilan d'une ronde est apparié dès que plus personne
  ne peut y arriver (2-1 de la ronde 4 après les 2-0 et 1-1 de la ronde 3, comme aux
  Worlds RLCS 2024) ; meilleure tête de série contre la moins bonne jamais rencontrée,
  impair : la moins bonne descend, exempt au dernier bilan ; places des matchs dans la
  ronde dans l'ordre des bilans, donc stables (banc d'essai : 5 à 310 joueurs joués
  dans le désordre, aucun appariement déjà joué ne change). Pas de Buchholz dans
  l'appariement. Les suisses par ronde sont rejouées à l'identique.

### Phase 4.41 — Défauts en tournoi (faite)
- Une manche d'une catégorie qui mesure un défaut dans le classement du tournoi
  (`tournament_flaw` : `category_flaw` sur `tournament_board`) est **perdue** par le titre
  choisi (en battle, il monte : meilleur exemple de la catégorie). Vote inversé dans
  `tournament_vote` (`winner` reste le gagnant de la manche), simulation par l'Elo
  inversée (`tournament_sim_chance`, le VRS n'a pas de catégorie), ligne rouge
  « Défaut : le choix perd la manche » au-dessus des cartes ; têtes de série tirées d'un
  défaut : `2 × 1500 − R`. Les manches enregistrées avant ne sont pas réécrites.

### Phase 4.40 — Déroulé prévu à la création (faite)
Plan : `docs/plans/phase_4.40_deroule_creation.md`. L'auteur ne pouvait enchaîner des
phases qu'avec un modèle fait avant (le « + » n'apparaît qu'une phase finie) :
- un tournoi garde **ses propres phases prévues** (`tournament_t.planned`,
  `tournament_planned.tsv`), lues par `tournament_plan` (sinon le modèle `plan`, pour les
  tournois d'avant) : phase suivante préremplie, simulation « Fin du tournoi » ;
- création : « Phases : N » ouvre à droite l'éditeur des modèles
  (`tour_plan_phases`, `plan_edit_t`, commun avec la page « Formats »), sur
  `tourscene_t.draft_plan` (`tournament_create_phases.c`) ; un modèle choisi en donne une
  copie modifiable, « Enregistrer comme modèle » la garde ; avec des phases, la première
  est lancée tout de suite (cochés = somme des entrants). Changer un modèle ne touche plus
  les tournois déjà créés.

### Phase 4.39 — Retouches des tournois (faite)
Plan : `docs/plans/phase_4.39_tournois_retouches.md` (`Features_and_bugs.md` du
2026-12-08), quatre commits :
- **Bug** : « Jusqu'à » une colonne ne simulait qu'un match : la fenêtre se rouvrait sur
  « Ce match » et les flèches de la colonne ne cochaient pas « Jusqu'à » (le moteur était
  juste : banc d'essai sur la ronde 8 de la suisse de 310 joueurs). Les flèches cochent
  « Jusqu'à » ; « Ce match » n'est gardé que si le curseur clavier vise une rencontre.
- **Manches d'un match** (`tournament_match_info.c`) : clic sur un match fini = fenêtre de
  ses manches (catégorie, gagnant, bleu si simulée ; Échap ou clic ailleurs la ferme) ;
  l'écran d'un match en cours écrit ses manches jouées et « Reste : » (catégories de la
  pool pas encore tirées, `tournament_left_categories`).
- **Ronde suisse** : victoires pour passer, défaites pour sortir, première ronde décisive
  et rondes au plus (`swiss_info`), sous le nom du tournoi et à l'ajout d'une phase
  (format résolu au nombre de cochés).
- **Tier** d'un tournoi (S / A / B / C, `tournament_tier.c`, colonne `tier`), choisi à la
  création et écrit avant sa ligne (page, liste). « Selon le tier » (création, « - N + ») :
  chaque tier vise une part du classement source (S 0 %, A 10 %, B 25 %, C 50 %), ses
  joueurs acceptent à 85 %, ceux au-dessus de moins en moins (× e^(−4 × écart / N)),
  manquants pris sous le rang visé puis au-dessus. Le VRS ne s'en sert pas.

### Phase 4.38 — Bracket libre, suite (faite)
Plan : `docs/plans/phase_4.38_bracket_libre_suite.md` (l'auteur a demandé si les limites
de la 4.37 étaient nécessaires ; trois levées, les blocs haut / bas non demandés) :
1. **Faite** : plus de limite de taille : `format_t.matches` est alloué (`NULL` hors
   bracket libre). Chaque format qui le garde (liste des formats, phase, phase de modèle,
   formats de l'écran) a sa copie : `format_copy` / `format_set`, libérée par
   `format_clear` ; une phase rejouée (`stage_t.fmt`) et l'aperçu de l'éditeur
   l'empruntent. « Partir de… » jusqu'à `BRACKET_GEN_MAX` = 4 096 joueurs (banc d'essai
   jusqu'à 1 024 : 0 différence ; tournoi de 998 joueurs en double élimination libre
   simulé jusqu'au bout). Bug corrigé au passage : « Ajouter une phase » d'un modèle
   lisait le format de la dernière phase après le `realloc` de la liste.
2. **Faite** : match conditionnel (`bmatch_t.cond`, -1 = toujours joué ; 7ᵉ champ d'un
   match de la colonne `bracket` : `c5` ou `-`, absent des lignes de la 4.37) : joué
   seulement si le côté 2 de Mx le gagne ; ses côtés attendent Mx, sinon il est caché
   (`tmatch_t.skip`) et compté gagné par son côté 1. Ligne « Joué » du panneau (« < > » :
   toujours, puis chaque match d'avant), « Si le côté 2 gagne Mx » au-dessus de la boîte
   (place laissée : `CUSTOM_COND_H`). « Partir de… » double élimination : « Reset de la
   grande finale : oui / non » (oui par défaut) ; banc d'essai avec reset : 0 différence,
   reset joué dans 24 cas sur 44.
3. **Faite** : noms des colonnes (`format_t.names`, `colname_t`, `""` = « Tour n ») :
   crayon à droite du titre de chaque colonne, saisie comme le renommage d'un tournoi
   (Entrée ou la coche gardent, Échap ou un clic ailleurs annulent ; « | » refusé) ;
   colonne `columns` après `bracket` (noms séparés par `|`, vides gardés, `-` si aucun,
   absente des lignes d'avant) ; nom de tour d'une phase (`stage_round_name` : titres du
   bracket, écran du match). « Partir de… » : élimination directe = noms d'origine
   (« Finale », « Demi-finales », « Quarts de finale », « Huitièmes de finale »), double
   élimination = « Grande finale » et « Reset ».

### Phase 4.37 — Bracket libre (faite)
Plan : `docs/plans/phase_4.37_bracket_libre.md` (`Features_and_bugs.md` du 2026-12-07,
point 3 : la page « Formats » existait, l'auteur voulait « l'organiser comme on veut »),
trois sous-étapes commitées à part :
1. **Faite** : type de phase « Bracket libre » (`FMT_CUSTOM`) : matchs (`bmatch_t`, au
   plus 128 jusqu'à la 4.38) rangés par colonne, chaque côté = une tête de série, le
   vainqueur ou le perdant d'un match d'avant ; BO par match ; colonne `bracket` en fin
   des colonnes d'un format (`tournament_formats.tsv`, `tournament_phases.tsv`,
   `tournament_plan_phases.tsv` : `colonnes/col,bo,s3,w5,place,place;…`, `-` pour les
   autres types). Moteur `stage_custom.c` : un match à la hauteur des matchs dont il prend
   le vainqueur (trait seulement depuis une colonne d'avant), tête de série au-delà des
   joueurs = exempt. Places des sorties sans suite (`custom_places`) : automatiques
   (colonnes de la dernière à la première ; un match dont le vainqueur ne va nulle part
   place son vainqueur puis son perdant, finale 1-2, petite finale 3-4 ; puis les perdants
   éliminés de la colonne se partagent les suivantes) ou données à la main, même place =
   partagée. Qualifiés pour la phase suivante : vainqueurs sans suite placés dans les N
   premiers (N = leur nombre). « Partir de… » (`custom_from.c`) : élimination directe
   (3e place en option) ou double élimination de 2 à 128 / 4 à 64 joueurs, mêmes
   rencontres et places que les formats d'origine (vérifié par un banc d'essai, toutes
   tailles, exempts compris), grande finale sans reset (un match joué selon un
   résultat ne s'écrit pas).
2. **Faite** : éditeur plein écran (`TOUR_BEDIT`, `bedit_t` dans `tourscene_t`), ouvert
   par « Éditer le bracket » du panneau d'un format (page des formats, modèle, phase en
   cours d'ajout ; retour = ce panneau, enregistrement comme avant). Aperçu en direct
   (moteur sans joueurs), sources écrites dans chaque côté, places « V 1 » / « P 5-8 ».
   Clic sur un côté, puis clic sur un match d'avant = son vainqueur, clic droit = son
   perdant (une sortie déjà prise est déplacée) ; « + » d'une colonne = match en bas ;
   panneau du match : BO, monter / descendre, changer de colonne (refusé si une source
   passerait après), supprimer, sources par « < > » (seulement les libres), places à la
   main (« Auto »). Premier problème en rouge (côté vide, tête de série absente ou en
   double). Maj + molette = largeur.
3. **Faite** : « Lancer la phase » refusé (raison en rouge) si le bracket a un problème ou
   moins de places que de joueurs cochés (`format_playable`) ; idem phase suivante d'un
   modèle (création, simulation) ; l'éditeur de modèle nomme la première phase à
   problème.

### Phase 4.36 — Classement mixte (faite)
Plan : `docs/plans/phase_4.36_classement_mixte.md` (étape 3 de la phase 4.32, fin).
- Score mixte (`vrs_mixed.c`, calculé, jamais enregistré) des joueurs classés au VRS :
  rang en % dans le VRS et dans l'Elo de la catégorie de l'arène (TOTAL possible ; parmi
  ceux qui ont une battle, sinon 0 %), ex æquo pour moitié comme `elo_percent`, puis
  moyenne pondérée par la part du VRS (`mix_weight`, 50 % par défaut, pas de 10).
- Écran « Classement VRS » : bascule « VRS / Mixte » (`vrs_mixed`), « - VRS 50 % + » et
  « < catégorie > » ; colonnes Mixte (%), VRS (points), Elo (« - » sans battle), Elo lu
  dans la région affichée (Général sinon), places partagées au même dixième.
- Tournoi tiré du VRS, seulement si la bascule est sur « Mixte » : joueurs, quotas des
  régions et invités par le score mixte (Elo du Général), têtes de série « Mixte »
  (`mixed` dans `tournaments.tsv`).
- Simulation : quatrième base « Mixte » (`sim_base` = 3) : formule Elo sur
  `VRS_LOW + VRS_SPAN × score / 100`, Elo du classement du tournoi.

### Phase 4.35 — Cashprize, VRS, invitations par région, simulation (faite)
Plan : `docs/plans/phase_4.35_vrs_simulation.md` (`Features_and_bugs.md` du 2026-12-07,
points 2 et 4 ; étape 3 de la phase 4.32), quatre sous-étapes commitées à part :
1. **Faite** : dotation de chaque tournoi (« Dotation ($) » à la création, 1 000 $ par
   joueur tant qu'elle n'est pas tapée), colonne « Récompense » du classement final.
2. **Faite** : VRS (`src/library/vrs/`, calculé, jamais enregistré) : tournois finis du
   type, les 3 derniers comptent en plein puis de moins en moins jusqu'au 12ᵉ ; prime
   offerte (10 meilleures récompenses), prime collectée (prime offerte des battus), réseau
   (battus distincts), chacun divisé par celui du 5ᵉ (plafond 1) ; départ = 400 + 1600 ×
   leur moyenne ; puis les matchs rejoués par date (Elo, K = 32 × poids). Écran
   « Classement VRS » (bouton de la liste des tournois, `tournament_vrs.c`) : musiques /
   artistes, région = un classement ou une playlist (places comptées entre ses membres) ;
   colonne « VRS » du classement final = points actuels.
3. **Faite** : « Tirés de » peut valoir « VRS » (`BOARD_VRS`, après la dernière playlist) :
   joueurs du VRS par points, N invités (« - N + »), têtes de série « VRS » ou au hasard ;
   « Régions » (`tournament_regions.c`) : classements cochés, chacun un quota des N places
   au prorata de sa force (points de ses N meilleurs membres, jamais plus que ses
   membres), puis la plus forte invite d'abord ses meilleurs (`vrs_quotas.c`), places
   restantes aux meilleurs du VRS. Entrée `ENTRY_VRS` et région gardées par joueur
   (bandeau « VRS - région »). Un tournoi du VRS lit Elo et stats dans le Général
   (`tournament_board`).
4. **Faite** : « Simuler » (page d'un tournoi, tant que la dernière phase a un match) :
   fenêtre par-dessus, probabilités par les Elo des catégories (classement du tournoi),
   le VRS (non classé = 400) ou la moyenne des deux (`sim_base` dans `settings.tsv`),
   jusqu'à : ce match (curseur clavier, sinon le prochain), une colonne, la fin de la
   phase, la fin du tournoi (phases suivantes du modèle ajoutées). Catégorie tirée comme
   un vrai match, gagnant par la formule Elo ; manches enregistrées avec `sim = 1`
   (score en bleu dans le bracket), jouées 20 ms par tick (998 joueurs : quelques
   secondes, Échap arrête). Juste après, « Annuler la simulation » retire ses manches et
   ses phases (session seulement).

### Phase 4.34 — Phases et formats des tournois (faite)
Plan : `docs/plans/phase_4.34_tournois_formats.md` (étape 2 de la phase 4.32), cinq
sous-étapes commitées à part :
1. **Faite** : un tournoi est fait de phases ajoutées au fil du tournoi (« + » quand la
   dernière est finie), chacune avec une copie de son format pris dans la liste (ceux
   d'origine puis ceux de l'auteur : « Enregistrer comme format », crayon, corbeille en
   deux clics). Joueurs d'une phase : cochés parmi les qualifiés d'office (jamais encore
   dans une phase) puis le classement de la phase d'avant ; les autres attendent (modèle
   d'un Major). Pool des catégories choisie à la création. BO et 3e place passent dans le
   format ; l'annulation ne touche que la dernière phase ; une phase sans vote se retire.
   Moteur générique `stage_t` (matchs placés en colonne / hauteur, dessin et navigation
   géométriques), élimination directe portée (identique à l'ancien bracket).
2. **Faite** : double élimination (`stage_double.c`) : bracket du haut, bracket du bas
   dessiné dessous (perdants du haut inversés puis moitiés échangées un tour sur deux,
   contre les revanches), grande finale et reset en option (joué seulement si le joueur
   du bas la gagne, sinon caché : `tmatch_t.skip`). Places par tour du bas (3, 4, 5-6…),
   comptées sur les joueurs réels (`tmatch_t.real`, exempts écartés). Prochain match :
   colonne la plus à gauche, puis le plus haut.
3. **Faite** : groupes (`stage_groups.c`) : répartition en serpentin, toutes les
   rencontres d'un groupe (méthode du cercle, une colonne par journée à droite de son
   tableau), classement en direct par les départages du format (`stage_rank.c` :
   victoires, confrontation directe entre les seuls ex aequo, Buchholz, différence de
   manches, tête de série, puis l'ordre des têtes de série) ; les `advance` premiers
   qualifiés une fois le groupe joué ; places partagées par rang dans le groupe (1ers =
   1-G…). Modulable = taille fixe, nombre de groupes qui suit ; au plus 32 par groupe
   (`GROUP_MAX`). Un format lu sur disque n'est résolu qu'au nombre de joueurs de sa phase.
4. **Faite** : ronde suisse (`stage_swiss.c`) : rondes appariées une à une quand la
   précédente est jouée, jusqu'à `wins` victoires (qualifié) ou `losses` défaites
   (éliminé) ; modulable = max(1, ⌈log2 n⌉ − 1) des deux (3/3 à 16). Appariement
   (`swiss_pairs.c`) : actifs par victoires, Buchholz, tête de série ; exempt (une
   victoire) au moins bien placé qui n'en a pas eu ; meilleur contre moins bon de son
   bilan, le joueur en trop descend, revanches évitées par retour en arrière (sinon
   acceptées). Matchs décisifs en `bo_final`. Une colonne par ronde, rencontres groupées
   sous leur bilan (« 2-1 », `tmatch_t.record`), tableau à gauche dans l'ordre
   victoires − défaites puis départages ; plages de places par bilan final (3-0 : 1-2…),
   données quand plus personne ne peut finir avec ce bilan (`swiss_standings.c`).
   `stage_t.met` = match de chaque joueur à chaque ronde (revanches, exempts,
   confrontation directe). Panneau des réglages resserré (lignes de 60 px, liste des
   formats sur 3 lignes) : il tenait mal en 16:9.
5. **Faite** : onglets « Participants » et « Classement » à droite des phases
   (`tourscene_t.page`, sans mode clavier). Participants : par tête de série, état
   (« Phase 2 », « Qualifié en phase 1 », « Éliminé en phase 1 », « Qualifié
   d'office », « Vainqueur »), clic = barres de stats (pool, ou stats affichées par
   défaut en « Tout confondu ») mesurées dans le classement source (`stat_values_read`
   / `stat_bar` prennent le classement), lues au premier dessin de la ligne dépliée ;
   interrupteur « Tout déplier ». Classement : `tournament_final`, médailles 1 / 2 / 3.
   Puis Participants en cartes à la Liquipedia (4 colonnes, rangée à la hauteur de sa
   plus haute carte) : étiquette d'entrée, bandeau « Tête de série N · état », onglets
   « Stats » et « Artistes » (rôle en featuring / remix) ou « Titres » d'un artiste
   (`tourscene_t.card_tab`, nombre de lignes compté une fois : `list_count`).
   Puis (`Features_and_bugs.md` du 2026-12-07) : cartes en sections par phase d'entrée
   (`tournament_phases_of`, première phase de chaque joueur), bandeau = moyen d'invitation
   (`tournament_t.entry`, `entry_t` : « Invité » seulement pour l'instant, « VRS » viendra
   avec le classement compétitif) ; plus de tête de série ni d'état sur la carte.
6. **Page « Formats »** (`tournament_format_page.c`, mode `TOUR_FORMAT`) : bouton de la liste
   des tournois, ou crayon d'un format à l'ajout d'une phase (retour là où elle a été
   ouverte, `fmt_from`). À gauche les formats d'une phase (copier : « nom (copie) »,
   ouverte ; corbeille en deux clics pour ceux de l'auteur), « Nouveau format » ; à droite
   celui ouvert (`fmt_open`) : nom et réglages (`tour_format_settings` prend son x). Un
   format d'origine ou nouveau est enregistré comme un nouveau format de l'auteur.
7. **Modèles de tournoi** (`tplan_t`, `plans.c`, `db_plans.c`, éditeur
   `tournament_plan_edit.c`, section « Modèles » de la page des formats) : phases dans
   l'ordre, chacune avec une copie de son format (« < > » parmi la liste, clic = ses
   réglages) et ses entrants (joueurs qui entrent à cette phase ; au plus 7 phases
   jusqu'à la 4.69). À la
   création d'un tournoi, « Modèle : … » coche les N premières têtes de série (N = somme
   des entrants, exigée) et lance la phase 1 avec ses entrants (les têtes de série les
   plus basses). Le tournoi garde l'id du modèle (`tournament_t.plan`) : le « + » arrive
   prérempli (`tournament_plan_next` : entrants de la phase = têtes de série les plus
   basses parmi celles qui attendent, puis qualifiés de la phase d'avant ; seuls eux
   cochés, tout reste modifiable).

### Phase 4.33 — Retouches des tournois (faite)
Plan : `docs/plans/phase_4.33_tournois_retouches.md` (`Features_and_bugs.md` du
2026-12-03, mis à jour), avant l'étape 2 des tournois :
- curseur (cadre blanc, distinct du cadre jaune des rencontres jouables) sur la rencontre
  jouée au retour d'un match ; l'écran la centre si elle n'est pas entièrement visible ;
- plus de limite de participants : `bracket_t` alloué (`bracket_build` agrandit, `bracket_free`),
  manches rangées par match (tri par comptage, `first` / `order`) ; 4 000 joueurs < 0,1 ms.
  Colonnes d'au moins 240 px, défilement en largeur au-delà de 7 tours ;
- touche d'action (Tab par défaut, `action_key`, réglable dans les Paramètres) : mode
  clavier, le cadre scintille, ↑ / ↓ dans la colonne, ← / → vers la rencontre jouable la
  plus proche du tour voisin, Entrée la joue, Échap ou la touche en sortent ; le mode reste
  actif au retour d'un match tant qu'il reste une rencontre ;
- renommer un tournoi (crayon à côté du nom ; Entrée ou la coche, Échap ou un clic
  ailleurs annule).

### Phase 4.32 — Tournois (`Features_and_bugs.md` du 2026-12-03, partie 2)
En trois étapes (choix de l'auteur) :
1. **Socle (fait)** : écran « Tournois » (accueil), création (nom, musiques ou artistes,
   participants tirés d'un classement ou d'une playlist, tous cochés ; têtes
   de série par l'Elo d'une catégorie ou au hasard, puis échanges), élimination directe
   (places 1-8-4-5-2-7-3-6, exempts pour les meilleures têtes de série), BO1 / BO3 / BO5,
   catégorie de chaque manche tirée parmi celles du total sans se répéter dans un match
   (ou toujours « Tout confondu »), match pour la 3e place en option, bracket à colonnes
   défilant, annulation du dernier vote, suppression.
2. **Fait** (phase 4.34) : double élimination, ronde suisse, groupes, enchaînement de
   phases, règles de départage, participants et classement final.
3. **Fait** (phases 4.35 et 4.36) : classement compétitif (VRS), dotations, invitations
   par région, simulation, classement mixte avec l'Elo.

Décisions de l'auteur (2026-12-03) :
- Nouveau mode à part de la battle : créer un tournoi, choisir les participants (option
  « tous »), choisir à la création un ou plusieurs formats à enchaîner (élimination
  directe, double élimination, ronde suisse, groupes…), ajustés ou non au nombre de
  participants ; règles de seeding et de départage (Buchholz, H2H, bracket reset, seed
  initial…) par défaut ou laissées au format.
- Match : option entre un vainqueur en une battle et des Best Of (manches = catégories
  tirées au hasard, comme des maps).
- Résultats dans leur propre historique, **séparés** de `battles.log` ; classement
  compétitif à part (type VRS : decay, tiers de tournoi, invitations, qualifs), avec la
  possibilité d'un troisième classement mélangeant les deux scores.
- Ensuite : organisations fictives, cashprize, leaderboard global, régions (si l'info est
  trouvable). L'auteur fournira des assets si demandé (affichage type Liquipedia / HLTV).

### Phase 4.31 — Flèches ligne par ligne (faite, `Features_and_bugs.md` du 2026-12-03)
- ↑ / ↓ retrouvent l'ancien comportement : une ligne par appui, sans glissement, la liste
  calée sur le haut d'une ligne (`scroll_wheel`, `scroll_snap`). La molette ne change pas.

### Phase 4.30 — Artistes classés par leurs titres
- Troisième bouton « Moy. des titres » à côté de « Musiques » / « Artistes » dans les
  Classements (voir « Classements » dans Données, `elo_mean.c`), avec le compte des
  titres de chaque artiste (votés / total).

### Phase 4.29 — `Features_and_bugs.md` du 2026-11-30
- **Bug** : les catégories d'origine (et « Biais de récence ») se renomment.
- **Fusion** des battles d'une catégorie dans une autre, suppression des catégories
  d'origine (voir « Catégories »).
- **Bibliothèque** : sur l'onglet d'une playlist, « Classements » ouvre son classement
  (`app->arena.board`, donc aussi celui de la battle) et « Statistiques » s'ouvre sur
  elle.
- **Statistiques** : colonne et tri « Durée » (durée du titre, somme des durées des
  titres de la vue pour un artiste, `stat_row_t.length`) ; passer en vue artistes trie
  par durée.
  Vue artistes : nombre de titres de la vue où l'artiste apparaît (`stat_row_t.songs`,
  tri « Titres »). Clic sur le nom d'une colonne = tri par elle, second clic = sens
  (flèche pleine sur la colonne triée, estompée sur les autres) ; le bouton « Tri : … »
  reste.
- **Page artiste** : clic sur un titre = sa page (chargée dans la scène d'édition,
  `edit_load` ; Retour, Échap, Enregistrer… reviennent à l'artiste par `edit_leave`, avec
  la copie de travail de la musique d'avant, `edit_t.trail`). Comme `scene_back`,
  `edit_leave` ne fait que demander : le retour est fait après l'événement
  (`edit_leave_now`), le code qui suit l'appel lit encore la page affichée.

### Phase 4.28 — Classement des barres de stats (faite)
- « Classement : nom » au-dessus des barres de la page d'une musique et dans la fenêtre
  Stats, changeable sur place (voir « Barres de stats »).

### Phase 4.27 — Ordre des catégories (faite)
- Glisser une catégorie sur une autre ligne de la liste des catégories la place là
  (trait jaune pendant le glisser ; relâcher sur la même ligne = clic). Ordre d'affichage
  seulement (`lib->cat_order`, `category_order.c`, `stat_at`) : liste, fenêtre Stats,
  barres de la page d'une musique ; les indices (Elo, `CAT_ALL`, valeurs par défaut) ne
  bougent pas. Gardé comme ordre des lignes de `categories.tsv`.

### Phase 4.26 — Mélodie + Production fusionnées (faite)
- Retirées du tableau (`NB_BUILTIN` 12), réunies dans une catégorie de l'auteur
  « PLACEHOLDER » (à renommer), créée à la place de Mélodie avec ses choix et les deux
  descriptions. Fait une fois au lancement par `category_merge.c` tant que
  `categories.tsv` nomme encore une ancienne catégorie : battles des deux renommées dans
  `battles.log` / `battles_undone.log` avant que les Elo soient rejoués (un titre voté
  dans les deux a donc deux battles dans la nouvelle).

### Phase 4.25 — Qualité / défaut par classement (faite)
- Une catégorie peut mesurer une qualité dans un classement et un défaut ailleurs (voir
  « Catégories », `board_flaws.tsv`) : le classement d'une playlist compte comme la
  playlist. Changer le réglage global entraîne les classements qui le suivaient.

### Phase 4.24 — Stats et Découverte sur la page d'une musique (faite)
- Sous les artistes (`edit_summary.c`) : « Trouvée où » et « Découverte » s'ils sont remplis,
  puis les barres des stats affichées (même choix que la fenêtre Stats, `stat_bar`,
  `stat_values_read` de `stat_panel.c`), qui défilent si la place manque. Les boutons
  « Stats » et « Découverte » restent pour modifier.

### Phase 4.23 — `Features_and_bugs.md` du 2026-11-27 (faite)
- **Écoute en battle** sous chaque carte (bouton, barre, temps), hors de la zone de vote :
  le vote part au relâchement, régler la barre votait. Curseur à glisser (`listen_bar`,
  aussi dans les doublons) : son relâchement n'est jamais un clic (`app->scroll_held`).
- **Catégories de l'auteur** : créer, renommer, supprimer (voir « Catégories »).
- **Peak** (qualité, dans le total) : « le passage le plus saisissant de la musique »,
  refusée en 4.21, redemandée.

### Phase 4.22 — Catégorie aléatoire à chaque battle (faite)
- « Catégorie aléatoire : oui / non » est une bascule (`battle_random`) : à oui, chaque
  nouvelle paire tire sa catégorie (`category_random`, dans `battle_next`) parmi celles du
  total, sauf au retour d'une page (même paire, même catégorie). Choisir une catégorie
  dans la liste remet la bascule à non.
- Nom et description de la catégorie en jeu centrés sous les cartes (cartes moins
  hautes, 400 px).

### Phase 4.21 — Catégories en liste, descriptions, barres de stats (faite)
- **Catégories** (13) : + Mémorabilité, Fidélité (dans le total), Obsession, Entêtement et
  Lassitude (défauts), hors total. Régularité et Peak, demandées par l'auteur, deviennent
  Fidélité (elle revient au fil des mois, à part de Rejouabilité) et Obsession (elle a
  tourné en boucle), votées de mémoire ; Persistance est coupée en Mémorabilité (qualité)
  et Entêtement (défaut) ; Lassitude répond au cas « écoutée en boucle puis lassante ».
- **Liste** à la place de « < nom > », case « total », description (clic droit, au
  survol, sous la barre ou à droite de « Catégorie aléatoire »).
- **Barres de stats** sur la page d'une musique et d'un artiste, choix des barres
  affichées commun à toutes les pages, indépendant du total.
- **Biais de récence** : réglé à la main (clic sur sa barre), titres seulement.

### Phase 4.20 — Défilement partout (faite)
- Le défilement de la bibliothèque devient commun (`scroll_t`, voir « Défilement ») et sert à
  toutes les listes qui dépassent. Le tier ouvert en grand défile au lieu d'écrire « +N ».
  La page artiste montre tous ses titres (8 au plus avant), la liste des classements
  personnalisés et leurs règles ne sont plus coupées.

### Phase 4.19 — Mode sombre (faite)
- Bascule « Mode sombre » dans les Paramètres (`dark` dans `settings.tsv`) : fond noir,
  textes, icônes, boutons et pochettes plus doux, image par défaut et lettres des tiers
  inversées (voir « Mode sombre » dans les principes).

### Phase 4.18 — Icônes (faite)
- **Atlas** : 20 icônes dessinées en SVG dans le style existant (épées, trophée, graphique,
  doublons, téléchargement, synchro, loupe, corbeille, crayon, case cochée, horloge, +, −,
  croix, coche, annuler, image, dé, passer, interdit). La planche Dreamstime posée dans
  `assets/` (aperçu à filigrane, sans licence) n'est pas utilisée.
- **Écrans** : retour en flèche partout ; raccourcis de la bibliothèque en icônes ; loupe dans
  le champ de recherche vide ; actions par ligne des listes du téléchargement, avis et
  ajout / retrait en lot, sens du tri des statistiques, « Voir les images » des classements
  en icônes seules ; icône + texte sur Enregistrer, Annuler, Supprimer, Exclure, Historique,
  Passer, Écouter, Catégorie aléatoire, Garder celui-ci, Pas un doublon, Réinitialiser…

### Phase 4.17 — Flèches et textes allégés
- **Flèches ↑ / ↓** : font défiler la liste affichée comme la molette, sur tous les écrans, aussi
  pendant une saisie (`arrow_scroll`, keys.c).
- **Textes** : explications retirées ou réduites sur tous les écrans (voir « Textes de
  l'interface »). « Exclure » est caché pour un titre qui ne vient pas d'une vidéo.

### Phase 4.16 — Annuler une battle (faite)
- **Historique** : « Annuler » (deux clics) sur la dernière battle du classement et du type
  affichés, puis celle d'avant, 3 de suite au plus (un nouveau vote les redonne), jamais avant une
  remise à zéro. `elo_undo.c` : la ligne est écrite dans `battles_undone.log`, puis retirée de
  `battles.log`, et les Elo rejoués. Caché si la catégorie ou la recherche cache cette battle.

### Phase 4.15 — Défilement fluide, tri par date d'ajout (faite)
- **Bibliothèque** : défilement en pixels, lignes coupées en haut et en bas (`clip.c`), slider
  à droite. La boucle passe à 16 ms (`TICK_SMOOTH`) seulement pendant le mouvement. Étendu à
  toutes les listes en 4.20.
- **Place gardée** (`library_keep.c`, `app->library_keep`) : position et recherche retrouvées au
  retour de n'importe quel écran, si l'onglet est le même, jusqu'à la fermeture ; gardée aussi
  sur place quand les titres changent (`list_refresh` : avis, suppression, téléchargement).
- **Tri « Date d'ajout »** : début du passage en cours, inconnues en fin ; absent de « Tous les
  titres ». « Ajout playlist » s'appelle « Ordre playlist » (toujours `playlist` dans le TSV).
- **Page artiste** : durée de ses musiques présentes (total, par rôle, par titre) au lieu du temps
  d'écoute.
- **Bug** : après une synchronisation, les titres ayant deux fichiers (doublons fusionnés sans
  supprimer le mp3) allaient après le dernier : l'ordre du site cherche maintenant la musique
  de chaque vidéo (`order_songs`), pas la vidéo de chaque musique.

### Phase 4.14 — Huitième liste de l'auteur (faite, `data/mp3player_suggestions.txt`)
- **Découverte** (bouton de la page d'une musique) : « Trouvée où » et « Date de découverte »
  (textes libres), et les passages de la musique dans chaque playlist (jamais, n passages,
  depuis quand, « depuis le début »), avec leurs dates modifiables. Copie de travail,
  écrite par « Enregistrer ».
- **Suivi des playlists** : `periods_sync`, appelé par `db_save_playlists`, compare le contenu
  des playlists aux périodes ouvertes ; aucun autre code n'a à le tenir à jour. Une période
  ne finit que sur un retrait de la playlist (pas quand le fichier disparaît). Moins de
  10 min entre ajout et retrait (ou retrait et remise) = erreur de clic, sans trace. Les
  titres déjà là au début du suivi ont une date inconnue. « Depuis le début » : ajout dans
  les 7 jours après la plus ancienne date de la playlist et jamais retiré, ou forcé.
- **Import Takeout** (écran d'une playlist) : YouTube garde la date d'ajout actuelle de chaque
  vidéo (pas les anciens passages), donnée par le .csv de la playlist exporté par Google
  Takeout. En-tête ignoré (il dépend de la langue). Une date tapée à la main n'est jamais
  remplacée ; une date déjà importée devenue plus récente = retrait puis réajout sur le site.
  Deux clics si moins de la moitié des vidéos sont dans la playlist. Synchroniser avant aide
  à retrouver les versions remplacées.
  Une date qui tombe dans un passage déjà terminé est ignorée (export fait avant un réajout).
  Testé sur un vrai export (Playlist du Gueux, 2026-11-25) : 309 vidéos lues, 308 datées,
  dont 10 par `video_aliases.tsv` ; Google met une espace devant les ids qui commencent
  par « - ».
- **Bibliothèque** : le tri « Ajout playlist » écrit la date d'ajout à droite.
- **Bug** : les anciens noms en liste (« John Summit, HAYLA ») et les artistes sans musique ne
  sont plus proposés (`artist_linked` : ajout d'artiste, règles de classement).

### Phase 4.13 — Septième liste de l'auteur (faite, `data/mp3player_suggestions.txt`)
- **Statistiques** : clic droit sur une ligne = page de la musique ou de l'artiste
  (`page_open`, aussi utilisé par les classements), défilement gardé au retour.
- **Bibliothèque** : « Lire » (onglet affiché depuis son premier titre, aléatoire coupé)
  et « Aléatoire » (ordre tiré à nouveau, premier titre compris, aléatoire activé),
  `player_start`.
- **Barre de lecture** : pochette du titre en cours avant son titre ; un clic sur la
  pochette, le titre ou les artistes ouvre sa page (`bar_open_song`).
- **Polices de secours** : japonais, thaï, cyrillique, « ⧸ », « – », « ’ »… s'affichaient
  en points (font.ttf n'a que 220 caractères) ; chaque caractère absent prend la première
  police de secours qui l'a (`text_fallback.c`). Les emojis restent sans rendu (CSFML
  ne dessine pas les emojis en couleur).
- **Historique des battles** (onglet « Historique » des Classements, bouton sur l'écran
  Battle) : heure, Elo et place de chaque côté avant / après (vert = gain, rouge =
  perte, gris = rien), face à face dans la catégorie depuis le dernier reset.
  `playlist_has_song` ne cherche plus chaque id de la playlist dans la liste des
  musiques (poule d'un classement de playlist : 500 → 18 ms).
- **Ligne d'artistes** (sous chaque titre) : « A, B, C » dans l'ordre des liens, sans
  « feat. » ni « (remix …) », comme YouTube Music ; les rôles restent sur la page de
  la musique et la page artiste.
- **Indisponibles** : « Vider la liste » et « Voir les archivés » comme Refusés / Exclus
  (les archivées restent sautées) ; « Tout retenter » ne vise que la liste affichée.
- **Bug** : l'ordre des artistes d'une musique s'inversait à chaque lancement
  (`db_parse_link` ajoutait chaque lien en tête) ; la liste est remise dans l'ordre du
  fichier (`links_reverse`), et l'ordre du tag est rétabli une fois (`links_order_repair`).

### Phase 4.12 — Sixième liste de l'auteur (faite, `data/mp3player_suggestions.txt`)
- **Battle** : paires au hasard par défaut, « Rencontres : équilibrées » en option.
- **Classements** : leaderboard par défaut ; clic sur un tier = lui seul en grand (molette,
  Échap ou nouveau clic pour revenir) ; clic droit = page de la musique / de l'artiste.
- **Page d'une musique** : « Écouter » joue dans le vrai lecteur (file « Tous les titres »,
  écoute comptée). Page artiste : « Renommer » (un nom pris réunit les deux artistes).
- **Suggestions** : featuring / remix crédités sans toucher au titre ; « X - Y » sans nom
  connu (republieur) : deux suppositions (X artiste ou Y artiste), jamais dans « Tout
  appliquer ».
- **Artistes en liste** (« C418, Baiyon », écrits ainsi par YouTube Music) : séparés tout
  seuls à chaque `library_refresh`, rôle gardé, « & » jamais coupé. Douteux (« The X »
  d'un seul mot, « & » dans la dernière partie, sauf si toutes les parties sont déjà des
  artistes) : onglet « À vérifier » du téléchargement, et « Séparer » dans l'édition.
- **Import** : un mp3 sans tag posé dans `music/` marche déjà (titre = nom du fichier,
  suppositions artiste / titre), vu au lancement suivant ; seuls les `.mp3` sont lus.

### Phase 4.11 — Cinquième liste de l'auteur (faite, `data/mp3player_suggestions.txt`)
- **Battle** : l'adversaire était tiré parmi les 3 premiers à Elo égal, donc toujours
  les premiers titres par ordre alphabétique (tous à 1500) ; tiré maintenant parmi
  tous les Elo aussi proches. Les cartes nomment la catégorie de leurs stats.
- **Icônes** (atlas refait, nouveau fond) : barre de lecture (stop, ±10 s, aléatoire,
  boucle, volume et muet), avis, tri, menu d'accueil, fermer / retour.
- **Lignes de titre** sur deux niveaux et « … » (bascule dans les Paramètres).
- **Exclus / Refusés** : « Vider la liste » archive, « Voir les archivés », « Oublier ».

### Phase 4.10 — Quatrième liste de l'auteur (faite, `data/mp3player_suggestions.txt`)
- **Ordre de la playlist importée** : celui du site (voir Téléchargement).
- **Réuploads** d'une playlist importée retrouvés dans la bibliothèque (Playlist du
  Gueux : 295 → 303 titres sur 308 ; 3 nouvelles versions absentes, 2 erreurs 403).
  « reversed » ajouté aux mots de version des doublons.
- **Nombre de titres** présents dans l'onglet affiché de la bibliothèque (« trouvés /
  total » pendant une recherche).
- Rangée du haut de la bibliothèque resserrée (« Statistiques » passait sous
  « Sélection »).
- **Versions jouées par YouTube Music** : « Dark World » et « Nights » paraissaient
  disponibles sur le site mais pas pour yt-dlp (anciens ids gardés par la playlist).
  Lus dans l'API de YouTube Music : 307 titres sur 308 (seul « Leaked flavor » est
  vraiment supprimé).

### Phase 4.9 — Troisième liste de l'auteur (faite, `data/mp3player_suggestions.txt`)
- **Gel** de plusieurs secondes après chaque choix : `song_build_artists` cherchait
  l'artiste de chaque lien avant de tester la musique (1,5 s → 10 ms) ; une suppression
  oublie seulement les fichiers effacés au lieu de relire tout `music/` (0,6 s).
- **Saisie** : curseur (flèches, Début, Fin, Suppr, clic), texte long qui défile.
- **Lecture** : aléatoire et boucle (non / file / titre), gardés dans `settings.tsv`.
- **Téléchargement** : plage de durée gardée pendant la session ; raisons des échecs
  traduites (Bilan, dernier échec, texte complet au survol) ; 473 des 489 échecs
  étaient « This video is not available » : d'anciennes versions de titres republiés
  (constaté par l'auteur), retenues dans `unavailable.tsv` et sautées (ce message
  seulement).
- **Statistiques** (accueil, bibliothèque) : voir la phase 5.

### Phase 4.8 — Deuxième liste de l'auteur (faite, `data/mp3player_suggestions.txt`)
- **Doublons** : groupes de plus de deux (bug des trois « My Heart »), version
  auto-générée conseillée et fusion automatique à ≥ 99 %, écoute de chaque version,
  recherche, fichiers au son identique (bug « Same file twice », plus de message).
- **Recherche** : bibliothèque, doublons, classements, liste du téléchargement.
- **Battle** : clic droit sur une carte de musique = son édition (même paire au retour,
  `battle_restore`) ; l'édition gagne
  « Supprimer du lecteur » (demandé deux fois) à côté d'« Exclure ».
- **Téléchargement** : un titre refusé revenu dans la durée est redemandé, plus téléchargé
  tout seul.

### Phase 4.7 — Liste de suggestions de l'auteur (faite, `data/mp3player_suggestions.txt`)
- **Bugs** : Retour arrière maintenu (répétition activée, filtrée dans `keys.c`) ; images
  décalées d'une musique (35 images du 2026-11-20, réparées une fois par `covers_repair`,
  cause non retrouvée dans le code actuel).
- **Catégories** : + « Meme material » et « Agression auditive », hors TOTAL et hors aléatoire
  (`category_rated`).
- **Battle** : ←/→ choisit une carte, Entrée vote ; écoute du début avec barre cliquable
  (le lecteur est mis en pause puis reprend, rien n'est compté) ; avis sur les cartes.
- **Classements** : toutes les musiques du pool (1500 sans battle), tri Elo → % victoires →
  victoires → ordre de départage (un par classement et type, onglet « Départage » :
  glisser-déposer, par titre, par artiste, aléatoire). Rang partagé « - » si même Elo
  arrondi. Tiers S/A/B/C/D/F (10/20/25/20/15/10 %) parmi ceux qui ont une battle, plus
  « Non classé ». Un classement auto par playlist (id = -id de la playlist, jamais
  enregistré). Reset (ce classement ou tout, taper « Confirm »).
- **Avis** : J'aime / Je n'aime pas (bibliothèque, édition, page artiste, battle), deux
  playlists auto non modifiables à la main.
- **Exclusion** (édition, sélection, liste « Hors durée ») et **bilan** de chaque file
  (fin ou arrêt), onglets « Exclus » et « Bilan » de la liste du téléchargement.
- **Suggestions de titre** : préfixe/suffixe artiste connu ou uploader, crochets de bruit
  (official video, HD, lyrics…), licences (CC-BY, No Copyright…), guillemets, hashtags de
  fin, « Prod by », featuring/remix (l'artiste est ajouté, ou change de rôle s'il est déjà
  là ; un nom « A, B » est découpé). Pas d'album/série/BO (impossible d'être sûr). Une ligne
  sous le titre (« Tout appliquer ») et une page : Appliquer / Cacher / Supprimer.
- **Mode sélection** (bibliothèque) : cases, Maj+clic, tout l'onglet / aucun, fenêtre
  « Actions… » : avis, playlist (ajouter/retirer), suggestions, insérer un texte (début,
  fin, après n caractères, avec exemple), image pour tous, pochette du mp3, exclure,
  supprimer du lecteur (les deux demandés deux fois, un seul rescan).
- **Paramètres** : aide au survol activable (`widget_help`).

### Phase 4.6 — Téléchargement par playlist, synchronisation, doublons (faite)
Liste avant téléchargement, durée min/max et refus, playlists de réception, lien adresse ↔
playlist (« Synchroniser », titres retirés), écran des doublons (métadonnées + son).

### Phase 4.5 — Playlists, classements personnalisés, battles d'artistes, images (faite)
- Catégories : **Tout confondu** (jugement libre, indépendant, catégorie principale, jamais
  tirée au hasard, exclue de TOTAL), Mélodie, Production (fusionnées en 4.26), Émotion, Rejouabilité,
  Nostalgie, puis (4.7) Meme material et Agression auditive (hors TOTAL et hors aléatoire),
  puis (4.21) les autres, réglables. Mêmes catégories pour les artistes.

### Phase 4 — Battle, Elo, tier list, leaderboard (faite)
- **Elo standard** : `E_a = 1 / (1 + 10^((R_b - R_a) / 400))`,
  `R_a' = R_a + K * (S_a - E_a)`, départ 1500, K = 40 pour les 10 premières battles d'un
  titre puis 20.
- **Classements** : un Elo **Tout confondu** indépendant (ex-GLOBAL), un Elo **par
  catégorie** (liste dans un tableau `const` facile à étendre), et une catégorie virtuelle
  **TOTAL** = somme des Elo de catégorie (calculée, pas stockée).
- **Scène BATTLE** : deux cartes (titre, artistes, Elo ; pas d'extrait, décision de l'auteur),
  choix de la catégorie + bouton **« catégorie aléatoire »** (jamais Tout confondu), bouton passer,
  flèches gauche/droite pour voter. K compté par musique et par catégorie. Paires tirées
  **au hasard** parmi les musiques présentes (depuis 4.12) ; bascule « Rencontres :
  équilibrées » (`battle_match`) : titres avec peu de battles d'abord, puis un adversaire
  parmi les Elo les plus proches (tous ceux à égalité avec le 3ᵉ).
- **Tier list** et **leaderboard** (Elo, battles, % de victoires, défilement) : voir
  phase 4.7 pour les tiers actuels et le classement de toutes les musiques. Accès depuis
  l'accueil et la bibliothèque.
- Toujours utiliser l'id **résolu** (`song_resolve`) : une fusion doit regrouper les Elo.
- Écrire `elo.tsv` (`song_id category rating battles wins`) et `battles.log` (rejouable).

### Phase 5 — Écran de statistiques (commencée en 4.9)
Fait : leaderboard par temps d'écoute (titres ou artistes = somme de leurs titres, tous
rôles ; artistes triés d'abord par somme des durées, 4.29), Général ou une playlist, écoutes et skips, Elo d'une catégorie à côté (classement
Général), tri au choix, recherche. Période « Du / au » : avec une date, seules les
écoutes de `listens.log` comptent (les seules datées) ; sans date, les compteurs (tout
l'historique, alias compris). Seules les musiques présentes sont listées.
À faire : albums, genres, historique, autres idées de l'auteur.

### Idées notées pour plus tard
- Biais de récence calculé : Elo des 30 premiers jours après l'ajout à la playlist comparé
  à l'Elo actuel, quand les battles couvriront plusieurs mois ; la valeur réglée à la main
  resterait prioritaire. Attention à la Lassitude, qui donne la même baisse : la séparer par
  la cause. Une baisse avec peu d'écoutes au début (`listens.log`) = surévaluée parce que
  nouvelle (récence) ; avec beaucoup d'écoutes (Obsession haute) = usée (lassitude, qui
  peut aussi venir des années après). Écarter aussi les baisses dues à l'Elo instable des
  10 premières battles (K = 40), à une playlist qui grossit et aux remises à zéro. Fidélité et Obsession pourraient aussi être mesurées dans
  `listens.log` (semaines avec écoute, plus forte semaine) quand il sera assez long.
- Reconnaissance audio (AcoustID / MusicBrainz) pour identifier automatiquement artiste et
  titre : demande Internet et des bibliothèques en plus.
- Onglets de playlists : défilement quand il y en a trop (ceux qui dépassent sont cachés).
- Page artiste accessible ailleurs que depuis l'édition d'une musique (pour l'image).
- Fusion d'artistes (les Elo d'artistes ne sont pas encore résolus).
- Retour éventuel sur Raspberry Pi 4.
- Doublons : afficher leur nombre dans le résumé d'un téléchargement (il faudrait lire le
  son avant) ; aujourd'hui un bouton ouvre l'écran limité aux nouveaux titres.

## Références
- Boucle à tick : `/home/ceh0s/EPITECH/tek1/G-ING/wolf3d/src/update/update_events.c`
- Placement par tableau de floats + atlas : `/home/ceh0s/EPITECH/tek1/G-ING/myworld/src/interface.c`
