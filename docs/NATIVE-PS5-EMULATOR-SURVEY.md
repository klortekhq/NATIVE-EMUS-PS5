# Native PS5 Emulator Ecosystem Survey

Last reviewed: 2026-12-28

This engineering survey catalogs existing native PlayStation 5 emulators,
companion runtimes, and platform tooling verified through public GitHub
metadata and build manifests, focusing on what can legally and technically
improve `NATIVE-EMUS-PS5` while honoring licenses, attribution, and BIOS-free
goals.

> **Disclaimer:** Listing a repository or build milestone below reflects public
> metadata or published manifests as of 2026-12-28, not independent gameplay
> certification by `NATIVE-EMUS-PS5`. Commercial BIOS dumps, firmware, keys, and
> game data are never adopted or distributed.

## 1. Existing Native PS5 Emulators & Multi-System Suites

| Project | Repository | Scope / Engine | License / Terms | BIOS / HLE Posture | Key Technical Takeaways |
|---|---|---|---|---|---|
| **PlayTendoh** | `premohq/PlayTendoh` | 21 systems (`Cemu`, `Azahar`, `melonDS`, `Eden`, `Eglantine`, `Dolphin`, libretro) | `GPL-3.0-or-later` (derived cores keep own licenses) | HLE-first for GC/Wii, Wii U, 3DS, DS (`FreeBIOS`), classics | Unified TV/DualSense launcher, 31 languages, sandbox elevation, crash-triage guide, `drakmor/ps5-native-app-boilerplate` fetch |
| **PS5_RetroArch** | `mihawk-99/PS5_RetroArch` | 35+ libretro cores / 44+ systems | `GPL-3.0` (cores keep own licenses) | Tier A/B BIOS-free where supported; optional user BIOS | Proven PS5 ABI coverage for `FCEUmm`, `Snes9x`, `mGBA`, `Genesis Plus GX`, `PicoDrive`, `Beetle` cores, `Mupen64Plus-Next`, `PPSSPP`, `Dolphin`, `Flycast`, `melonDS DS`, `DOSBox Pure`, `ScummVM` |
| **PS5SX2** | `Swordpdf/PS5SX2` | PS2 (`PCSX2`, x86-64 JIT + Vulkan) | `GPL-3.0` (review vendored parts) | User-supplied PS2 BIOS | Mature PS5 JIT mappings, Zen 2 tuning, flexible-memory shim, CHD/ISO/NFS support, crash triage |
| **PS4SX2** | `iHaiDeeZ/PS4SX2` | PS2 (PS4 port built on `PS5SX2`) | `GPL-3.0` | PS2 BIOS / `OpenPS2BIOS` watch | Cross-console AMD APU fix parity with `PS5SX2` |
| **PS5SX3** | `Swordpdf/PS5SX3` | PS3 (`RPCS3`, LLVM + Vulkan/RADV) | `GPL-2.0` | User-supplied official PS3 firmware | Standard vs fast-build A/B approach, FSR3 path replacing earlier frame-gen |
| **KB-RPCS3** | `kamb205/KB-RPCS3` | PS3 (`RPCS3` alpha) | `NOASSERTION` (audit required) | User-supplied official PS3 firmware | Secondary reference for PS3 thread/memory bring-up |
| **PS5SXP** | `Swordpdf/PS5SXP` | PSP (`PPSSPP`) | `GPL-3.0` | 100% HLE (no BIOS needed) | Native standalone packaging, installer helper, CHD/ISO support |
| **psp5** | `tsuramatsu1/psp5` | PSP (`PPSSPP`) | `NOASSERTION` (audit required) | 100% HLE | Alternative native PSP bring-up reference |
| **ps5-ppsspp** | `OpenAGC/ps5-ppsspp` | PSP (`PPSSPP`) | Aggregate review pending | 100% HLE | Early PS5 PPSSPP integration reference |
| **Porpoise** | `elripalda/Porpoise` | GameCube & Wii (`Dolphin` 2612) | `GPL-3.0` (Dolphin `GPL-2.0-or-later`) | IPL-HLE + DSP-HLE (no user BIOS needed) | Cover-flow UI, memory cards, CISO/WBFS/RVZ support, clean PS5 `param.json` / `libc.prx` layout |
| **PSSwanStation** | `Press5elect/PSSwanStation` | PS1 (`SwanStation` / `DuckStation` lineage) | `GPL-3.0-or-later` + **Sec 7(b) attribution** | User BIOS or HLE/open-BIOS evaluation | Build 33/34: RADV GPU wait-race fix, dedicated submit thread, `PS5_VKHomebrewUI`, `libsmb2`, `libnfs`, `rcheevos v12.5.0`, `glslang 16.7.0`, `mbedTLS 3.6.8`, `slang-shaders`, `sandbox-elevator` / `notify-relay` |
| **Mandrake** | `Oliv3rmoon/Mandrake` | PS1 (`SwanStation` & `Beetle PSX`, `darkxex` lineage) | `GPL-3.0` | User BIOS / HLE evaluation | Dual-engine PS1 comparison reference |
| **PSFlyCast** | `Press5elect/PSFlyCast` | Dreamcast, NAOMI, NAOMI 2, Atomiswave (`Flycast`) | `GPL-3.0` + **Sec 7(b) attribution** | Built-in HLE BIOS (optional user BIOS) | v1.4.5/v1.4.6: RADV `radv-psflycast`, CHD/SMB, VMU, audio regression fixes, `notify-relay` |
| **EglantinePS5** | `heydemoura/EglantinePS5` | Switch / Switch 2 (`Eglantine` / `Eden`) | `GPL-3.0` | User firmware/keys | Native video/audio/DualSense/saves, Eden multiplayer rooms, forwarder format |
| **PS5_Mariachii** | `mihawk-99/PS5_Mariachii` | Switch 2 (independent C++ core) | `GPL-3.0` | User firmware/keys | Independent NX2 architecture, bounded texture cache budgeting |
| **ProsperoEden-Encore** | `niakw/ProsperoEden-Encore` | Switch 1 & 2 (`Eden` fork) | `GPL-3.0` | User firmware/keys | Per-game override profiles, compressed container handling, automated test-bench companion |
| **Lichii / Eglantine-Community** | `Eglantine-Community` / `tasarren` | Switch / Switch 2 runtime improvements | Review per file (`GPL-3.0` family) | User firmware/keys | `ScratchBuffer` recovery, `PipelineLayoutCache` deduplication, `TextureCache` budget enforcement |
| **XPSemu** | `ZiZc3/XPSemu` | Original Xbox (`xemu`) | `GPL-3.0` (QEMU `GPL-2.0` + third-party audit) | User MCPX/BIOS/HDD | Original Xbox XISO/Redump handling, memory/PAL/NTSC profiles |
| **PS5X360** | `BrinooTk/PS5X360` | Xbox 360 (`Xenia Canary`) | **`MIT`** | 100% HLE (no BIOS needed) | Permissive native audio, DualSense, RADV Vulkan, STFS DLC & title-update staging (`000B0000`) |
| **PS5X360-FDE-Fix** | `QuietOrbitLabs/PS5X360-FDE-Fix` | Xbox 360 JIT patch | **`MIT`** | N/A | Tested JIT FDE frame-registration correction with regression tests |
| **mupen64plus-ps5** | `TheRealRetro/mupen64plus-ps5` | N64 (`mupen64plus-core 2.6.0`) | `GPL-3.0` | No BIOS needed | Native dynarec, DualSense rumble, cover shelf UI |
| **GBAR5** | `thereal47Ronin/GBAR5` | GBA (`mGBA`) | `GPL-3.0` (`mGBA` is `MPL-2.0`) | `mGBA` built-in `MPL-2.0` HLE BIOS | Native app shell, RetroAchievements, cheats, saves |
| **gb5** | `DevVeda/gb5` | GBA forwarder/launcher | `GPL-3.0` | HLE BIOS | Per-game home-screen launch pattern |
| **Yermuki-ps5** | `kimiboy1/Yermuki-ps5` | Sega Saturn | `NOASSERTION` (audit required) | HLE option vs user BIOS | Native Saturn shell reference |
| **PS5PCEM** | `iStark/PS5PCEM` | Classic PC emulation | `GPL-3.0` | System-dependent | x86 PC emulation integration reference |

