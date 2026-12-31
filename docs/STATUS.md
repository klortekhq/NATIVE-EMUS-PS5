# Project Status

Last reviewed: 2026-12-28

This document distinguishes **verified public scene progress** from **our repository implementation state**.

## Repository coverage

- **60 system / hardware targets** are represented under `systems/`.
- **43** are the recovered M8 baseline; the catalog was expanded with every additional system explicitly discussed, including board-specific arcade targets.
- emulator/core workspaces are separated from the machine catalog so one clean engine can serve multiple systems.
- the shared `ps5rt` layer now contains public contracts plus native PS5 implementations for application lifecycle, local/SMB/`emus://` random-access I/O, software VideoOut, AudioOut and DualSense input; JIT/TLS/Vulkan work remains on the modern-emulator track.
- M8 and earlier recovered artifacts remain documented separately under `legacy/` and `artifacts/`.

A directory or contract does **not** mean that the corresponding emulator is already built or playable from this repository. Status claims remain evidence-based.

## Unified 6-core / 10-system native shelf build & PS5 smoke validation (2026-12-28)

- **Six statically isolated cores / ten BIOS-free systems:** cross-built with `ps5-payload-dev/sdk v0.42` (`frontend/tools/build_ps5.sh`, `SHELF_LINK_MULTI=1`), linking `FCEUmm` (`nes`), `Snes9x` (`snes`), `Gambatte` (`gb`, `gbc`), `Genesis Plus GX` (`sg1000`, `mastersystem`, `gamegear`, `megadrive`), `FreeIntv` (`intellivision`), and `O2EM` (`odyssey2`) with `dyn_syms_defined=0`, zero `libkernel_web`, zero `kernel_mprotect`, and zero raw `syscall` instructions.
- **Native PS5 startup & runtime fixes:** replaced the payload `crt1.o` / `-lkernel_web` entrypoint (which crashed with `SIGSEGV` at `RIP=0x1` in native app mode) with `tools/ps5/native_app_crt.cpp` (`BlackBearReloaded/ps5-native-app-boilerplate`, `GPL-3.0-or-later`), switched `build_ps5.sh` to `-nodefaultlibs` with PS5 `.sprx` stubs before `-lc++/-lc` so `mmap` resolves to `libkernel.prx`, and added `tools/ps5/native_app_runtime.cpp` (flexible-memory allocations `>= 512 KiB` via `sceKernelMapFlexibleMemory` / `sceKernelReleaseFlexibleMemory` and clean exit via `sceSystemServiceLoadExec("exit", nullptr)` to avoid `libSceLibcInternal` `exit()` `SIGSYS`).
- **Finalized native artifacts (`0x1D3D154F`, `integrity: valid`, MkPFS 1.0.0 64 KiB `.exfat` verified):**
  - Production (`NEPS00001`): `eboot.bin` (`24,929,764 B`, SHA-256 `9e1c9cd9ffe37cc04b9138aeb9dd63ab7ce2aabb7cb7263bfb3e9012d0eb37b0`), `NEPS00001-prod.exfat` (`26,869,760 B`, SHA-256 `176c4354a7970875fd844e7e57c70479d756f2b88c3b2db6f8b78273fb70710c`).
  - QA (`NEQA00001`): `eboot.bin` (`24,945,492 B`, SHA-256 `26ddafcea2ad0b11c584f7db3c61b95c894a7b4087a57f65f74c45527c30f135`), `NEQA00001-qa.exfat` (`26,869,760 B`, SHA-256 `d9ef9a86ed1667f9c9c569a97d00c4a32187cd51a038e1acc3366beec7a29933`).
