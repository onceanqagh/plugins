# lesbroof

**Synthé à tables d'ondes** pour Akai MPC et Force, et **expandeur 16 parties** pour consoles Anbernic RG35XX H et Trimui Brick Pro, par **onceanquagh**. Inspiré du Waldorf Blofeld.

![La page OSC](img/panel_0.jpg)

- 3 oscillateurs à tables d'ondes (Harmo, Saw-Sqr, PWM, Formant, Sync, Bell, Tri-Sine), bruit, ring mod
- 2 filtres (LP, BP, HP en 12 ou 24 dB, notch) en série ou en parallèle, drive, suivi de clavier
- 2 enveloppes dessinées sur l'écran, 2 LFO, drive, chorus, delay, reverb
- Façade de 4 pages en grilles 4 × 4, rangées comme les 16 Q-Links
- 3072 sons (Factory 2012, Factory 2008, Easter Sounds) classés par catégorie dans le navigateur de presets de la MPC

**Télécharger :** [lesbroof-0.7.0-mpc.zip](lesbroof-0.7.0-mpc.zip) · **Manuel :** [lesbroof-manuel.pdf](lesbroof-manuel.pdf) · **Consoles :** [lesbroof-consoles-0.7.0.zip](lesbroof-consoles-0.7.0.zip)

## Installer sur MPC / Force

1. MPC OS 3.10.1 ou plus récent. Dans *Preferences → Enhancements (Beta)*, active **Enable Enhancements** puis **External Plugin Support**.
2. Dézippe `lesbroof-0.7.0-mpc.zip`.
3. Copie le dossier `onceanquagh - VST - Lesbroof` dans un dossier nommé exactement `VST2 Plugins`, à la racine d'une clé USB, d'une carte SD ou du disque interne.
4. Redémarre la machine : lesbroof apparaît dans *External Plugins*.

## Consoles

- **RG35XX H (Knulli)** : contenu de `knulli/ports/` dans `roms/ports/`, puis Ports → Lesbroof.
- **Trimui Brick Pro** : `trimui/Apps/Lesbroof` et `Lesbroof8ms` dans `/mnt/SDCARD/Apps/`.

16 parties sur les canaux MIDI 1 à 16, Program Change et Bank Select, clavier USB ou ordinateur en USB (SYST → Expandeur USB).

Version 0.7 : pas encore testée sur du matériel réel.

---

Projet indépendant inspiré du Blofeld, sans affiliation avec Waldorf. Blofeld est une marque de Waldorf Music ; MPC et Force sont des marques d'inMusic. Police Titillium Web sous licence SIL OFL (`fonts/`). Le logo est une image.