## 2. Companion PS5 SDKs, Drivers & Utilities

| Project | Repository | License | Value for `NATIVE-EMUS-PS5` |
|---|---|---|---|
| **ps5-payload-dev/sdk** | `ps5-payload-dev/sdk` | `GPL-3.0` | Public PS5 cross-compilation toolchain (`v0.50` upgrade assessment vs current `v0.42` pin) |
| **libre-sce-dev/sdk** | `libre-sce-dev/sdk` | `GPL-3.0` | Alternative stock LLVM/Clang open-source PS4/PS5 SDK |
| **ps5-native-app-boilerplate** | `drakmor/ps5-native-app-boilerplate` | `GPL-3.0` | Active preserved copy of `ps5-native-tool`, `ps5-pie.ld`, and `libc.prx` pipeline |
| **ps5-vulkan** | `mpereiraesaa/ps5-vulkan` | `GPL-3.0` | Active public native PS5 Vulkan/RADV & WSI reference |
| **ps5-framegen / ps5-fgng** | `Swordpdf/ps5-framegen`, `Swordpdf/ps5-fgng` | `GPL-3.0` | Optional Vulkan frame interpolation (keep disabled by default to preserve latency) |
| **RommPS / romm-ps5-client** | `s0liton/RommPS`, `MHariSrinivas0369-03/romm-ps5-client` | `GPL-3.0` / `NONE` | Bi-directional save/state sync and profile mapping patterns |
| **GreenHatBoy** | `Vampinity/GreenHatBoy` | `GPL-3.0` | Base PS5 emulator test logs and patch regression methodology |
| **RecompStore** | `elripalda/RecompStore` | `GPL-3.0` | Packaging/update distribution metadata reference |
| **DualSense / USB Bridges** | `slashbot28/PS5-Xbox360-Wireless-Receiver`, `Lilpez/GuitarBridge` | `GPL-3.0` | Wireless Xbox 360 receiver and USB guitar input compatibility |

