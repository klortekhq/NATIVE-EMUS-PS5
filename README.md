<h1 align="center">NATIVE-EMUS-PS5</h1>

Reviewed operational guide: [installation and use](docs/OPERATIONS.md).
Reference revisions, license boundaries and outstanding gates: [2026-12-28 review](docs/ECOSYSTEM-REVIEW-2026-12-28.md).

<p align="center">
  <strong>Native PlayStation 5 Multi-Emulator Ecosystem · Shared <code>ps5rt</code> + <code>corehost</code> Runtime · Symbol-Isolated Static Multi-Core Shelf · BIOS-Free / Open-HLE First</strong><br>
  <a href="README.es.md">Leer en español (es-ES)</a> ·
  <a href="docs/ARCHITECTURE.md">Architecture</a> ·
  <a href="docs/COMPLETE-SYSTEM-MATRIX.md">System Matrix</a> ·
  <a href="docs/BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md">BIOS-Free Strategy</a> ·
  <a href="docs/NATIVE-PS5-EMULATOR-SURVEY.md">PS5 Emulator Survey</a> ·
  <a href="docs/PC-EMULATOR-AND-FORK-WATCH.md">PC Forks &amp; Recomp Watch</a> ·
  <a href="docs/STATUS.md">Status</a> ·
  <a href="ACKNOWLEDGMENTS.md">Acknowledgments</a>
</p>

---

**NATIVE-EMUS-PS5** is a KLØRTEK engineering project that brings emulator cores
directly to PlayStation 5 hardware as **100% native x86-64 code**, backed by a
shared native platform layer (`ps5rt` + `corehost`), a symbol-isolated unified
shelf frontend (`frontend/`), reproducible 64 KiB `.exfat` packaging, and an
isolated console QA harness.

> **Core rule:** no Windows/Linux/Wine/VM wrapper stack as product architecture,
> no proprietary BIOS/firmware/keys/ROMs bundled, and strictly evidence-based
> compatibility reporting.

## Highlights

- **Native-first PS5 runtime (`runtime/`, `corehost/`):** shared lifecycle,
  local/SMB/`emus://` random-access I/O, VideoOut, AudioOut, DualSense input,
  JIT/virtual-memory contracts, and host-side regression tests.
- **Symbol-isolated multi-core shelf (`frontend/`):** namespaces every globally
  defined libretro symbol via `frontend/tools/isolate_core.py` so multiple
  static engines link cleanly inside a single native PS5 executable without
  `retro_*` collisions.
- **Target catalogue (73 frontend targets; not compatibility coverage):** lists classic 8/16-bit
  consoles, handhelds, 3D systems, microcomputers, PC, and arcade boards in a
  unified catalog ([`systems/`](systems/README.md),
  [`docs/COMPLETE-SYSTEM-MATRIX.md`](docs/COMPLETE-SYSTEM-MATRIX.md)).
- **BIOS-free / open-HLE first:** prioritizes natively BIOS-free cores and
  clean-room open-source BIOS replacements (`mGBA` HLE BIOS, `melonDS` FreeBIOS,
  `PCSX-Redux` OpenBIOS, `SameBoy` boot ROMs, `Flycast` HLE, `Dolphin`
  IPL/DSP HLE, `PPSSPP` HLE, `Xenia` HLE, `AltirraOS`, `EmuTOS`, `AROS`,
  `C-BIOS`), while allowing optional user-supplied BIOS files where needed
  ([`docs/BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md`](docs/BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md)).
- **Native packaging & isolated QA:** builds finalized PS5 SELF binaries
  (`0x1D3D154F`), packs verified 64 KiB `.exfat` images via
  `frontend/tools/package_exfat.py` (rejecting private key filenames), and
  prepares single-shot hardware smoke tests under a separate QA title ID
  (`frontend/qa/console_qa.py`).

## Current Verified Status

| Track | Current state | Details |
|---|---|---|
| **Host runtime, corehost & frontend** | Historical CTest; partial NAS rerun | `23/23` CTest host tests historically; latest NAS Python run: 10 passed, 1 skipped (11 discovered) |
| **Unified 6-core / 10-system native shelf** | NES smoke only on PS5 (`NEQA00001`) | `FCEUmm` (NES), `Snes9x` (SNES), `Gambatte` (GB, GBC), `Genesis Plus GX` (SG-1000, Master System, Game Gear, Mega Drive), `FreeIntv` (Intellivision), and `O2EM` (Odyssey2 / Videopac) statically linked with native PS5 `_start` CRT, `dyn_syms_defined=0`, FSELF (`0x1D3D154F`, `integrity: valid`), verified 64 KiB `.exfat`, and clean PS5 hardware smoke run (`14/14` executed tests `PASS`, incl. 180 NES frames; `2` explicit `SKIP`s; sustained gameplay & remaining 5-core hardware tests pending) |
| **Standalone native engines & modern JIT tracks** | Active roadmap | `Snes9x`, `Gambatte`, `mGBA`, `Beetle PSX HW + Lightrec`, `Flycast`, `Dolphin`, `RPCS3`, `Azahar`, `Vita3K`, `Cemu`, `Mupen64Plus`, `PPSSPP`, `PCSX2`, `xemu`, `Xenia` ([`docs/STATUS.md`](docs/STATUS.md)) |
| **Ecosystem survey & rescue backlog** | Cataloged | 25+ existing native PS5 emulators & runtimes analyzed with license boundaries ([`docs/NATIVE-PS5-EMULATOR-SURVEY.md`](docs/NATIVE-PS5-EMULATOR-SURVEY.md)) |