- **Physical PS5 QA smoke result (`NEQA00001`, run `qa-775b15ebfdaf448f9c0300c65394cee5`):** **`SMOKE_PASS`** (`errors: []`, zero crashes, clean exit/unmount with `error=0`). Verified `PASS` on physical hardware: `storage.roundtrip`, `runtime.app`, `videoout.open`, `videoout.present`, `input.initialize`, `input.poll` (`1` connected controller), `audioout.open`, `audioout.write_silence`, `core.nes.init`, `core.nes.load`, `core.nes.frames` (180 frames + video callbacks), `core.nes.audio_callbacks`, `core.nes.state_roundtrip`, and `core.nes.shutdown`. `vulkan.device_present` and `firmware.identity` remain explicit `SKIP`s; sustained gameplay, commercial library checks, visual/audio human inspection, and the other 5 linked cores' hardware smoke runs remain pending (`auto_enable_production: false`).
- **Reference watch expansion:** added `docs/PC-EMULATOR-AND-FORK-WATCH.md` covering active PC emulators, community forks, and static recompilation ecosystems, and updated `docs/BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md` (including `TamaribaEmu/OpenPS2BIOS`) and `docs/NATIVE-PS5-EMULATOR-SURVEY.md`.

## Repository-native PS5 cross-builds

The following ports have completed a reproducible cross-build with the public `ps5-payload-dev` SDK in GitHub Actions. **Cross-built is not the same as hardware-playable**: these binaries still require validation on an actual jailbroken PS5.

| System | Engine | PS5 output | Evidence |
|---|---|---|---|
| NES | FCEUmm | `nes_fceumm_pie.elf` | workflow 36748819649 / green after corehost migration |
| SNES | Snes9x | `snes9x_pie.elf` | workflow 36748819649 / green after corehost migration |
| SG-1000 | Genesis Plus GX | `sg1000_genesis_plus_gx_pie.elf` | workflow 36748819649 / green after corehost migration |
| Master System | Genesis Plus GX | `mastersystem_genesis_plus_gx_pie.elf` | workflow 36748819649 / green after corehost migration |
| Game Gear | Genesis Plus GX | `gamegear_genesis_plus_gx_pie.elf` | workflow 36748819649 / green after corehost migration |
| Mega Drive / Genesis | Genesis Plus GX | `megadrive_genesis_plus_gx_pie.elf` | workflow 36748819649 / green after corehost migration |
| Intellivision | FreeIntv | `freeintv_pie.elf` | workflow 36748819649 / green |
| Odyssey2 / Videopac | O2EM | `o2em_pie.elf` | workflow 36748819649 / green |

Current cross-build evidence is workflow **36748819649**. It validates the shared `corehost + ps5rt` runner after migration and produces the NES, SNES, four Genesis Plus GX variants, FreeIntv and O2EM PS5 PIE outputs. The earlier workflow 36716495397 remains useful as pre-migration evidence.

Host-side static-link/lifecycle validation is green in workflow **36749064626** for FreeIntv and O2EM, alongside the Flycast, Dynarmic, Mupen64Plus, Dolphin and PPSSPP transformation checks.

Dynarmic A32+A64 x86-64 JIT cross-build evidence: workflow **36760157664**.\n\n## Modern / JIT-heavy targets

| Target | Repo state | External evidence / useful reference |
|---|---|---|
| PCSX2 / PS2 | Reference integration research | Swordpdf/PS5SX2 demonstrates native PCSX2 recompilers + Vulkan on PS5 |
| Flycast / Dreamcast | **rec-x64 engine cross-build green** | run 36845566519 cross-built the real SH4 rec-x64 + ARM7/DSP x64 engine and PS5 vmem adapter; artifact 11153815261. Next gate: exact-capacity RW/RX execution + fastmem on physical PS5, then native services/Vulkan |
| RPCS3 / PS3 | **canonical PPU/SPU engine cross-build green** | run 36855520217 cross-built JITASM + SPU AsmJit + PPU LLVM + SPU LLVM from canonical RPCS3 and uploaded artifact 11158467437. A 2 GiB sparse-JIT ps5rt probe also cross-builds (artifact 11159199014); physical execution is the next gate |
| Vita3K / Vita | **shared A32/A64 x64 JIT gate green** | `libdynarmic_ps5.a` cross-build is green; Vita3K integration is next |
| Cemu / Wii U | Port plan | PPC recompiler + Vulkan; desktop UI separation remains a major task |
| xemu / Xbox | Platform research | QEMU-derived machine model makes host isolation broader |
| Xenia / Xbox 360 | Platform/GPU research | x64 backend fits the host; GPU/EDRAM/Vulkan adaptation is the larger problem |
| Switch / Eden-derived | **shared A32/A64 x64 JIT gate green** | Dynarmic PS5 archive is reproducible; ProsperoEden remains the native platform reference |
| PPSSPP / PSP | External port research | Public PS5-specific work exists |
| Mupen64Plus / N64 | **CPU + RSP JIT transform preserved** | exact historical donor evidence is retained; current CI falls back to a frozen ps5rt transform-contract regression when that donor is not publicly retrievable |
| Azahar / 3DS | **canonical A32 sparse x64 JIT gate green** | canonical Azahar `662d412...` + its Dynarmic `e77b1ba...` cross-build with sparse fixed-address reserve, incremental direct-memory commits and W^X; artifact 11165471584. Physical execution/core integration are next |
| Dolphin / GC/Wii | External port research | Existing PS5 work demonstrates JIT/Vulkan feasibility |
| DeSmuME / NDS | External port research | historical Mihawk PS5 work is retained as evidence; live source availability must be re-audited before reuse |
| Beetle PSX / Saturn | Upstream-first / historical donor evidence | PS1 now builds from public Beetle upstream; old Mihawk ports are historical feasibility evidence only |
| MAME / VICE | External port research | historical Mihawk PS5 work is evidence only until public source provenance is re-established |

