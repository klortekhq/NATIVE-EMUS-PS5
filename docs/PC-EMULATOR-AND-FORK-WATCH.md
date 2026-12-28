# Cross-Platform PC Emulator, Fork & Open-BIOS Watch

Last reviewed: 2026-12-28

Companion to [`NATIVE-PS5-EMULATOR-SURVEY.md`](NATIVE-PS5-EMULATOR-SURVEY.md) and [`BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md`](BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md).

This document tracks cross-platform PC emulators, active community forks, open-source BIOS/HLE replacements, and static recompilation ecosystems whose engineering advances (Vulkan/RADV shader compilation, GPU synchronization, memory/JIT safety, low-latency audio/frame pacing, input mapping, and archive streaming) can transfer to `NATIVE-EMUS-PS5`.

> **Compliance rule:** Listing a repository tracks technical watch and provenance only. Code is never copied into incompatible licenses, `NOASSERTION`/`NONE` repositories remain behavioral references only until per-file licenses are verified, and zero copyrighted ROMs, BIOS dumps, firmware, or private keys are ever bundled or fetched.

---

## 1. Active Community Forks & Transferable GPU / Vulkan / Shader Fixes

### 1.1 `tasarren` (`Tasa`) Forks & Related Engineering

| Repository | License | Snapshot | Observed Technical Value | Applicability |
|---|---|---|---|---|
| [`tasarren/Lichii`](https://github.com/tasarren/Lichii) | `GPL-3.0` | `19a44d7b` (65★, pushed `2026-11-24`) | Single-candidate compute buffer routing (`2aa3708f` / `1f35bacf`: ~1.5× faster driver build on single-candidate accesses, `-0.89 s` cold compute waits over 3 scenes, keeping `select` for multi-candidate and hang-prone cases); `DriverQueued` boundary wakeup so callers run driver compile inline (`6774e7ab68`, ported upstream to `Lichii #2098` and `lichii-bc250` `ced704da`); shader-job budget memory trace (`b2a576a7`); docs-only CI skip & bounded-wait frame test adjustment (`2abe5076`). | Clean-room design reference for shader job queues, bounded frame budgets, and cold-compile latency profiling (do not copy GPL-3.0 into permissive modules). |
| [`tasarren/lichii-dlss`](https://github.com/tasarren/lichii-dlss) | `MIT` | pushed `2026-11-24` | Modular optional upscaler plugin boundary (`MIT` source; proprietary NVIDIA binary terms remain external). | PC-only upscaler plugin separation pattern; PS5 uses optional FSR paths instead. |
| [`tasarren/vkd3d-proton`](https://github.com/tasarren/vkd3d-proton) | `LGPL-2.1` | pushed `2026-12-04` | Direct3D 12 to Vulkan translation watch branch. | Shader/descriptor translation reference only. |

### 1.2 AMD RADV / `GFX1013` & Switch 1/2 Fork Ecosystem

| Repository | License | Snapshot | Key Engineering Signal |
|---|---|---|---|
| [`lethevimlet/lichii-bc250`](https://github.com/lethevimlet/lichii-bc250) | `GPL-3.0` | `11e61b64` (29★, pushed `2026-11-21`) | Targets **AMD BC-250 / RADV `GFX1013`** (direct silicon relative of PS5 RDNA2 APU): GPU front sleep/park during ring waits & command-list copies (`931e2580` / `a4c350e2`), ASTC transcode wait ordering (`4f911d95`), shared pipeline/descriptor-set layouts (`b92631a8`), 60-frame multi-range buffer retirement + batch draining (`4d68408b` / `ac31920d`), race-free `dynarmic` code-page invalidation (`7c828ce8`), and automatic player 2–8 gamepad binding derivation (`33be8231`). |
| [`zortos293/Lichii`](https://github.com/zortos293/Lichii) | `GPL-3.0` | 11,095★, pushed `2026-12-28` | Active upstream Switch 1/2 C++ emulator driving `shader_jobs`, GPU ring pacing, and Vulkan caching improvements. |
| [`zortos293/Lichii-Rewrite`](https://github.com/zortos293/Lichii-Rewrite) | `GPL-3.0` | pushed `2026-12-27` | Clean-slate C++ architecture rewrite watch. |
| [`zortos293/Lichii-rust`](https://github.com/zortos293/Lichii-rust) | `GPL-3.0` | 118★, pushed `2026-11-20` | Rust systems-emulation architecture watch. |
| [`Frizti/Fritchii`](https://github.com/Frizti/Fritchii) | `GPL-3.0` | 4,534★, pushed `2026-11-21` | High-traffic title-tuned fork; watch regression bisect techniques and GPU workarounds. |
| [`Shakoquo/Lichii-sharkiix-version`](https://github.com/Shakoquo/Lichii-sharkiix-version) | `GPL-3.0` | 87★, pushed `2026-11-07` | AMD GPU optimization watch. |
| [`BuildCraft-Team/lichii-dusk`](https://github.com/BuildCraft-Team/lichii-dusk) | `GPL-3.0` | 69★, pushed `2026-12-25` | FSR 3.1, frame generation, lighting & GPU scheduling tuning. |
| [`Syyrhc/Lichii-Ally`](https://github.com/Syyrhc/Lichii-Ally) | `GPL-3.0` | 38★, pushed `2026-11-10` | Handheld RDNA APU memory/power-budget presets. |
| [`justr4mzi/hortensia`](https://github.com/justr4mzi/hortensia) | `GPL-3.0` | 31★, pushed `2026-11-18` | Cross-fork consolidation build model across Eglantine/Lichii branches. |
| [`Yousofalali/guarana`](https://github.com/Yousofalali/guarana) | `GPL-3.0` | 8★, pushed `2026-12-27` | Radeon/handheld frame-pacing and iGPU scheduling focus. |
| [`VendavalSC/Vendichii`](https://github.com/VendavalSC/Vendichii) | `GPL-3.0` | 9★, pushed `2026-11-19` | Title-specific regression fix tracking. |
| [`Balemuni/pulse-of-time`](https://github.com/Balemuni/pulse-of-time) | `GPL-3.0` | 14★, pushed `2026-11-21` | DualSense haptics, adaptive triggers, and LED feedback mapping. |

### 1.3 PS4, PS2, Xbox, Handheld & Arcade Community Forks

| Repository | License | Snapshot | Transferable Value |
|---|---|---|---|
| [`shadps4-emu/shadPS4`](https://github.com/shadps4-emu/shadPS4) | `GPL-2.0` | 34,587★, pushed `2026-12-28` | Modern C++23 / SDL3 / Vulkan shader recompiler and GPU memory synchronization patterns. |
| [`FelipePrado0/SpartanPort`](https://github.com/FelipePrado0/SpartanPort) | `GPL-2.0` | 5,246★, pushed `2026-12-28` | Native Vulkan renderer, FSR 4, ultrawide, and optional 2×–4× frame generation architecture. |
| [`HayatoG/iss_pc`](https://github.com/HayatoG/iss_pc) | `NONE` (audit) | 1,398★, pushed `2026-12-17` | Motion-sensor emulation and native Vulkan port patterns (reference only). |
| [`DivinusX/a-port-of-the-order-1886-thats-actually-alive`](https://github.com/DivinusX/a-port-of-the-order-1886-thats-actually-alive) | `GPL-2.0` | 189★, pushed `2026-12-28` | Adaptive memory management and warm-cache shader startup smoothness. |
| [`zortos293/XSEmu`](https://github.com/zortos293/XSEmu) | `GPL-3.0` | 1,698★, pushed `2026-12-28` | Rust Xbox Series X|S (GDK) translation layer & RDNA2 shader recompiler watch. |
| [`DiscoStarslayer/pcsx2-reliquary`](https://github.com/DiscoStarslayer/pcsx2-reliquary) | `GPL-3.0` | 144★, pushed `2026-10-29` | Experimental PS2 fork for power-user diagnostics and GS/VU experiments. |
| [`iHaiDeeZ/PS4SX2`](https://github.com/iHaiDeeZ/PS4SX2) | `GPL-3.0` | 112★, pushed `2026-11-15` | Native console port built on `PS5SX2`; cross-check memory/controller fixes for AMD Jaguar/Zen targets. |
| [`AzaharPlus/AzaharPlus`](https://github.com/AzaharPlus/AzaharPlus) | `GPL-3.0` | 1,592★, pushed `2026-12-28` | Extra-feature Azahar 3DS fork; monitor Vulkan/JIT updates. |
| [`rfandango/azahar-rf`](https://github.com/rfandango/azahar-rf) | `GPL-3.0` | 460★, pushed `2026-12-26` | Active Azahar 3DS downstream branch. |
| [`JesseTG/melonds-ds`](https://github.com/JesseTG/melonds-ds) | `GPL-3.0` | 357★, pushed `2026-12-18` | Libretro `melonDS` core remake prioritizing standalone parity, FreeBIOS defaults, and stability. |
| [`hydr0fx/melonDS-Multiplayer`](https://github.com/hydr0fx/melonDS-Multiplayer) | `GPL-3.0` | 127★, pushed `2026-12-22` | 2–4 player Nintendo DS netplay synchronization watch. |
| [`mamesj/fulldex`](https://github.com/mamesj/fulldex) | `GPL-3.0` | 1,832★, pushed `2026-12-28` | Unified DS/GBA/3DS launcher UX, widescreen & 60 fps presets. |
| [`nckstwrt/Vita3K-Plus`](https://github.com/nckstwrt/Vita3K-Plus) | `GPL-2.0` | 480★, pushed `2026-12-20` | Active Vita3K fork; shader cache & GPU bug-fix watch. |
| [`libretro/parallel-dc`](https://github.com/libretro/parallel-dc) | `GPL-2.0` | 164★, pushed `2026-12-27` | Libretro Dreamcast/Naomi/Atomiswave branch derived from `Flycast`. |
| [`trzy/Supermodel`](https://github.com/trzy/Supermodel) | `NOASSERTION` | 720★, pushed `2026-12-28` | Official Sega Model 3 arcade emulator; watch Vulkan rewrite (`Model-3-Vulkan`), netplay (`supermodel-dojo`), and bot/multiplayer (`Supermodel3-PonMi`). |

---

## 2. Flagship Cross-Platform PC Emulators (All Generations)

| Emulator | Repository | License | Systems | BIOS / HLE | Transferable Engineering Value |
|---|---|---|---|---|---|
| **RPCS3** | [`RPCS3/rpcs3`](https://github.com/RPCS3/rpcs3) | `GPL-2.0` | PS3 | Official firmware (`Tier C`) | LLVM SPU/PPU caching, async Vulkan pipelines, per-game YAML configs |
| **PCSX2** | [`PCSX2/pcsx2`](https://github.com/PCSX2/pcsx2) | `GPL-3.0` | PS2 | User BIOS (`Tier C`) / `OpenPS2BIOS` watch | x86-64 EE/VU JIT, CHD streaming, gameDB auto-fixes, Vulkan GS |
| **Dolphin** | [`dolphin-emu/dolphin`](https://github.com/dolphin-emu/dolphin) | `NOASSERTION` (`GPL-2.0+` tree) | GameCube / Wii | IPL-HLE & DSP-HLE (`Tier A`) | Ubershaders, RVZ compression, Jit64, netplay determinism |
| **PPSSPP** | [`hrydgard/ppsspp`](https://github.com/hrydgard/ppsspp) | `NOASSERTION` (`GPL-2.0+` tree) | PSP | 100% HLE (`Tier A`) | Low-overhead Vulkan renderer, JIT IR, CSO/CHD streaming |
| **DuckStation** | [`stenzek/duckstation`](https://github.com/stenzek/duckstation) | `NOASSERTION` (restrictive — **reference only**) | PS1 | User BIOS / HLE evaluation | PGXP precision, run-ahead latency, CHD/PBP support (never copy code) |
| **Cemu** | [`cemu-project/Cemu`](https://github.com/cemu-project/Cemu) | `MPL-2.0` | Wii U | HLE (`Tier A`) | Async Vulkan shader compilation, PPC recompiler, WUA archive format |
| **Azahar** | [`azahar-emu/azahar`](https://github.com/azahar-emu/azahar) | `GPL-3.0` | 3DS | HLE (`Tier A`) | Dynarmic A32, articulated Vulkan pipeline cache |
| **mGBA** | [`mgba-emu/mgba`](https://github.com/mgba-emu/mgba) | `MPL-2.0` | GB / GBC / GBA | Built-in `MPL-2.0` HLE BIOS (`Tier B`) | Clean C core, permissive licensing, accurate timing |
| **Vita3K** | [`Vita3K/Vita3K`](https://github.com/Vita3K/Vita3K) | `GPL-2.0` | PS Vita | HLE (`Tier A`) | Dynarmic A32, SPIR-V shader translation |
| **melonDS** | [`melonDS-emu/melonDS`](https://github.com/melonDS-emu/melonDS) | `GPL-3.0` | DS / DSi | `FreeBIOS` (`Tier B`) | Built-in BIOS-free boot, local wireless/DLDI architecture |
| **86Box** | [`86Box/86Box`](https://github.com/86Box/86Box) | `GPL-2.0` | x86 PC | ROM sets (`Tier C`) | Dynamic recompiler & hardware accuracy benchmark |
| **xemu** | [`xemu-project/xemu`](https://github.com/xemu-project/xemu) | `NOASSERTION` | Original Xbox | MCPX/BIOS/HDD (`Tier C`) | NV2A shader cache, xISO mounting |
| **ScummVM** | [`scummvm/scummvm`](https://github.com/scummvm/scummvm) | `GPL-3.0` | Adventure engines | Engine-native (`Tier A`) | Zero-BIOS native engine replacements |
| **Xenia Canary** | [`xenia-canary/xenia-canary`](https://github.com/xenia-canary/xenia-canary) | `NOASSERTION` (BSD tree) | Xbox 360 | 100% HLE (`Tier A`) | SPIR-V/Vulkan backend, PowerPC JIT, patch TOML format |
| **BizHawk** | [`TASEmulators/BizHawk`](https://github.com/TASEmulators/BizHawk) | `NOASSERTION` (`MIT` tree) | Multi-system | Core-dependent | Deterministic frame-stepping and input-movie QA harness concepts |
| **Flycast** | [`flyinghead/flycast`](https://github.com/flyinghead/flycast) | `GPL-2.0` | Dreamcast / Naomi / AW | Built-in HLE BIOS (`Tier B`) | x86-64 SH4 JIT, Vulkan per-pixel OIT, CHD support |
| **Mesen 2** | [`SourMesen/Mesen2`](https://github.com/SourMesen/Mesen2) | `GPL-3.0` (archived) | NES/SNES/GB/GBA/PCE/SMS/WS | Core-dependent (`Tier A/B`) | Cycle-accurate reference test suites & run-ahead design |
| **SameBoy** | [`LIJI32/SameBoy`](https://github.com/LIJI32/SameBoy) | `NOASSERTION` (`MIT` tree) | GB / GBC | `MIT` boot ROMs (`Tier A`) | Gold-standard DMG/CGB boot ROMs and APU/PPU accuracy |
| **ares** | [`ares-emulator/ares`](https://github.com/ares-emulator/ares) | Watch (verify SPDX) | Multi-system | Core-dependent | Preservation-grade accuracy benchmarks across 8–64-bit consoles |
| **xbox-emulator** | [`omonkeyz/xbox-emulator`](https://github.com/omonkeyz/xbox-emulator) | `GPL-3.0` | Xbox Series X|S research | Research only | Progress notes on TomBox + rage9 Rust translation |
| **Gopher64** | [`gopher64/gopher64`](https://github.com/gopher64/gopher64) | `GPL-3.0` | N64 | No BIOS needed (`Tier A`) | Rust N64 + parallel-RDP Vulkan accuracy reference |
| **SkyEmu** | [`skylersaleh/SkyEmu`](https://github.com/skylersaleh/SkyEmu) | `MIT` | GB / GBC / GBA / DS | HLE option (`Tier A/B`) | Permissive `MIT` handheld core architecture |
| **Ymir** | [`ymir-emu/Ymir`](https://github.com/ymir-emu/Ymir) | `GPL-3.0` | Sega Saturn | Optional BIOS / HLE watch | Active C++ Saturn emulator (pushed `2026-12-28`) |
| **PCSX-Redux** | [`pcsx-redux/pcsx-redux`](https://github.com/pcsx-redux/pcsx-redux) | `GPL-2.0` | PS1 | `OpenBIOS` (`MIT`, `Tier B`) | Clean-room PS1 BIOS replacement, GDB/Lua debugger & test tooling |
| **DOSBox Staging** | [`dosbox-staging/dosbox-staging`](https://github.com/dosbox-staging/dosbox-staging) | Watch (verify SPDX) | DOS / PC | HLE (`Tier A`) | Modern audio/video scaling, shader pipelines, controller mapping |
| **MAME / FBNeo** | `mamedev/mame`, `finalburnneo/FBNeo` | Verify per-file (FBNeo non-commercial) | Arcade | Set-dependent | Deterministic arcade ROM auditing & CHD verification |
| **rom-converto** | [`DevYukine/rom-converto`](https://github.com/DevYukine/rom-converto) | `MIT` | Library tooling | n/a | Batch CHD/RVZ conversion workflow concepts |
| **NSW-Home** | [`daniel-madrid-07/NSW-Home`](https://github.com/daniel-madrid-07/NSW-Home) | `GPL-3.0` | Frontend UX | n/a | Lightweight native C++ console-style shelf UX (no Electron) |

---

## 3. Open-Source Clean-Room BIOS & HLE Stack

Priority order for BIOS-free operation on `NATIVE-EMUS-PS5`:

| Target System | Open-Source BIOS / HLE Replacement | License | Status / Role |
|---|---|---|---|
| **PS2** | [`TamaribaEmu/OpenPS2BIOS`](https://github.com/TamaribaEmu/OpenPS2BIOS) | **`MIT`** (315★, pushed `2026-12-14`) | Experimental clean-room PS2 BIOS replacement; track maturity before claiming commercial game boot parity |
| **PS1** | [`pcsx-redux/pcsx-redux`](https://github.com/pcsx-redux/pcsx-redux) `OpenBIOS` | **`MIT`** | Highest-priority BIOS-free candidate for `Beetle PSX` / `SwanStation` evaluation |
| **GB / GBC** | [`LIJI32/SameBoy`](https://github.com/LIJI32/SameBoy) boot ROMs | **`MIT`** | Paired with `Gambatte` / `SameBoy` for accurate boot without proprietary dumps |
| **GBA** | [`mgba-emu/mgba`](https://github.com/mgba-emu/mgba) built-in HLE BIOS | **`MPL-2.0`** | Broad commercial compatibility with zero proprietary firmware |
| **NDS / DSi** | [`melonDS-emu/melonDS`](https://github.com/melonDS-emu/melonDS) `FreeBIOS` | **`GPL-3.0`** | Validated in `melonds-ds` and native PS5 ports |
| **Dreamcast** | [`flyinghead/flycast`](https://github.com/flyinghead/flycast) HLE BIOS | `GPL-2.0` | Built-in HLE boot fallback alongside optional owner BIOS |
| **GC / Wii** | `Dolphin` IPL-HLE & DSP-HLE | `GPL-2.0+` | Default BIOS-free boot path |
| **PSP / Wii U / 3DS / Vita / Xbox 360 / DOS** | `PPSSPP`, `Cemu`, `Azahar`, `Vita3K`, `Xenia`, `DOSBox Staging` | See table above | Natively HLE |
| **Atari 5200 / ST / Amiga / MSX / ZX** | `AltirraOS`, `EmuTOS` (`GPL-2.0`), `AROS`, `C-BIOS` (`BSD-2-Clause`), `OpenSE BASIC` | Mixed open-source | Clean-room microcomputer replacements |

---

## 4. Static Recompilation & PS5 Graphics / RHI Watch

Static recompilation complements dynamic and interpreted cores by converting guest ISAs ahead of time into portable C++/x86-64 code paired with lightweight HLE runtime shims. Only open-source runtimes, tooling, and architectural patterns are tracked — zero proprietary dumps, keys, or game assets.

| Ecosystem / ISA | Key Repositories | Transferable Technique for `NATIVE-EMUS-PS5` | Compliance Gate |
|---|---|---|---|
| **PS5 GPU / RHI & CRT** | [`mihawk-99/PS5_Vulkan`](https://github.com/mihawk-99/PS5_Vulkan), `mihawk-99/PS5_Mesa`, `mihawk-99/PS5_PayloadSDK`, [`Nazky/plume-ps5`](https://github.com/Nazky/plume-ps5), [`BlackBearRevived/ps5-opengl`](https://github.com/BlackBearRevived/ps5-opengl) | Native app CRT (`_start(process_parameters, teardown)`), `malloc`/direct-memory wrapping, local-symbol `--defsym` shim maps, shared RADV pipeline layouts & offline shader cache. | Match GPL/MIT per file; zero payload `crt1.o` inside native PS5 titles. |
| **PS5 AOT Ports (ARM64 -> x86-64)** | `Cloudiny/dkb-ps5-recomp`, `Cloudiny/totk-ps5-recomp`, `Cloudiny/Hookshot-Linux` | Offline shader cache pre-warming, save-layout shims, and builder/package separation. | Watch/design reference only; verify licenses per file before reuse. |
| **MIPS (N64 / PS1 / PS2 / PSP)** | `N64Recomp/N64Recomp`, `N64Recomp/N64ModernRuntime`, `RT64`, `PS1Recomp/ps1-recomp`, `RetroPortingToolKit/psxrecomp`, `ran-j/PS2Recomp` | Overlay/relocatable section dispatch, deterministic indirect-branch jump tables, `RT64`-style enhanced Vulkan/modern-GPU render decoupling. | Clean-room runtime contracts; reuse only compatible MIT/BSD/matched-GPL code. |
| **PowerPC (GC / Wii / Xbox 360 / PS3)** | `hedge-dev/XenonRecomp`, `rexglue/rexglue-sdk`, `ExpansionPak/DolRecomp`, `sp00nznet/ps3recomp` | Structured PPC-to-C++ ABI shims, jump-table recovery, HLE OS/audio/input bridges, shared memory-map helpers. | Evaluate `rexglue-sdk` and `ps3recomp` API boundaries before porting. |
| **SH4 & ARM64 (Dreamcast / Switch)** | `sp00nznet/dcrecomp`, `kaiyao7/SwitchRecomp`, `SwitchRECOMP-Dev/Switch2RECOMP`, `aharonahdoot/RecompCore` | Typed IR lifting, reusable runtime ABI layer (`RecompCore`), host-verified codegen regression suites. | Track pinned revisions; never bundle copyrighted game binaries. |

---

## 5. Transfer Matrix & License Gate

| Subsystem in `NATIVE-EMUS-PS5` | Transferable Pattern | Source Watch | Gate |
|---|---|---|---|
| **RADV / Vulkan shader pipeline** | Single-candidate compute routing, `DriverQueued` inline compile, shared pipeline/set layouts, 60-frame buffer retirement & batch drain | `tasarren/Lichii`, `lethevimlet/lichii-bc250`, `shadPS4`, `PSSwanStation` | Clean-room implementation in `ps5rt` or license-matched GPL branch |
| **ASTC / texture streaming** | Post-record wait ordering for transcode staging pools | `lethevimlet/lichii-bc250` (`4f911d95`) | Verify with synthetic staging race regression test |
| **JIT & memory safety** | Shared cross-core generation counter for code-page invalidation; W^X & fault-free guards | `lethevimlet/lichii-bc250` (`7c828ce8`), `Dynarmic`, `Lightrec` | Host + PS5 memory-contract tests before enabling JIT |
| **BIOS-free core rollout** | Add `Snes9x`, `Gambatte` (`SameBoy` MIT boot), `mGBA` (`MPL-2.0` HLE), `OpenBIOS` (`MIT`), `OpenPS2BIOS` (`MIT` watch) | `TamaribaEmu/OpenPS2BIOS`, `pcsx-redux`, `mGBA`, `melonDS` | Keep optional owner BIOS override under `/data/NATIVE-EMUS-PS5/system/<system>/` |
| **Input & QA determinism** | Automatic P2–P8 pad binding derivation, DualSense haptics/triggers, deterministic frame-step/input-replay QA | `lichii-bc250`, `pulse-of-time`, `BizHawk` | Integrate behind `ps5rt` input/QA abstractions |
| **Archive & I/O streaming** | CHD / RVZ / WUA / CSO compression + `libsmb2` / `libnfs` / `emus://` | `PCSX2`, `Dolphin`, `Cemu`, `rom-converto`, `PSSwanStation` | Read-only random-access tests on host before PS5 launch |

See also [`NATIVE-PS5-EMULATOR-SURVEY.md`](NATIVE-PS5-EMULATOR-SURVEY.md), [`BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md`](BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md), and [`../ACKNOWLEDGMENTS.md`](../ACKNOWLEDGMENTS.md).


## 5. Self-Hosted ROM Servers & PS5 Network Streaming Watch

Companion server reference table maintained alongside `SERVER-EMUS-PS5/docs/SERVER-REFERENCES.md`:

| Project | License | Role | Relevance |
|---|---|---|---|
| [rommapp/romm](https://github.com/rommapp/romm) | `AGPL-3.0` | Self-hosted ROM manager (REST/OpenAPI, saves, web player) | Catalog, cover & save-sync API patterns |
| [s0liton/RommPS](https://github.com/s0liton/RommPS) | `GPL-3.0` | PS5 RomM client with bidirectional save sync & emulator profiles | Save-sync conflict handling & multi-system shelf UX |
| [JMBeresford/retrom](https://github.com/JMBeresford/retrom) | `GPL-3.0` | Centralized multi-client game library server | Single catalog authority across devices |
| [retronas/retronas](https://github.com/retronas/retronas) | `MIT` | Retro NAS storage appliance (SMB/NFS/`ps3netsrv`/UDPBD) | Canonical folder aliases & read-only ROM roots |
| [xakep666/ps3netsrv-go](https://github.com/xakep666/ps3netsrv-go) | `MIT` | Go `ps3netsrv` rewrite with read-only default & `libchdr` | Static Go binary & CHD hunk streaming |
| [a1ex4/ownfoil](https://github.com/a1ex4/ownfoil) | `AGPL-3.0` | Library shop server with auth & LAN discovery | UDP LAN discovery inspiration |
| [sweenyxsky-oss/PS5-Network-Mounting](https://github.com/sweenyxsky-oss/PS5-Network-Mounting) | Unlicensed | In-process PS5 NFS/SMB via `--wrap` | Confirms in-process hooks beat kernel mounts |
| [XXD3V3L0P3RXX/BlackwireSMB](https://github.com/XXD3V3L0P3RXX/BlackwireSMB) | `GPL-3.0` | PS5 SMB backup streaming via sparse placeholders | Future large-disc sparse streaming study |
| [Marice/ps5-smbd](https://github.com/Marice/ps5-smbd) | `GPL-3.0` | PS5 SMB2/3 server payload | Console file management companion |
| [NathanNeurotic/PS2-Servers](https://github.com/NathanNeurotic/PS2-Servers) | `AFL-3.0` | Multi-protocol PS2 server suite | Transport benchmark baseline |
| [rtissera/libchdr](https://github.com/rtissera/libchdr) | `BSD-3-Clause` | Standalone CHDv1-v5 reader | Future hunk-level CHD streaming candidate |
