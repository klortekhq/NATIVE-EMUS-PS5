<h1 align="center">NATIVE-EMUS-PS5</h1>

<p align="center">
  <strong>Ecosistema Nativo Multiemulador para PlayStation 5 · Runtime compartido <code>ps5rt</code> + <code>corehost</code> · Estantería Multi-Core con Aislamiento de Símbolos · Prioridad Sin BIOS / HLE Libre</strong><br>
  <a href="README.md">Read in English</a> ·
  <a href="docs/ARCHITECTURE.md">Arquitectura</a> ·
  <a href="docs/COMPLETE-SYSTEM-MATRIX.md">Matriz de Sistemas</a> ·
  <a href="docs/BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md">Estrategia Sin BIOS</a> ·
  <a href="docs/NATIVE-PS5-EMULATOR-SURVEY.md">Análisis de Emuladores PS5</a> ·
  <a href="docs/PC-EMULATOR-AND-FORK-WATCH.md">Watch PC/Forks/Recomp</a> ·
  <a href="docs/STATUS.md">Estado</a> ·
  <a href="ACKNOWLEDGMENTS.md">Agradecimientos</a>
</p>

---

**NATIVE-EMUS-PS5** es un proyecto propio de ingeniería de **KLØRTEK** que lleva
núcleos de emulación directamente al hardware de PlayStation 5 como **código
nativo x86-64 al 100 %**, sobre una capa de plataforma compartida (`ps5rt` +
`corehost`), una interfaz de biblioteca unificada (`frontend/`) con aislamiento
estático de símbolos, empaquetado `.exfat` de 64 KiB verificable y arnés QA
aislado para consola.

> **Regla base:** sin wrappers de Windows/Linux/Wine/VM como arquitectura, sin
> incluir BIOS, firmware, claves ni ROMs con copyright, y reportando siempre solo
> lo verificado con evidencia real.

## Puntos clave

- **Runtime nativo compartido (`runtime/`, `corehost/`):** ciclo de vida, E/S
  local/SMB/`emus://`, VideoOut, AudioOut, mando DualSense, contratos de
  memoria/JIT y pruebas de regresión en host.
- **Estantería multi-core con aislamiento de símbolos (`frontend/`):** renombra
  cada símbolo global `libretro` mediante `frontend/tools/isolate_core.py` para
  enlazar múltiples motores estáticos en un único ejecutable nativo PS5 sin
  colisiones `retro_*`.
- **Cobertura completa de consolas (73 objetivos en catálogo):** consolas de
  8/16 bits, portátiles, sistemas 3D, microordenadores, PC y placas arcade
  ([`systems/`](systems/README.md),
  [`docs/COMPLETE-SYSTEM-MATRIX.md`](docs/COMPLETE-SYSTEM-MATRIX.md)).
- **Prioridad sin BIOS / HLE de código abierto:** prioriza núcleos que no
  requieren BIOS y reemplazos libres *clean-room* (`mGBA` HLE BIOS, `melonDS`
  FreeBIOS, `PCSX-Redux` OpenBIOS, boot ROMs MIT de `SameBoy`, `Flycast` HLE,
  `Dolphin` IPL/DSP HLE, `PPSSPP` HLE, `Xenia` HLE, `AltirraOS`, `EmuTOS`,
  `AROS`, `C-BIOS`), manteniendo rutas opcionales para BIOS propias del usuario
  cuando sea necesario
  ([`docs/BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md`](docs/BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md)).
- **Empaquetado nativo y QA aislada:** finalización SELF (`0x1D3D154F`),
  imágenes `.exfat` de 64 KiB verificadas mediante
  `frontend/tools/package_exfat.py` (bloquea nombres de claves privadas) y
  pruebas físicas de un solo disparo bajo un Title ID QA independiente
  (`frontend/qa/console_qa.py`).

## Estado verificado actual