## Retro / portable target families

Tracked workspaces now also cover:

- Mesen 2, Snes9x, SameBoy and mGBA;
- Genesis Plus GX and PicoDrive;
- Mednafen/Beetle family systems;
- FinalBurn Neo and NeoCD;
- Stella, Atari800, ProSystem and Virtual Jaguar;
- blueMSX, Fuse and Gearcoleco;
- FreeIntv and PUAE.

These are especially useful for hardening AudioOut, DualSense, VFS, packaging and lifecycle before those services are consumed by the heaviest JIT/Vulkan emulators.

## Platform readiness

| Component | Repository state | External state / notes |
|---|---|---|
| public runtime contract | **Implemented + evolving** | C++20 contracts plus native PS5 app/audio/input/io/video backends are in `runtime/` |
| executable/JIT memory | **native backend + sparse fixed-address arena implemented** | JIT shared memory, direct fallback, dual RW/RX aliases and incremental direct-memory commits inside reserved VA now exist. Flycast rec-x64 and RPCS3 PPU/SPU engines cross-build; the RPCS3 2 GiB sparse arena probe cross-builds with Prospero and awaits physical validation |
| flexible/direct/pooled memory | **implemented; hardware characterization pending** | flexible/direct/pooled mappings, sparse fixed-offset arenas and runtime pressure diagnostics are in the PS5 backend; a no-game-data probe reports flexible availability, direct aperture/largest block, pool usage and tracked mapping/arena bytes |
| TLS | **compiler-rt emutls backend + cross-build gate implemented** | ps5rt selects emutls, exposes idempotent lifecycle/registration policy, and the native probe builds with `-femulated-tls` against public SDK libc `__emutls_get_address`; pthread-key cleanup is libc-owned and physical multi-thread isolation execution remains pending |
| thread policy | interface defined | explicit stack handling is proven necessary by PS5SX2 |
| AudioOut | **native backend implemented** | 48 kHz PS5 output with stateful source-rate conversion; cross-build proven |
| DualSense | **native backend implemented** | signed-in-user controller enumeration, sticks/triggers/buttons and rumble are implemented; keyboard/mouse PS5 backends remain pending |
| VFS/storage | **local + SMB + EMUS random-access implemented** | /data, USB/external discovery and saves are active; SMB now carries the recovered negotiated-read/reconnect + configurable 512 KiB-default read-ahead behavior, while native `emus://` uses persistent HTTP connections, Range/ETag, anchored descriptor sidecars and one controlled reconnect. Physical-PS5/LAN validation and measured tuning remain |
| Vulkan bootstrap | interface defined + PS1 provider/presenter implemented | historical Mihawk RADV pins are currently unavailable; active public references include `mpereiraesaa/ps5-vulkan` and BlackBear's PS5 graphics/tooling work, but no ABI migration is assumed |
| PS5-specific LLVM ABI | **canonical defect reproduced + local deterministic shim green** | SCE over-alignment failure is proven against RPCS3's canonical LLVM pin; the marker-checked `__SCE__` shim enables real PPU/SPU object compilation without depending on unavailable historical forks |
| native title tooling | research mapped | BlackBear tooling, ps5link-sdk and SharpProspero are tracked |