### Status language

- **Research** — architecture, license, and source review only.
- **Scaffold** — PS5 build/platform skeleton exists.
- **Cross-built** — compiles and links for PS5; hardware validation pending.
- **Booting / In-game / Playable / Validated** — reserved strictly for recorded physical PS5 evidence.

## Quickstart

### Build and test on host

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

### Preview shelf UI & scan a local catalogue (read-only)

Open `frontend/preview/index.html` in a browser (demonstration entries are
clearly labeled), or build a read-only local TSV catalogue:

```sh
python3 frontend/tools/import_library.py roots.json library.tsv
```

### Cross-build the 6-core / 10-system native PS5 shelf

Requires a public `ps5-payload-dev/sdk` installation and `ps5-native-tool`
finalizer (no proprietary SDK material included):

```sh
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
export NATIVE_BOILERPLATE_DIR=/path/to/ps5-native-app-boilerplate
SHELF_LINK_MULTI=1 SHELF_QA=0 OUT=build/ps5/prod bash frontend/tools/build_ps5.sh
bash tools/ps5/finalize_native_pie.sh build/ps5/prod/shelf_pie.elf build/ps5/prod/native
```

## Documentation Index

| Document | Purpose |
|---|---|
| [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) | Shared `ps5rt` + `corehost` runtime architecture |
| [`docs/COMPLETE-SYSTEM-MATRIX.md`](docs/COMPLETE-SYSTEM-MATRIX.md) | Full hardware and console target catalog |
| [`docs/BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md`](docs/BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md) | Native-only, full-console, and open-HLE/BIOS-free policy |
| [`docs/NATIVE-PS5-EMULATOR-SURVEY.md`](docs/NATIVE-PS5-EMULATOR-SURVEY.md) | Survey of 25+ native PS5 emulators, licenses, and rescue backlog |
| [`docs/BUILD-CONTRACT.md`](docs/BUILD-CONTRACT.md) | Packaging, reproducibility, and target separation rules |
| [`docs/STATUS.md`](docs/STATUS.md) & [`docs/ROADMAP.md`](docs/ROADMAP.md) | Verified progress and next engineering milestones |
| [`frontend/README.md`](frontend/README.md) | Unified native shelf, browser preview, packaging, and QA harness |
| [`CONTRIBUTING.md`](CONTRIBUTING.md) | Contribution and evidence guidelines |

## Repository Layout

```text
frontend/      unified native PS5 shelf, browser preview, isolator, exFAT packer & QA harness
runtime/       shared native PS5 host contract (memory, JIT, TLS, audio, input, VFS, VideoOut)
corehost/      static libretro core hosting and ps5rt bridge
ports/         per-emulator PS5 cross-build scripts and native adapters
systems/       canonical machine/console/arcade hardware catalog
emulators/     per-emulator workspace docs and upstream tracking
tools/         PS5 linker, finalizer, transform, and manifest helpers
upstreams/     pinned upstream and scene reference manifests
docs/          architecture, matrix, strategy, ecosystem survey, and status
legacy/        archived pre-repository historical snapshots
artifacts/     manifests and hashes for historical artifacts
```

## Acknowledgments

`NATIVE-EMUS-PS5` builds on the generosity and engineering excellence of the
PlayStation 5 homebrew, Libretro, emulator, clean-room BIOS, and recompilation
communities. Full credits and heartfelt thanks to every developer and project
are maintained in **[`ACKNOWLEDGMENTS.md`](ACKNOWLEDGMENTS.md)**.

## Voluntary Support

If `NATIVE-EMUS-PS5` is useful to you, optional voluntary support is available
via `.github/FUNDING.yml` (`klortekhq` on Buy Me a Coffee). Contributions never
gate features, access, or documentation, and no external account or telemetry is
required.

## Legal, License & Security

Upstream emulator cores and dependencies retain their own licenses and
copyrights. No game images, copyrighted BIOS/firmware, private keys, or
proprietary Sony SDK material is distributed here. See [`NOTICE`](NOTICE),
[`SECURITY.md`](SECURITY.md), [`docs/THIRD-PARTY.md`](docs/THIRD-PARTY.md),
and [`ACKNOWLEDGMENTS.md`](ACKNOWLEDGMENTS.md).

---

**KLØRTEK HQ · NATIVE-EMUS-PS5**