| Área | Estado | Detalle |
|---|---|---|
| **Runtime, corehost y frontend en host** | Verificado | `23/23` tests CTest y `9/9` pruebas Python de integración en verde |
| **Estantería nativa 6 cores / 10 sistemas** | `SMOKE_PASS` en PS5 (`NEQA00001`) | `FCEUmm` (NES), `Snes9x` (SNES), `Gambatte` (GB, GBC), `Genesis Plus GX` (SG-1000, Master System, Game Gear, Mega Drive), `FreeIntv` (Intellivision) y `O2EM` (Odyssey2 / Videopac) enlazados estáticamente con CRT nativo `_start`, `dyn_syms_defined=0`, FSELF (`0x1D3D154F`, `integrity: valid`), `.exfat` de 64 KiB verificado y prueba automática real en PS5 (`14/14` tests ejecutados `PASS`, incl. 180 frames NES; `2` `SKIP` explícitos; jugabilidad sostenida y smoke de los otros 5 cores pendientes) |
| **Motores nativos independientes y rutas JIT** | En hoja de ruta | `Snes9x`, `Gambatte`, `mGBA`, `Beetle PSX HW + Lightrec`, `Flycast`, `Dolphin`, `RPCS3`, `Azahar`, `Vita3K`, `Cemu`, `Mupen64Plus`, `PPSSPP`, `PCSX2`, `xemu`, `Xenia` ([`docs/STATUS.md`](docs/STATUS.md)) |
| **Estudio del ecosistema PS5 nativo** | Catalogado | Más de 25 emuladores y runtimes nativos PS5 analizados con licencias y mejoras rescatables ([`docs/NATIVE-PS5-EMULATOR-SURVEY.md`](docs/NATIVE-PS5-EMULATOR-SURVEY.md)) |

## Inicio rápido

### Compilar y probar en host

```sh
cmake -S . -B build-host -DCMAKE_BUILD_TYPE=Debug \
  -DNATIVE_EMUS_BUILD_HEADER_TESTS=ON \
  -DPS5RT_BUILD_HOST_PLATFORM_TESTS=ON \
  -DCOREHOST_BUILD_TESTS=ON \
  -DNATIVE_SHELF_HOST_TESTS=ON
cmake --build build-host -j"$(nproc)"
ctest --test-dir build-host --output-on-failure
PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s frontend/tests -v
```

### Vista previa y escaneo local de biblioteca (solo lectura)

Abre `frontend/preview/index.html` en tu navegador (los datos de ejemplo están
etiquetados como demostración) o genera un catálogo TSV local de solo lectura:

```sh
python3 frontend/tools/import_library.py roots.json library.tsv
```

### Compilación cruzada PS5 (6 cores / 10 sistemas)

Requiere un SDK público `ps5-payload-dev/sdk` y `ps5-native-tool` (este
repositorio no incluye material propietario de Sony):

```sh
export PS5_PAYLOAD_SDK=/ruta/a/ps5-payload-sdk
export NATIVE_BOILERPLATE_DIR=/ruta/a/ps5-native-app-boilerplate
SHELF_LINK_MULTI=1 SHELF_QA=0 OUT=build/ps5/prod bash frontend/tools/build_ps5.sh
bash tools/ps5/finalize_native_pie.sh build/ps5/prod/shelf_pie.elf build/ps5/prod/native
```

## Agradecimientos

`NATIVE-EMUS-PS5` existe gracias al trabajo generoso de la escena homebrew de
PlayStation 5, el equipo de Libretro, los autores de emuladores, proyectos de
BIOS libre y la comunidad de recompilación estática. Todos los créditos y
agradecimientos completos están en **[`ACKNOWLEDGMENTS.md`](ACKNOWLEDGMENTS.md)**.

## Apoyo voluntario

Si `NATIVE-EMUS-PS5` te resulta útil, puedes apoyar su desarrollo de forma
opcional a través de `.github/FUNDING.yml` (`klortekhq` en Buy Me a Coffee).
Ninguna función, guía ni acceso depende de donaciones, cuentas externas ni
telemetría.

## Licencias, legal y seguridad

Cada núcleo y dependencia externa conserva sus propios derechos y licencia. No
se distribuyen juegos, BIOS/firmware con copyright, claves privadas ni SDK
propietarios de Sony. Consulta [`NOTICE`](NOTICE), [`SECURITY.md`](SECURITY.md),
[`docs/THIRD-PARTY.md`](docs/THIRD-PARTY.md) y
[`ACKNOWLEDGMENTS.md`](ACKNOWLEDGMENTS.md).

---

**KLØRTEK HQ · NATIVE-EMUS-PS5**
