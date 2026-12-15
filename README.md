# The Oracles Project NX

[English](#english) | [Español](#español)

## English

A Nintendo Switch homebrew port (`.nro`) of [The Oracles Project](https://github.com/thibautbus/top) by
**thibautbus**: a faithful, moddable port of **Oracle of Ages** and **Oracle of Seasons**. Your own ROM runs
unmodified in an emulator core (mGBA's, or SameBoy), and a native host around it presents the game:

- **Faithful** (160×144) or **Enhanced**: a widescreen view with the neighbouring rooms, a smooth camera and the status bar in a band of its own
- **Languages**: Spanish, French, German, Italian and European English, taken from your European ROM
- **Gameplay options**: continuous transitions, item hotkeys, hold-to-swim and a drawn-back view
- **Lua mods** and **fan games** (Gifts of Kinomi, Moonrise Regalia, Temple of Seasons) from their BPS patches
- Save states, remappable controls, full screen in handheld (720p) and docked (1080p)
- **RetroAchievements**, and screen filters (see below)

> **No game files are included.** You need your own Oracle of Ages / Oracle of Seasons (US) ROMs. This project is not
> affiliated with or endorsed by Nintendo.

### Version 1.6.0

Based on **The Oracles Project v1.6.0** by thibautbus ([upstream](https://github.com/thibautbus/top)). This port merges it with the Switch changes listed below, which are all kept.

**Changes in this port**

- **Saves folder on Switch.** The system folder dialog does not exist on Switch, so **Choose…** uses the fixed folder `sdmc:/switch/the-oracles-project-nx/saves` (created if missing). **Default** goes back to keeping each save next to its ROM. As upstream does, the save, its save state and the mod files are copied to the folder; replaced files go to `Backups` and a newer copy is never overwritten.
- **`settings.txt` on Switch.** libnx's `rename` does not replace an existing file, so the old `settings.txt` is moved aside, the new one is put in place, and the old one is restored if that fails.
- **Update notice.** The check now reads the releases of this repository (`Leerp-debug/The-Oracles-Project-NX`) instead of upstream. It shows on the home screen; on Switch pressing it shows the release address, since there is no browser. For it to appear, the release tag must be a plain `vX.Y.Z`, the release must not be marked as pre-release, `version` in `config/version.json` must match the tag when building, and `cacert.pem` must be next to the `.nro`.
- **Version** shown by the `.nro` and the launcher: 1.6.0.

**New in upstream v1.6.0** (see `README-original.md` and the [upstream repository](https://github.com/thibautbus/top) for the full list)

- Cartridge › Editions: Brazilian Portuguese, Simplified Chinese, Traditional Chinese and Korean.
- Cartridge › Advance Shop; Settings › Saves folder; Display › Panels (colour, layout, opacity, size, corner).
- Turbo: hold R3 (or Tab on a keyboard) for double speed; set in Controls › In game › Turbo.
- Display › Picture: Flashes › Soft, Unvisited rooms › Visited, Screen edge.
- `--play` to start a game directly; cleaner sound with SameBoy in Accurate mode.

### What this version changes

- **CPU overclock is off.** The port no longer asks for 1785 MHz; the CPU stays at the clock the system or sys-clk sets. The CMake option `ORACLES_SWITCH_OVERCLOCK` still exists, but `launcher/switch_clock.c` forces it off.
- **`sdmc:/` paths count as absolute**, so the ROM and patch paths in `settings.txt` are remembered between sessions.
- **RetroAchievements** through libcurl. `cacert.pem` must sit next to the `.nro`.
- **Filters** (Display → Filter): scanlines, CRT and LCD (masks over the normal renderer), smooth, and **xBR** on the GPU (OpenGL ES 3, computed at half the screen resolution). HQ2x and OmniScale are shown greyed out and cannot be chosen (see bugs).
- **System keyboard guard:** it is not launched in applet mode (album); the launcher's own keyboard is used there.
- **Log:** every 120 frames the log gets a `stats:` line with the time of each stage and the process memory.
- **Update check** (Settings → Update check): at launch the port asks GitHub for the latest release of `Leerp-debug/The-Oracles-Project-NX` (not upstream's) and shows a notice when it is newer. It needs `cacert.pem` next to the `.nro`. For maintainers: the release tag must be a plain `vX.Y.Z` (a tag like `v1.6.0-leerp` is read as a pre-release and ignored), the release must not be marked pre-release, and `version` in `config/version.json` must be raised to the same number before building it. Only builds that already include this check will notice later releases.

### Known bugs and limits

- **HQ2x and OmniScale are disabled on Switch.** HQ2x cost about 13 ms per frame on the GPU even at half resolution, and its log stopped after a few seconds. OmniScale closes the game shortly after its first frame. The cause of either is not confirmed.
- **xBR only applies with the pixel camera** (`subpixel_camera=0`, the default here). With the smooth camera the world is drawn without the filter.
- **xBR is heavier in the first ~10 seconds** of a session (about 11-13 ms drawing, then about 4 ms).
- **CRT and scanlines** showed about 10 ms of presentation time in some scenes. Not optimised yet.
- **Launching with arguments from a forwarder** (`--rom`, `--joined-rom`, `--patch`) did not start the game. Cause unconfirmed.
- **Achievements keyboard:** the system keyboard froze the first time it was used. The applet-mode guard is a guess at the cause and has **not been tested**.
- An old `settings.txt` with `filter=hq2x` or `filter=omniscale` starts without a filter.
- Performance without the overclock was measured only with the filters. Without filters it feels fine, but it has not been measured.

### Credits

- **[Leerp](https://github.com/Leerp-debug)**: this version of the Switch port (overclock off, paths, RetroAchievements, filters, keyboard guard).
- **[toniisound](https://github.com/toniisound)**: the original Nintendo Switch port this version is based on.
- **[thibautbus](https://github.com/thibautbus)** and contributors: [The Oracles Project](https://github.com/thibautbus/top), its launcher, the Enhanced view, languages, mods and fan-game support. All the real work is theirs.
- **[Stewmath](https://github.com/Stewmath)** and contributors: [oracles-disasm](https://github.com/Stewmath/oracles-disasm), the disassembly the port's tables come from.
- **[mGBA](https://mgba.io)** (Vicki Pfau and contributors) and **[SameBoy](https://sameboy.github.io)** (Lior Halphon): the emulator cores.
- **[devkitPro](https://devkitpro.org)**: devkitA64, libnx and the Switch branch of **[SDL](https://libsdl.org)** 3.
- **[Lua](https://www.lua.org)**: the mods' runtime.
- xBR: Hyllian; HQ2x and OmniScale: SameBoy's shaders (MIT, in `launcher/shaders/`).
- The fan games' authors: ZerotoKoops, Stewmath, Gamma and Ralfaro (Gifts of Kinomi), PontiusStone (Moonrise Regalia), Jay and Ralfaro (Temple of Seasons).

### License

MIT, the same as The Oracles Project. See [LICENSE](LICENSE). The bundled libraries keep their own licences. The upstream README is kept as [README-original.md](README-original.md).

### Technical overview

The Switch build is the upstream launcher with a libnx target. SDL 3 is built from source (devkitPro's `switch-sdl-3.4` branch) and draws through EGL / OpenGL ES 2 (switch-mesa); the GPU filters use an OpenGL ES 3 context beside SDL's renderer. The launcher runs on a thread with an 8 MiB stack, and the neighbours' workers are pinned to cores 1 and 2 while the game runs on core 0. Instead of a file dialog, the app finds your ROMs and patches on the SD card by their SHA-1.

### Building (WSL, Linux or MSYS2 with devkitPro)

```
sudo dkp-pacman -S --needed switch-dev switch-cmake switch-pkg-config switch-mesa switch-libdrm_nouveau switch-curl
git clone -b switch-update https://github.com/Leerp-debug/The-Oracles-Project-NX.git
cd The-Oracles-Project-NX
./build_switch.sh -DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON -DBUILD_TESTING=OFF -DORACLES_RETROACHIEVEMENTS=ON
```

The result is `build-switch/the-oracles-project-nx.nro`. The first build downloads and compiles SDL 3. For RetroAchievements, put `cacert.pem` (`launcher/switch/cacert.pem` in the source, if present) next to the `.nro`. Other `switch-*` packages may be needed if the build asks for them.

| Option | Effect |
| --- | --- |
| `-DORACLES_DEFAULT_CORE=sameboy` | SameBoy, the accurate core, by default instead of mGBA |
| `-DORACLES_RETROACHIEVEMENTS=ON` | RetroAchievements support |

### Installing

Copy the `.nro` and your ROMs to the SD card:

```
sdmc:/switch/the-oracles-project-nx/
├── the-oracles-project-nx.nro
├── cacert.pem                           for RetroAchievements
├── roms/
│   ├── Oracle of Ages (USA).gbc         required to play Ages
│   ├── Oracle of Seasons (USA).gbc      required to play Seasons
│   ├── Oracle of Ages (Europe).gbc      optional, for the languages
│   └── Oracle of Seasons (Europe).gbc   optional, for the languages
├── patches/                             optional, the fan games' .bps patches
└── mods/                                optional, Lua mods, one folder each
```

- Any file name works: files are recognised by their SHA-1. A `.gbc` or a `.zip` holding one.
- The game always runs from the **US** ROM; a European ROM only provides the texts of the other languages.

| File | SHA-1 |
| --- | --- |
| Oracle of Ages (US) | `880374fb978b18af4aa529e2e32f7ffb4d7dd2f4` |
| Oracle of Seasons (US) | `ba1268290fb2b1b70505d2d7b5825fc8a4816a4b` |
| Oracle of Ages (EU) | `9f2dff3c46406839f839a8d535353dfc1e3e8670` |
| Oracle of Seasons (EU) | `360b9408e569ba826212eac1ebea1b09573cb48c` |
| Gifts of Kinomi 1.1.2 patch | `bb0837fd2c62a8b3ea05da22ed6049ab57cfa1e2` |
| Moonrise Regalia 1.0.6 patch | `fcef50de31ce3e57d3e23cd846c0749e42098e08` |
| Temple of Seasons 1.073 patch | `0646e0a8fd6830198e453fdfeeea4a0a7c01cdf4` |

At start the app assigns every file it recognises; **Choose ROM** on a game's page looks again. Saves and save states go beside the ROM, in `roms/` (or in the Saves folder, if you set one). `settings.txt`, the language packs and the logs (`the-oracles-project-nx.log`, `steps.log`) are in `sdmc:/switch/the-oracles-project-nx/`.

With both ROMs of a game in `roms/`, open its page, then **Cartridge → Language**, and choose a language.

### Default controls

| Button | Action |
| --- | --- |
| D-pad / left stick | Move |
| A / B | A / B (in menus: select / back) |
| + / − | Start / Select |
| Left stick click | Pause menu |
| HOME | System menu |

Everything can be remapped in Controls. See [docs/PLAYING.md](docs/PLAYING.md) for the options and the item hotkeys.

### Performance

- **Display → Quality** sets the view, the core and the neighbour workers together. Try **Low** if it runs slowly.
- **View**: Near (256×144) is the lightest, Far (480×270) the heaviest.
- **Core**: Fast (mGBA) is much lighter than Accurate (SameBoy).
- **Profile → Faithful** shows the original 160×144 picture and needs no neighbour workers.
- `ghosts=1` in `settings.txt` uses one neighbour worker instead of two (fewer CPU cores busy; neighbouring rooms fill more slowly after a warp). Not measured on this version.

### Changes from The Oracles Project

- `CMakeLists.txt`, `third_party/CMakeLists.txt`: the Switch build.
- `launcher/CMakeLists.txt`, `launcher/switch/icon.jpg`: the `.nro` with its icon and `.nacp` (title, author, version 1.6.0); libcurl and extra link options.
- `launcher/main.c`, `launcher/switch_clock.c`: the launcher thread; the CPU clock left unchanged.
- `launcher/settings.c`: `sdmc:` paths count as absolute; whole-pixel camera by default.
- `launcher/switch_mask.c`: scanlines, CRT and LCD masks.
- `launcher/switch_gpu.c`, `launcher/switch_scale.c`: xBR on the GPU (OpenGL ES 3) and its CPU fallback.
- `launcher/sdl_filter.c`, `launcher/sdl_filter.h`, `launcher/sdl_present.c`: filter selection and drawing hooks, `stats:` log.
- `launcher/update_fetch.c`, RetroAchievements files: HTTPS and login on Switch.
- `launcher/home_games.c`, `launcher/file_dialog.c`, `launcher/sdl_backend.c`, `launcher/session.c`, `launcher/home_choices.c`, `engine/ghost/ghost.c`: from the original NX port (SD card search, window, workers on cores 1 and 2).
- `launcher/switch/sdl-switch-audio.patch`: a fix to the Switch SDL's audio driver, plus the keyboard guard.

## Español

Port homebrew (`.nro`) para Nintendo Switch de [The Oracles Project](https://github.com/thibautbus/top) de
**thibautbus**: un port fiel y modificable de **Oracle of Ages** y **Oracle of Seasons**. Tu propia ROM se ejecuta
sin modificar en un núcleo de emulación (el de mGBA o SameBoy), y un host nativo alrededor presenta el juego:

- **Faithful** (160×144) o **Enhanced**: vista panorámica con las salas vecinas, cámara suave y la barra de estado en una banda propia
- **Idiomas**: español, francés, alemán, italiano e inglés europeo, tomados de tu ROM europea
- **Opciones de juego**: transiciones continuas, atajos de objetos, nadar manteniendo y una vista más alejada
- **Mods en Lua** y **juegos de fans** (Gifts of Kinomi, Moonrise Regalia, Temple of Seasons) desde sus parches BPS
- Estados guardados, controles reasignables, pantalla completa en portátil (720p) y en dock (1080p)
- **RetroAchievements** y filtros de pantalla (ver abajo)

> **No se incluyen archivos del juego.** Necesitas tus propias ROMs (US) de Oracle of Ages / Oracle of Seasons. Este
> proyecto no está afiliado ni respaldado por Nintendo.

### Versión 1.6.0

Basada en **The Oracles Project v1.6.0** de thibautbus ([original](https://github.com/thibautbus/top)). Este port la fusiona con los cambios de Switch que figuran más abajo, que se conservan todos.

**Cambios en este port**

- **Saves folder en Switch.** En Switch no existe el diálogo de carpetas del sistema, así que **Choose…** usa la carpeta fija `sdmc:/switch/the-oracles-project-nx/saves` (se crea si no existe). **Default** vuelve a guardar cada save junto a su ROM. Como en el original, el save, su savestate y los archivos de mods se copian a la carpeta; lo que se reemplaza va a `Backups` y nunca se sobrescribe una copia más nueva.
- **`settings.txt` en Switch.** El `rename` de libnx no reemplaza un archivo que ya existe, así que el `settings.txt` viejo se aparta, se pone el nuevo y se restaura el viejo si algo falla.
- **Aviso de actualización.** La consulta ahora lee las releases de este repositorio (`Leerp-debug/The-Oracles-Project-NX`) en vez de las del original. Aparece en la pantalla de inicio; en Switch, al pulsarlo muestra la dirección de la release, porque no hay navegador. Para que aparezca, el tag de la release debe ser un `vX.Y.Z` simple, la release no debe estar marcada como pre-release, `version` en `config/version.json` debe coincidir con el tag al compilar, y `cacert.pem` debe estar junto al `.nro`.
- **Versión** que muestran el `.nro` y el launcher: 1.6.0.

**Novedades del original v1.6.0** (lista completa en `README-original.md` y en el [repositorio original](https://github.com/thibautbus/top))

- Cartridge › Editions: portugués de Brasil, chino simplificado, chino tradicional y coreano.
- Cartridge › Advance Shop; Settings › Saves folder; Display › Panels (color, disposición, opacidad, tamaño, esquina).
- Turbo: mantén R3 (o Tab con teclado) para ir al doble de velocidad; se configura en Controls › In game › Turbo.
- Display › Picture: Flashes › Soft, Unvisited rooms › Visited, Screen edge.
- `--play` para arrancar un juego directamente; sonido más limpio con SameBoy en modo Accurate.

### Qué cambia esta versión

- **El overclock de CPU está apagado.** El port ya no pide 1785 MHz; la CPU queda al reloj que fije el sistema o sys-clk. La opción de CMake `ORACLES_SWITCH_OVERCLOCK` sigue existiendo, pero `launcher/switch_clock.c` la fuerza a apagado.
- **Las rutas `sdmc:/` cuentan como absolutas**, así que las rutas de ROMs y parches de `settings.txt` se recuerdan entre sesiones.
- **RetroAchievements** con libcurl. `cacert.pem` debe estar junto al `.nro`.
- **Filtros** (Display → Filter): scanlines, CRT y LCD (máscaras sobre el renderer normal), smooth, y **xBR** en la GPU (OpenGL ES 3, calculado a la mitad de la resolución de pantalla). HQ2x y OmniScale aparecen atenuados y no se pueden elegir (ver bugs).
- **Protección del teclado del sistema:** no se lanza en modo applet (álbum); ahí se usa el teclado propio del launcher.
- **Log:** cada 120 fotogramas escribe una línea `stats:` con el tiempo de cada etapa y la memoria del proceso.
- **Aviso de actualización** (Ajustes → Update check): al arrancar, el port consulta en GitHub la última release de `Leerp-debug/The-Oracles-Project-NX` (no la de upstream) y muestra un aviso si es más nueva. Necesita `cacert.pem` junto al `.nro`. Para quien publica: el tag de la release debe ser un `vX.Y.Z` simple (uno como `v1.6.0-leerp` se lee como pre-release y se ignora), la release no debe estar marcada como pre-release, y `version` en `config/version.json` debe subirse al mismo número antes de compilarla. Solo las versiones que ya incluyen este aviso detectarán releases posteriores.

### Bugs conocidos y límites

- **HQ2x y OmniScale están desactivados en Switch.** HQ2x costaba unos 13 ms por fotograma en la GPU incluso a media resolución, y su log se cortaba a los pocos segundos. OmniScale cierra el juego poco después de su primer fotograma. La causa de ninguno está confirmada.
- **xBR solo se aplica con la cámara de píxel** (`subpixel_camera=0`, el valor por defecto aquí). Con la cámara suave, el mundo se dibuja sin filtro.
- **xBR pesa más en los primeros ~10 segundos** de una sesión (unos 11-13 ms de dibujado, luego unos 4 ms).
- **CRT y scanlines** mostraron unos 10 ms de presentación en algunas escenas. Sin optimizar todavía.
- **Lanzar con argumentos desde un forwarder** (`--rom`, `--joined-rom`, `--patch`) no arrancaba el juego. Causa sin confirmar.
- **Teclado de Achievements:** el teclado del sistema se congeló la primera vez que se usó. La protección del modo applet es una suposición sobre la causa y **no está probada**.
- Un `settings.txt` antiguo con `filter=hq2x` o `filter=omniscale` arranca sin filtro.
- El rendimiento sin overclock solo se midió con los filtros. Sin filtros se siente bien, pero no está medido.

### Créditos

- **[Leerp](https://github.com/Leerp-debug)**: esta versión del port para Switch (overclock apagado, rutas, RetroAchievements, filtros, protección del teclado).
- **[toniisound](https://github.com/toniisound)**: el port original para Nintendo Switch en el que se basa esta versión.
- **[thibautbus](https://github.com/thibautbus)** y colaboradores: [The Oracles Project](https://github.com/thibautbus/top), su launcher, la vista Enhanced, los idiomas, los mods y el soporte de juegos de fans. Todo el trabajo de fondo es suyo.
- **[Stewmath](https://github.com/Stewmath)** y colaboradores: [oracles-disasm](https://github.com/Stewmath/oracles-disasm), el desensamblado de donde salen las tablas del port.
- **[mGBA](https://mgba.io)** (Vicki Pfau y colaboradores) y **[SameBoy](https://sameboy.github.io)** (Lior Halphon): los núcleos de emulación.
- **[devkitPro](https://devkitpro.org)**: devkitA64, libnx y la rama para Switch de **[SDL](https://libsdl.org)** 3.
- **[Lua](https://www.lua.org)**: el entorno de los mods.
- xBR: Hyllian; HQ2x y OmniScale: shaders de SameBoy (MIT, en `launcher/shaders/`).
- Autores de los juegos de fans: ZerotoKoops, Stewmath, Gamma y Ralfaro (Gifts of Kinomi), PontiusStone (Moonrise Regalia), Jay y Ralfaro (Temple of Seasons).

### Licencia

MIT, igual que The Oracles Project. Ver [LICENSE](LICENSE). Las librerías incluidas conservan sus propias licencias. El README original está en [README-original.md](README-original.md).

### Resumen técnico

La versión para Switch es el launcher original con un objetivo libnx. SDL 3 se compila desde fuente (rama `switch-sdl-3.4` de devkitPro) y dibuja con EGL / OpenGL ES 2 (switch-mesa); los filtros de GPU usan un contexto OpenGL ES 3 junto al renderer de SDL. El launcher corre en un hilo con 8 MiB de pila, y los trabajadores de los vecinos van fijados a los núcleos 1 y 2 mientras el juego corre en el 0. En lugar de un diálogo de archivos, la app encuentra tus ROMs y parches en la SD por su SHA-1.

### Compilar (WSL, Linux o MSYS2 con devkitPro)

```
sudo dkp-pacman -S --needed switch-dev switch-cmake switch-pkg-config switch-mesa switch-libdrm_nouveau switch-curl
git clone -b switch-update https://github.com/Leerp-debug/The-Oracles-Project-NX.git
cd The-Oracles-Project-NX
./build_switch.sh -DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON -DBUILD_TESTING=OFF -DORACLES_RETROACHIEVEMENTS=ON
```

El resultado es `build-switch/the-oracles-project-nx.nro`. La primera compilación descarga y compila SDL 3. Para RetroAchievements, pon `cacert.pem` (`launcher/switch/cacert.pem` en el código fuente, si existe) junto al `.nro`. Pueden hacer falta otros paquetes `switch-*` si la compilación los pide.

| Opción | Efecto |
| --- | --- |
| `-DORACLES_DEFAULT_CORE=sameboy` | SameBoy, el núcleo preciso, por defecto en vez de mGBA |
| `-DORACLES_RETROACHIEVEMENTS=ON` | Soporte de RetroAchievements |

### Instalación

Copia el `.nro` y tus ROMs a la tarjeta SD:

```
sdmc:/switch/the-oracles-project-nx/
├── the-oracles-project-nx.nro
├── cacert.pem                           para RetroAchievements
├── roms/
│   ├── Oracle of Ages (USA).gbc         necesaria para jugar Ages
│   ├── Oracle of Seasons (USA).gbc      necesaria para jugar Seasons
│   ├── Oracle of Ages (Europe).gbc      opcional, para los idiomas
│   └── Oracle of Seasons (Europe).gbc   opcional, para los idiomas
├── patches/                             opcional, parches .bps de los juegos de fans
└── mods/                                opcional, mods en Lua, una carpeta cada uno
```

- Vale cualquier nombre de archivo: se reconocen por su SHA-1. Un `.gbc` o un `.zip` que lo contenga.
- El juego siempre se ejecuta desde la ROM **US**; una ROM europea solo aporta los textos de otros idiomas.
- Los SHA-1 son los de la tabla de arriba.

Al arrancar, la app asigna cada archivo que reconoce; **Choose ROM** en la página de un juego vuelve a buscar. Los guardados y estados van junto a la ROM, en `roms/` (o en la carpeta Saves folder, si la configuras). `settings.txt`, los paquetes de idioma y los logs (`the-oracles-project-nx.log`, `steps.log`) están en `sdmc:/switch/the-oracles-project-nx/`.

Con las dos ROMs de un juego en `roms/`, abre su página, luego **Cartridge → Language** y elige un idioma.

### Controles por defecto

| Botón | Acción |
| --- | --- |
| Cruceta / stick izquierdo | Mover |
| A / B | A / B (en menús: aceptar / volver) |
| + / − | Start / Select |
| Click del stick izquierdo | Menú de pausa |
| HOME | Menú del sistema |

Todo se puede reasignar en Controls. Ver [docs/PLAYING.md](docs/PLAYING.md) para las opciones y los atajos de objetos.

### Rendimiento

- **Display → Quality** ajusta juntos la vista, el núcleo y los trabajadores de vecinos. Prueba **Low** si va lento.
- **View**: Near (256×144) es la más ligera, Far (480×270) la más pesada.
- **Core**: Fast (mGBA) es mucho más ligero que Accurate (SameBoy).
- **Profile → Faithful** muestra la imagen original 160×144 y no necesita trabajadores de vecinos.
- `ghosts=1` en `settings.txt` usa un trabajador de vecinos en vez de dos (menos núcleos de CPU ocupados; las salas vecinas se llenan más despacio tras un warp). No medido en esta versión.

### Cambios respecto a The Oracles Project

- `CMakeLists.txt`, `third_party/CMakeLists.txt`: la compilación para Switch.
- `launcher/CMakeLists.txt`, `launcher/switch/icon.jpg`: el `.nro` con su icono y `.nacp` (título, autor, versión 1.6.0); libcurl y opciones de enlace extra.
- `launcher/main.c`, `launcher/switch_clock.c`: el hilo del launcher; el reloj de CPU sin cambiar.
- `launcher/settings.c`: las rutas `sdmc:` cuentan como absolutas; cámara de píxel entero por defecto.
- `launcher/switch_mask.c`: máscaras de scanlines, CRT y LCD.
- `launcher/switch_gpu.c`, `launcher/switch_scale.c`: xBR en la GPU (OpenGL ES 3) y su respaldo en CPU.
- `launcher/sdl_filter.c`, `launcher/sdl_filter.h`, `launcher/sdl_present.c`: selección de filtros y enganches de dibujado, log `stats:`.
- `launcher/update_fetch.c` y archivos de RetroAchievements: HTTPS e inicio de sesión en Switch.
- `launcher/home_games.c`, `launcher/file_dialog.c`, `launcher/sdl_backend.c`, `launcher/session.c`, `launcher/home_choices.c`, `engine/ghost/ghost.c`: del port NX original (búsqueda en la SD, ventana, trabajadores en los núcleos 1 y 2).
- `launcher/switch/sdl-switch-audio.patch`: arreglo del driver de audio de SDL para Switch, más la protección del teclado.

