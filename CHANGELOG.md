# Changelog / Registro de cambios

## 1.5.0-leerp (Switch)

### English
- CPU overclock off by default (the CPU stays at the system or sys-clk clock).
- `sdmc:/` paths are treated as absolute: ROM and patch paths are remembered between sessions.
- RetroAchievements through libcurl (`cacert.pem` next to the `.nro`).
- Filters on the normal renderer: scanlines, CRT, LCD, smooth; xBR on the GPU (OpenGL ES 3) at half resolution.
- HQ2x and OmniScale disabled on Switch (see issues).
- System keyboard guard in applet mode (untested).
- `stats:` lines in the log every 120 frames.
- Author field in the .nro: Leerp / Nintendo / thibautbus / toniisound (port).
- Bilingual README with known bugs.

### Español
- Overclock de CPU apagado por defecto (la CPU queda al reloj del sistema o de sys-clk).
- Las rutas `sdmc:/` cuentan como absolutas: se recuerdan las rutas de ROMs y parches entre sesiones.
- RetroAchievements con libcurl (`cacert.pem` junto al `.nro`).
- Filtros con el renderer normal: scanlines, CRT, LCD, smooth; xBR en la GPU (OpenGL ES 3) a media resolución.
- HQ2x y OmniScale desactivados en Switch (ver issues).
- Protección del teclado del sistema en modo applet (sin probar).
- Líneas `stats:` en el log cada 120 fotogramas.
- Campo de autor del .nro: Leerp / Nintendo / thibautbus / toniisound (port).
- README bilingüe con los bugs conocidos.
