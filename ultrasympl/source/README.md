# Sources ULTRASYMPL

## mpc-plugin/ — plugin MPC / Force
Dossier à placer dans `plugins/ULTRASYMPL/` du SDK [inmusic-software/mpc-plugin-builder-sdk](https://github.com/inmusic-software/mpc-plugin-builder-sdk) (v1.2) :

- `ULTRASYMPL.cpp`, `ultrasympl_presets.inc` → `plugins/ULTRASYMPL/src/`
- `plugin.json`, `ui.json`, `make_skin.py`, `browser_images/` → `plugins/ULTRASYMPL/`
- `gen_presets.py` (+ `names.json`, `vol.json`) : génère `ultrasympl_presets.inc` (100 presets) ; adapter les chemins en tête de script.

Puis, depuis la racine du SDK :

    python3 tools/build.py plugins/ULTRASYMPL      # une première fois, pour créer build/params.json
    python3 -I plugins/ULTRASYMPL/make_skin.py     # génère les images et TUI.json (Pillow, numpy)
    python3 tools/build.py plugins/ULTRASYMPL
    python3 tools/validate.py plugins/ULTRASYMPL
    python3 tools/package.py plugins/ULTRASYMPL

## native-app/ — Brick Pro et RG35XX H
Application SDL2 sans dépendance (SDL chargé par `dlopen`) qui inclut le moteur `ULTRASYMPL.cpp` :

- `mk.py` assemble `app1.inc … app4.inc` en un seul `ultrasympl_brick.cpp` (adapter les chemins) ;
- `gen_font.py` génère la police bitmap embarquée ;
- compilation croisée avec Zig, par exemple `zig c++ -target aarch64-linux-gnu.2.23 -O2 -std=c++17 -I <sdk>/framework -I <sdl2>/include ultrasympl_brick.cpp -ldl -lpthread -o ultrasympl_arm64` ;
- la version RG35XX H n'est pas un fork : fenêtre 640×480 (`SDL_WINDOW_FULLSCREEN_DESKTOP`, texture réduite depuis 1024×768) et MENU maintenu = fn, à régler dans `app4.inc` (création de la fenêtre) et `app2.inc` (lecture des boutons).
