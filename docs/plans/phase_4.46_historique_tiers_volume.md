# Phase 4.46 — `Features_and_bugs.md` du 2026-12-09 (deuxième liste)

Choix de l'auteur : historique = VRS sans oubli, peak = meilleur VRS atteint ; tiers en
bandes du classement ; égalisation comme YouTube (−14 LUFS, baisse seulement).
Un commit par point.

1. **Classements historique et peak** (`vrs.c` : `vrs_span_t`, `vrs_build_span`,
   `vrs_window` ; `vrs_peak.c`) : historique = tous les tournois finis comptés en plein ;
   peak = VRS rebâti après chaque tournoi, du premier au dernier, meilleurs points et
   meilleure place gardés avec le tournoi. Écran « Classement VRS » : VRS / Mixte /
   Historique / Peak.
2. **Tier D et bandes** (`tournament_tier.c`) : chaque tier vise une bande du
   classement en % (S 0-10, A 5-25, B 15-45, C 35-70, D 60-100), élargie autour de son
   centre si elle tient moins de 1,25 × N joueurs ; tirage pondéré sans remise (poids 1
   dans la bande, décroissance exponentielle au-dessus et en dessous). Classement par le
   VRS quand le joueur y est, sinon par l'Elo.
3. **Volume** : courbe en dB (0 = muet, 100 = 0 dB, 50 dB de plage), ancienne valeur
   convertie une fois ; barre de volume commune (icône muet + curseur) dans la barre de
   lecture, « En écoute », la battle et les doublons.
4. **Égalisation** : intensité intégrée (LUFS) mesurée par `ffmpeg -af ebur128` en tâche
   de fond (un processus à la fois, comme yt-dlp), gardée par empreinte dans
   `loudness.tsv` ; un titre au-dessus de −14 LUFS est baissé jusqu'à −14 (lecteur et
   écoutes de la battle / des doublons).
