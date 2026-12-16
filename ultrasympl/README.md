# ULTRASYMPL

Polysynthé 8 voix à morphing d'ondes, inspiré de l'ASM Hydrasynth (moteur original, aucune donnée ASM), par **onceanquagh**.

![Écran OSC](images/ecran-osc.jpg)

> **État :** compilé et validé (SDK inMusic 1.2, simulation sur PC), mais **pas encore testé sur une vraie Force/MPC, Brick Pro ou RG35XX H**. Les images sont des montages du skin, pas des captures de l'appareil.

## Télécharger

| Machine | Fichier | Contenu |
|---|---|---|
| Akai Force / MPC (MPC OS ≥ 3.10.1) | [ULTRASYMPL-MPC-Force-v1.2.0.zip](downloads/ULTRASYMPL-MPC-Force-v1.2.0.zip) | plugin VST2 du SDK officiel inMusic 1.2, 100 presets en fichiers .xpl par dossier |
| Trimui Brick Pro (OS d'origine) | [ULTRASYMPL-Brick-Pro-v1.1.0.zip](downloads/ULTRASYMPL-Brick-Pro-v1.1.0.zip) | application native (arm64 + arm32) |
| Anbernic RG35XX H (Knulli) | [ULTRASYMPL-RG35XX-H-Knulli-v1.1.0.zip](downloads/ULTRASYMPL-RG35XX-H-Knulli-v1.1.0.zip) | application native (aarch64), dossier Ports |
| Manuel | [ULTRASYMPL-Manuel-MPC-Force.pdf](docs/ULTRASYMPL-Manuel-MPC-Force.pdf) | 9 pages, français |

Page de présentation : activer GitHub Pages (Settings › Pages › branche `main`, dossier `/ (root)`) ; elle sera servie depuis `index.html`.

## Contenu

- 8 voix · OSC 1 et OSC 2 à morphing d'ondes avec Mutants (FM, Sync, PWM, WavStack) · OSC 3 fixe, bruit, ring mod
- 2 filtres (LP/HP/BP, série ou parallèle, drive) · 2 LFO · 2 enveloppes ADSR
- **matrice de modulation 6 × 11** (LFO 1, LFO 2, Env 2, Velocity, Mod wheel, Key → oscillateurs, mutants, filtres, amp, drive)
- delay, reverb · 100 presets d'usine · (Brick / RG35XX H : 400 emplacements utilisateur, MIDI learn)

## Installation rapide sur Force / MPC

1. Décompresse le zip, copie le dossier `onceanquagh - VST - ULTRASYMPL` dans `VST2 Plugins` à la racine d'une clé USB, d'une carte SD ou du disque interne.
2. Preferences › Enhancements (Beta) : active « Enable Enhancements » et « External Plugin Support ».
3. Le plugin apparaît dans External Plugins et dans Sounds. Détails dans le manuel.

Brick Pro et RG35XX H : voir le `LISEZMOI.txt` dans chaque zip.

## Sources

Dossier [`source/`](source/) : moteur C++ (`ULTRASYMPL.cpp`), générateur de presets, skin MPC (`make_skin.py`, `ui.json`), application native (`native-app/`). Le plugin se construit avec le [SDK officiel inMusic](https://github.com/inmusic-software/mpc-plugin-builder-sdk) (version 1.2).

## Licence

MIT, voir [LICENSE](LICENSE).
