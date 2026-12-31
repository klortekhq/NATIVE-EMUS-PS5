# Native-Only, Full-Console, and BIOS-Free / Open-HLE Strategy

Date: 2026-12-28
Scope: Native PS5 architecture, full-console coverage, and BIOS-free / open-HLE policy for `NATIVE-EMUS-PS5`.

## 1. Strict Native PS5 Architecture

- Every emulator core included in `NATIVE-EMUS-PS5` MUST compile and run as native PS5 x86-64 code (either statically linked and symbol-isolated inside the unified native shelf PIE/FSELF, or built as a standalone native PS5 executable sharing the `ps5rt` and RADV/Vulkan stack).
- No Windows wrappers, translation layers, cloud streaming, or non-native runtimes are permitted as product architecture.
- Hardware-accelerated targets use native x86-64 recompilers/JITs (e.g., Dynarmic, Jit64, x86-64 SH4/EE/VU/R3000/PPC/SPU backends) and PS5 Vulkan/RADV once validated on physical hardware.
- Pure software targets present through `ps5rt` VideoOut/AudioOut/Input and must preserve symbol isolation via `frontend/tools/isolate_core.py`.

## 2. Full Console, Handheld, Computer, and Arcade Coverage

This directive expands coverage tracking beyond the earlier 60/73 baseline so no major console, handheld, microcomputer, or arcade family is silently omitted. Listing a system tracks intent; it never claims a finished or console-verified build.

| Category | Tracked hardware families |
|---|---|
| Nintendo consoles & handhelds | NES, FDS, SNES, Satellaview, Sufami Turbo, Game Boy, Game Boy Color, Game Boy Advance, Virtual Boy, Nintendo 64, 64DD, Nintendo DS, DSi, Nintendo 3DS, GameCube, Wii, Wii U, Switch |
| Sega consoles & handhelds | SG-1000, Master System, Game Gear, Mega Drive / Genesis, 32X, Sega CD / Mega-CD, Saturn, Dreamcast, Naomi, Atomiswave, Model 2 (research), Model 3 (Supermodel candidate) |
| Sony consoles & handhelds | PlayStation (PS1), PlayStation 2 (PS2), PlayStation 3 (PS3), PSP, PlayStation Vita |
| Microsoft consoles | Xbox, Xbox 360 |
| Atari consoles & computers | Atari 2600, Atari 5200, Atari 7800, Atari Lynx, Atari Jaguar, Atari ST / STE / TT / Falcon |
| NEC consoles | PC Engine / TurboGrafx-16, SuperGrafx, PC Engine CD / TurboGrafx-CD, PC-FX |
| SNK & Bandai | Neo Geo AES/MVS, Neo Geo CD, Neo Geo Pocket / Color, WonderSwan / Color |
| Other classic consoles & handhelds | Intellivision, Odyssey2 / Videopac G7000, ColecoVision, Vectrex, Fairchild Channel F, 3DO, CD-i, PokéMini, Watara Supervision, Mega Duck |
| Microcomputers & PC | Commodore 64, C128, VIC-20, Amiga OCS/ECS/AGA, MSX / MSX2, ZX Spectrum, Amstrad CPC, DOS / PC compatibles, ScummVM |
| Arcade | MAME, FinalBurn Neo (CPS-1/2/3, Neo Geo, and broad arcade boards), Supermodel |

Note: PS4 runs via Sony's native backward-compatibility environment on PS5 and PS5 is the host platform; neither is an emulated guest target.

## 3. BIOS-Free / Open-HLE-First Policy

**Hard rule:** Copyrighted proprietary BIOS images, console firmware dumps, and private cryptographic keys (`prod.keys`, `title.keys`, `console.keys`) MUST NEVER be downloaded, bundled, committed, or embedded in `.exfat` packages. `frontend/tools/package_exfat.py` enforces rejection of private key filenames.

Where technically and legally feasible, avoid requiring user-supplied BIOS files by defaulting to natively BIOS-free cores or clean-room / open-source HLE BIOS replacements, while keeping optional owner-provided BIOS drop-in paths under `/data/NATIVE-EMUS-PS5/system/<system>/` for maximum accuracy or compatibility when desired.

### Tier A — Natively BIOS-Free (no BIOS required)

- **NES / Famicom** (`FCEUmm` / `Mesen 2`)
- **SNES / Super Famicom** (`Snes9x`)
- **Game Boy / Game Boy Color** (`Gambatte` / `SameBoy` MIT boot ROMs)
- **SG-1000, Master System, Game Gear, Mega Drive / Genesis, 32X** (`Genesis Plus GX` / `PicoDrive`)
- **Nintendo 64** (`Mupen64Plus`)
- **Atari 2600, Atari 7800, Atari Jaguar** (`Stella`, `ProSystem`, `Virtual Jaguar`)
- **Virtual Boy** (`Beetle VB`)
- **Neo Geo Pocket / Color** (`Beetle NeoPop`)
- **WonderSwan / Color** (`Beetle WonderSwan`)
- **Vectrex** (`vecx`)
- **PokéMini** (`PokeMini`)
- **PSP** (`PPSSPP` — 100% HLE)
- **GameCube / Wii** (`Dolphin` — IPL-HLE + DSP-HLE)
- **Wii U** (`Cemu` — HLE)
- **Nintendo 3DS** (`Azahar` — HLE)
- **PlayStation Vita** (`Vita3K` — HLE)
- **Xbox 360** (`Xenia` — 100% HLE)
- **DOS / PC compatibles** (`DOSBox Staging` — HLE)