## Current engineering lanes

1. **runtime implementation:** migrate proven M8/Swordpdf/Mihawk platform solutions behind the new ps5rt contract;
2. **Flycast:** first greenfield standalone modern port;
3. **RPCS3:** preserve verified PS5-specific findings while re-auditing live public provenance before importing any old Mihawk dependency;
4. **Vita3K/Azahar:** keep each emulator on its canonical pinned Dynarmic revision while sharing the proven ps5rt executable-memory ABI; Azahar's current A32 sparse-JIT engine is now cross-build green;
5. **portable cores:** use Snes9x/SameBoy/mGBA/Genesis Plus GX/Stella-class ports to validate audio/input/VFS/packaging;
6. **Cemu/Dolphin/PPSSPP/N64/NDS/PS1/Saturn:** consolidate known scene fixes into standalone-native designs;
7. **xemu/Xenia/MAME/Jaguar/Amiga:** maintain dedicated deeper-host tracks.


### PlayStation / PS1 — 86%

- Selected core: Beetle PSX HW.
- Required CPU backend: Lightrec + GNU Lightning x86-64.
- Lightrec + GNU Lightning x86-64 engine, immutable pinned RADV bundle, full standalone RADV title link and native FSELF finalization are green in CI; physical PS5 validation remains.
- Canonical source is `libretro/beetle-psx-libretro@ed87921996c67658d7a70814f73034bbca08786a`; Mihawk's older PS5_BeetlePSX is historical feasibility evidence only.
- Deterministic transform is green from public upstream; workflow 36833195325 also validates local multi-disc M3U and per-track native sector widths.
- Transform re-enables Lightrec on PS5 and supplies its TLSF code pool through `ps5rt_exec_allocate()`.
- Native PS5 Lightrec x86-64 engine cross-build is **green**; workflow 36835002466 completed successfully and uploaded artifact 11148931941.
- Binary inspection confirms `lightrec.o`, `recompiler.o`, `lightning.o`, `jit_memory.o`, `lightrec_execute`, `_jit_set_code`, and references to `ps5rt_exec_allocate/release`.
- Engine SHA-256: `b709412d7cc3dbe815fcde63dc6daddfdf994fe96998a12ed148cc857df2deb2`.
- Vulkan host/native service adapters, local media, guarded save states and Beetle-native multi-disc switching are implemented.
- Native `emus://` random access is implemented with HEAD/Range/ETag, and descriptor-relative CUE/CCD/TOC/M3U sidecars are transported through an opaque catalog anchor without exposing NAS paths. The server side rejects library and symlink escapes.
- Workflow `36844576020` is green for the current PS1 Lightrec lane, including the Prospero compile of the EMUS backend and remote-content regression coverage.
- Workflow **37160191512** completed the exact pinned RADV build/link and uploaded artifact **11287755203** with PIE + native `eboot.elf` + `eboot.bin`; physical-console boot/rendering remains unverified.

See `systems/ps1/README.md` for the weighted percentage.


## Remote streaming integration (`emus://` + `SERVER-EMUS-PS5`)

- `corehost::StaticCore::load_path()` now reads memory-loaded ROMs through `ps5rt::open_random_access()`, transparently supporting local paths, `file://`, `usb://`, `smb://`, and `emus://` (validated with a mock `emus://` backend in `corehost-static`).
- `corehost::run_linked_core_ps5()` accepts validated `emus://<authority>/<64-hex-id>[/<safe-relative-path>]` URIs without requiring a local file check.
- `frontend/tools/build_ps5.sh` adds opt-in `SHELF_LINK_EMUS=1` (`io_emu_server.cpp` + `-lSceHttp -lSceSsl`), and `frontend/src/ps5_main.cpp` initializes `ps5rt::initialize_emu_server_backend()` from optional `/data/NATIVE-EMUS-PS5/emu-server.conf`.
- `frontend/tools/sync_server_catalog.py` pulls and strictly validates `GET /api/v1/shelf/library.tsv` from `SERVER-EMUS-PS5` (tested against an ephemeral HTTP server in `frontend/tests/test_sync_server_catalog.py`).
