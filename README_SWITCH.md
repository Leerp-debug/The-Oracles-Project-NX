# The Oracles Project NX (Nintendo Switch port)

[English](#english) | [Español](#español)

## English

Nintendo Switch homebrew port (devkitPro / libnx) of The Oracles Project, version 1.5.0.
Credits: port by Leerp, based on the work of thibautbus (The Oracles Project) and toniisound (The-Oracles-Project-NX). Licence: MIT, see `LICENSE`.

### What this port changes
- CPU overclock is **off** by default (the CPU stays at the clock the system or sys-clk sets).
- `sdmc:/` paths are treated as absolute, so ROM and patch paths are remembered between sessions.
- RetroAchievements through libcurl (`cacert.pem` must sit next to the `.nro`).
- Filters on the normal renderer: scanlines, CRT and LCD (masks), smooth, and xBR on the GPU (OpenGL ES 3, computed at half the screen resolution).
- System keyboard guard: it is not launched in applet mode (album); the launcher's own keyboard is used there.

### Known bugs and limits
- **HQ2x and OmniScale are hidden on Switch.** HQ2x cost about 13 ms per frame on the GPU even at half resolution, and its log stopped after a few seconds. OmniScale closes the game shortly after its first frame. The cause is not confirmed.
- **xBR only applies with the pixel camera** (`subpixel_camera=0`). With the smooth camera, the world is drawn without the filter.
- **xBR is heavier in its first ~10 seconds** of a session (about 11-13 ms drawing, then about 4 ms).
- **CRT and scanlines** showed about 10 ms of presentation time in some scenes. Not optimised yet.
- **Launching with arguments from a forwarder** (`--rom`, `--joined-rom`, `--patch`) did not start the game. Cause unconfirmed.
- **Achievements keyboard:** the system keyboard froze the first time it was used. The applet-mode guard is a guess at the cause and has **not been tested**.
- An old `settings.txt` with `filter=hq2x` or `filter=omniscale` starts without a filter.
- Performance without the overclock was only measured with the filters; without filters it feels fine, but it has not been measured.

### Build
`./build_switch.sh -DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON -DBUILD_TESTING=OFF` (MSYS2 + devkitPro). Nothing here has been tested beyond what is listed above.

## Español

Port homebrew para Nintendo Switch (devkitPro / libnx) de The Oracles Project, versión 1.5.0.
Créditos: port de Leerp, basado en el trabajo de thibautbus (The Oracles Project) y toniisound (The-Oracles-Project-NX). Licencia: MIT, ver `LICENSE`.

### Qué cambia este port
- El overclock de CPU está **apagado** por defecto (la CPU queda al reloj del sistema o de sys-clk).
- Las rutas `sdmc:/` cuentan como absolutas, así que las rutas de ROMs y parches se recuerdan entre sesiones.
- RetroAchievements con libcurl (`cacert.pem` debe estar junto al `.nro`).
- Filtros con el renderer normal: scanlines, CRT y LCD (máscaras), smooth, y xBR en la GPU (OpenGL ES 3, calculado a la mitad de la resolución de pantalla).
- Protección del teclado del sistema: no se lanza en modo applet (álbum); ahí se usa el teclado propio del launcher.

### Bugs conocidos y límites
- **HQ2x y OmniScale están ocultos en Switch.** HQ2x costaba unos 13 ms por fotograma en la GPU incluso a media resolución, y su log se cortaba a los pocos segundos. OmniScale cierra el juego poco después de su primer fotograma. La causa no está confirmada.
- **xBR solo se aplica con la cámara de píxel** (`subpixel_camera=0`). Con la cámara suave, el mundo se dibuja sin filtro.
- **xBR pesa más en los primeros ~10 segundos** de una sesión (unos 11-13 ms de dibujado, luego unos 4 ms).
- **CRT y scanlines** mostraron unos 10 ms de presentación en algunas escenas. Sin optimizar todavía.
- **Lanzar con argumentos desde un forwarder** (`--rom`, `--joined-rom`, `--patch`) no arrancaba el juego. Causa sin confirmar.
- **Teclado de Achievements:** el teclado del sistema se congeló la primera vez que se usó. La protección del modo applet es una suposición sobre la causa y **no está probada**.
- Un `settings.txt` antiguo con `filter=hq2x` o `filter=omniscale` arranca sin filtro.
- El rendimiento sin overclock solo se midió con los filtros; sin filtros se siente bien, pero no está medido.

### Compilar
`./build_switch.sh -DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON -DBUILD_TESTING=OFF` (MSYS2 + devkitPro). Nada de esto está probado más allá de lo indicado arriba.