### Tier B — Open-Source Clean-Room BIOS / HLE Replacements (optional owner BIOS override)

- **Game Boy Advance** (`mGBA` built-in MPL-2.0 HLE BIOS)
- **Nintendo DS / DSi** (`melonDS` GPL-3.0 FreeBIOS; evaluate alongside `DeSmuME`)
- **PlayStation (PS1)** (`PCSX-Redux` MIT OpenBIOS / `SwanStation` HLE evaluation; optional owner BIOS for strict edge-case titles)
- **Dreamcast** (`Flycast` built-in HLE BIOS)
- **Atari 5200** (`AltirraOS` open-source replacement)
- **Atari ST / STE / TT / Falcon** (`EmuTOS` GPL-2.0)
- **Atari Lynx** (HLE boot path in libretro/Beetle Lynx variants)
- **Amiga OCS/ECS/AGA** (`AROS` open Kickstart replacement)
- **MSX / MSX2** (`C-BIOS` BSD-2-Clause)
- **ZX Spectrum** (`OpenSE BASIC`)
- **Sega Saturn** (HLE boot option where supported by the chosen core + optional owner BIOS override)
- **Intellivision** (`FreeIntv` — evaluate clean-room `MiniExec` / `MiniGrom` replacements + optional owner BIOS override)

### Tier C — Legitimate Owner-Supplied BIOS / Firmware / Keys Required (honest exceptions)

Never bundled and never fetched; user places legitimate own dumps in `/data/NATIVE-EMUS-PS5/system/<system>/` without blocking any Tier A/B system:

- **PlayStation 2** (`PCSX2` commercial games; actively tracking [`TamaribaEmu/OpenPS2BIOS`](https://github.com/TamaribaEmu/OpenPS2BIOS), `MIT`, experimental clean-room replacement)
- **PlayStation 3** (`RPCS3` — official `PS3UPDAT.PUP` firmware)
- **Nintendo Switch** (owner `prod.keys` and firmware)
- **Xbox** (`xemu` — MCPX / BIOS / HDD image)
- **Optical / arcade BIOSes where HLE is incomplete:** Sega CD / Mega-CD, PC Engine CD / TurboGrafx-CD, PC-FX, 3DO, CD-i, Odyssey2 / Videopac (`o2rom.bin` in `O2EM`), Neo Geo AES/MVS/CD, and select MAME arcade sets.

## 4. Priority Integration & Reference Assimilation Sequence

All upstream adaptations must record source URL, pinned revision, license, compatibility, and verification evidence (never copying incompatible code):

1. **Immediate multi-core baseline (this cycle):** 4 pure-C isolated cores / 7 systems (`FCEUmm:nes`, `Genesis Plus GX:sg1000,mastersystem,gamegear,megadrive`, `FreeIntv:intellivision`, `O2EM:odyssey2`) cross-built with verified PS5 SDK `v0.42`, finalized with `--magic 0x1D3D154F`, packaged as 64 KiB `.exfat`, and smoke-tested on physical PS5 (`NEQA00001`).
2. **Next P1 static/native cores:** `Snes9x`, `Gambatte` (with MIT boot ROM option), `mGBA` (MPL-2.0 HLE BIOS), `Beetle PSX HW + Lightrec` (evaluate MIT `OpenBIOS`), `melonDS` (GPL-3.0 `FreeBIOS`), `Flycast` (HLE BIOS), `Dolphin` (IPL/DSP HLE), and `PPSSPP` (100% HLE).
3. **Shared GPU / runtime / upstream reference assimilation:**
   - `PSSwanStation build34` (`PPSA99248`): GPU wait race fix, submit thread, and Mesa 2026-12-28 RADV updates.
   - `Eglantine-Community v1.2.0` + `tasarren/Lichii`: `ScratchBuffer`, `PipelineLayoutCache`, and `TextureCache` fixes.
   - `PS5_Mariachii` + `nxformat V1.0.4`, `premohq/PS5CEMU-HAR`, and `ps5-payload-dev/sdk v0.50` upgrade assessment.
   - Recompilation references: `RecompCore`, `rexglue-sdk`, `Retro-Runtime`, `ps3recomp`, and `PS2Recomp`.
   - Full ecosystem comparison and credits: [`NATIVE-PS5-EMULATOR-SURVEY.md`](NATIVE-PS5-EMULATOR-SURVEY.md), [`PC-EMULATOR-AND-FORK-WATCH.md`](PC-EMULATOR-AND-FORK-WATCH.md), and [`../ACKNOWLEDGMENTS.md`](../ACKNOWLEDGMENTS.md).
4. **Compatibility & honest reporting:** Every system transitions from tracked -> cross-built -> host-tested -> console-smoke -> gameplay-verified strictly via recorded evidence (`result.tsv`, logs, hashes).