## 3. Prioritized Technical Rescue Backlog

1. **Reproducible toolchain & packaging:**
   - Pin and verify `drakmor/ps5-native-app-boilerplate` as the active mirror for `ps5-native-tool` / `ps5-pie.ld` checks.
   - Evaluate upgrading the CI/local build baseline from `ps5-payload-dev/sdk v0.42` to `v0.50` and benchmark against `libre-sce-dev/sdk`.
2. **BIOS-free / open-HLE P1 core expansion:**
   - Static/native shelf additions next: `Snes9x` (BIOS-free), `Gambatte` + `SameBoy` `MIT` boot ROMs, `mGBA` (`MPL-2.0` HLE BIOS, validated concept via `GBAR5`), `Beetle PSX HW` / `SwanStation` + `PCSX-Redux` `MIT` `OpenBIOS` evaluation, `melonDS` (`GPL-3.0` `FreeBIOS`, validated via `PlayTendoh`), `Flycast` (HLE BIOS), `Dolphin` (IPL/DSP HLE), `PPSSPP` (100% HLE), `Mupen64Plus` (`mupen64plus-core 2.6.0`), and `PS5X360` + `PS5X360-FDE-Fix` (`MIT`, 100% HLE).
   - Keep `PS5_RetroArch`'s proven 35-core map as a parity checklist for secondary classic systems (`Stella`, `A5200`/`AltirraOS`, `ProSystem`, `Handy`, `Virtual Jaguar`, `Beetle PCE/PC-FX/NGP/WSwan/VB`, `Opera`, `PUAE`/`AROS`, `VICE`, `DOSBox Pure`, `ScummVM`).
3. **Shared Vulkan/RADV & GPU pipeline hardening:**
   - Adopt clean-room equivalents or license-compatible fixes for the RADV GPU wait race and dedicated submit thread documented by `PSSwanStation` build 34.
   - Integrate `PipelineLayoutCache` deduplication, `ScratchBuffer` recovery, and bounded `TextureCache` budgets validated across `Eglantine-Community`, `Lichii`, and `PS5_Mariachii`.
   - Standardize shader toolchain pinning around `glslang 16.7.0` and `slang-shaders`, keeping frame generation (`FSR3` / `ps5-framegen`) strictly optional per game.
4. **Runtime, networking, achievements & diagnostics:**
   - Combine `emus://` with `libsmb2` and `libnfs` (`Ronnie Sahlberg`) random-access backends.
   - Evaluate `rcheevos v12.5.0` + `mbedTLS 3.6.8` for opt-in RetroAchievements support.
   - Document `sandbox-elevator` / `notify-relay`, `ps5-forwarder-format`, and `Swordpdf` crash-triage practices cleanly.
5. **Strict license & clean-room compliance:**
   - Never copy `GPL-3.0` code into permissive modules (`MIT`/`BSD`/`MPL-2.0`).
   - Always retain `Press5elect`'s `GPL-3.0` Section 7(b) attribution notice if adapting code from `PSSwanStation` or `PSFlyCast` under `GPL-3.0`.
   - Treat `NOASSERTION` repositories as behavioral/architectural references only until individual file licenses are verified.
   - Require reproducible build output and physical hardware verification before promoting any engine status.

See [`BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md`](BIOS-FREE-AND-FULL-CONSOLE-STRATEGY.md), [`PC-EMULATOR-AND-FORK-WATCH.md`](PC-EMULATOR-AND-FORK-WATCH.md), and [`../ACKNOWLEDGMENTS.md`](../ACKNOWLEDGMENTS.md).
