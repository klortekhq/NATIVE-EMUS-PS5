# Acknowledgments

`NATIVE-EMUS-PS5` exists thanks to the remarkable work of open-source emulator
authors, PlayStation 5 homebrew developers, graphics driver engineers, clean-room
BIOS authors, and preservation researchers. We are deeply grateful to everyone
below for sharing their knowledge, code, tools, and documentation with the
community.

Every project listed here retains its own copyright, trademarks, and license.
Listing a project honors its contribution and does not imply endorsement,
affiliation, or bundling of its code inside this repository.

## PlayStation 5 SDK, Tooling & Homebrew Ecosystem

- **[John Törnblom](https://github.com/john-tornblom) & [ps5-payload-dev](https://github.com/ps5-payload-dev)** — public `ps5-payload-dev/sdk`, `elfldr`, and foundational PS5 homebrew tooling.
- **[libre-sce-dev](https://github.com/libre-sce-dev/sdk)** — open-source PS4/PS5 homebrew SDK built with stock LLVM/Clang.
- **pacbrew** — reusable PS5 ports and toolchain libraries.
- **BlackBearReloaded** — `ps5-native-app-boilerplate` (`GPL-3.0-or-later`; source of `tools/ps5/native_app_crt.cpp` native `_start` startup), `ps5-opengl`, `ProsperoEden`, and `ProsperoLight` native application runtime research.
- **Drakmor** — preserving `drakmor/ps5-native-app-boilerplate` and community PS5 homebrew infrastructure.
- **[PSBrew](https://github.com/PSBrew/MkPFS)** — `MkPFS` exFAT/PFS image packing and verification utility.
- **VoidWhisper, Gezine, Earthonion, and EchoStretch** — foundational PS5 homebrew, mounting, and runtime ecosystem engineering.
- **[BrinooTk](https://github.com/BrinooTk)** — `castation` runtime workspace and native PS5 Xenia bring-up research.
- **[strongt1me](https://github.com/strongt1me/PS5-Dump-Image-Converter)**, **[Rufidj](https://github.com/Rufidj/ps5link-sdk)**, **[SvenGDK](https://github.com/SvenGDK/SharpProspero)**, and **[heydemoura](https://github.com/heydemoura/ps5-forwarder-format)** — packaging, forwarder format, and SDK research.

## Native PS5 Emulators, Vulkan/RADV & Porting Pioneers

- **[Swordpdf](https://github.com/Swordpdf)** — `PS5SX2`, `PS5SX3`, `PS5SXP`, `ps5-framegen`, `ps5-fgng`, and crash-triage methodology for native PS5 ports.
- **[premohq](https://github.com/premohq), [JMUtechnologies](https://github.com/JMUtechnologies), and [Phononenom](https://github.com/Phononenom)** — `PlayTendoh`, `PS5CEMU`, and `PS5CEMU-HAR`.
- **[Press5elect](https://github.com/Press5elect)** — `PSSwanStation`, `PSFlyCast`, and `PS5_VKHomebrewUI` *(respecting GPL-3.0 Section 7(b) attribution requirements for any derived or adapted work)*.
- **[elripalda](https://github.com/elripalda)** — `Porpoise`, `RecompStore`, and native recompilation packaging on PS5.
- **[mihawk-99](https://github.com/mihawk-99)** — `PS5_RetroArch`, `PS5_Mariachii`, and pioneering PS5 Mesa/RADV, LLVM, Dynarmic, and emulator porting research.
- **[heydemoura](https://github.com/heydemoura) & Djihads80** — `Eglantine` and `EglantinePS5`.
- **Eglantine-Community & tasarren (`Lichii`)** — Vulkan pipeline layout cache, scratch-buffer recovery, and texture budget improvements.
- **[niakw](https://github.com/niakw)** — `ProsperoEden-Encore` testing, overrides, and packaging work.
- **[BrinooTk](https://github.com/BrinooTk/PS5X360) & [QuietOrbitLabs](https://github.com/QuietOrbitLabs/PS5X360-FDE-Fix)** — native Xbox 360 PS5 bring-up and JIT FDE frame-registration fix *(MIT)*.
- **[ZiZc3](https://github.com/ZiZc3/XPSemu)** — original Xbox porting research on PS5.
- **[kamb205](https://github.com/kamb205/KB-RPCS3)** — native PS3 RPCS3 alpha bring-up research on PS5.
- **[tsuramatsu1](https://github.com/tsuramatsu1/psp5)** and **[OpenAGC](https://github.com/OpenAGC/ps5-ppsspp)** — native PSP/PPSSPP PS5 ports.
- **[TheRealRetro](https://github.com/TheRealRetro/mupen64plus-ps5)** — native N64 (`mupen64plus-core 2.6.0`) PS5 application.
- **[thereal47Ronin](https://github.com/thereal47Ronin/GBAR5)** and **[DevVeda](https://github.com/DevVeda/gb5)** — native GBA PS5 integration and launchers.
- **[Oliv3rmoon](https://github.com/Oliv3rmoon/Mandrake)** and **darkxex (`SwanStationPS5`)** — PS1 native PS5 port research.
- **[kimiboy1](https://github.com/kimiboy1/Yermuki-ps5)** — native Sega Saturn PS5 port/shell research.
- **[mpereiraesaa](https://github.com/mpereiraesaa)** — `ps5-vulkan` and `ps5-agc-gears` native GPU/WSI research.
- **[Phi1ow](https://github.com/Phi1ow/mkwii-ps5)** and **[boykopovar](https://github.com/boykopovar/AnyPS5)** — virtual memory, cooperative context switching, and PS5 interoperability engineering.
- **[Vampinity](https://github.com/Vampinity/GreenHatBoy)** and **[Gabominated](https://github.com/Gabominated/PCSX2)** — PS5 hardware test logs and game compatibility patches.
- **[s0liton](https://github.com/s0liton/RommPS)**, **[MHariSrinivas0369-03](https://github.com/MHariSrinivas0369-03/romm-ps5-client)**, **DualSenseClient**, **[slashbot28](https://github.com/slashbot28/PS5-Xbox360-Wireless-Receiver)**, **[Lilpez](https://github.com/Lilpez/GuitarBridge)**, **[sainsaji](https://github.com/sainsaji/EVO-PLAYER-PS5)**, **[iStark](https://github.com/iStark/PS5PCEM)**, and **[cptlamarca](https://github.com/cptlamarca/RecompTrophy)** — controller bridges, RomM save sync, media/PC emulation, and trophy utilities.

## Upstream Emulator Engines & Libretro Community

Sincere thanks to the Libretro / RetroArch team (`libretro.h`, `libretro-common`,
core definitions, and build infrastructure) and every upstream emulator team:

- **8/16-bit & classic consoles:** `FCEUmm`, `Mesen 2` (`SourMesen`), `Snes9x`, `Genesis Plus GX` (`ekeeke`), `PicoDrive` (`notaz`), `Gambatte`, `SameBoy` (`LIJI32`), `mGBA` (`endrift` / `mgba-emu`), `FreeIntv`, `O2EM`, `Stella`, `Atari800`, `ProSystem`, `Virtual Jaguar`, `Beetle VB`, `Beetle NeoPop`, `Beetle WonderSwan`, `Beetle PCE`, `Beetle PC-FX`, `Gearcoleco`, `Opera`, and `vecx`.
- **3D consoles & handhelds:** `Mednafen` & `Beetle PSX HW` / `Beetle Saturn`, `Lightrec` (`Paul Cercueil`), `GNU Lightning`, `DuckStation` (`Connor McLaughlin / stenzek`), `SwanStation`, `PCSX2`, `Flycast` (`flyinghead`), `Dolphin`, `Mupen64Plus`, `PPSSPP` (`hrydgard`), `RPCS3`, `Vita3K`, `Cemu`, `Azahar`, `DeSmuME`, `melonDS`, `xemu`, `Xenia` / `Xenia Canary`, and `Dynarmic`.
- **Microcomputers, PC & arcade:** `Hatari`, `VICE`, `PUAE`, `blueMSX`, `Fuse`, `DOSBox Staging`, `DOSBox Pure`, `ScummVM`, `MAME`, `FinalBurn Neo`, and `Supermodel`.

## Open-Source Clean-Room BIOS & HLE Projects

Thank you to the teams making BIOS-free, legally redistributable emulation possible:

- `mGBA` built-in HLE BIOS (`MPL-2.0`)
- `melonDS` FreeBIOS (`GPL-3.0`)
- [`TamaribaEmu/OpenPS2BIOS`](https://github.com/TamaribaEmu/OpenPS2BIOS) (`MIT`, experimental PS2 replacement)
- [`pcsx-redux/pcsx-redux`](https://github.com/pcsx-redux/pcsx-redux) OpenBIOS (`MIT`)
- `SameBoy` boot ROMs (`MIT`)
- `Flycast` built-in HLE BIOS
- `Dolphin` IPL-HLE and DSP-HLE
- `PPSSPP` and `Xenia` HLE runtime layers
- `AltirraOS`, `EmuTOS` (`GPL-2.0`), `AROS` Kickstart, `C-BIOS` (`BSD-2-Clause`), and `OpenSE BASIC`

## Cross-Platform PC Emulators & Community Fork Contributors

Special thanks to the cross-platform emulator teams and community fork maintainers whose open engineering advances shader compilation, RADV/Vulkan stability, memory safety, and BIOS-free research:

- **[Tasa (`tasarren`)](https://github.com/tasarren)** — `Lichii` single-candidate compute routing, `DriverQueued` inline compilation, shader-job memory tracing, `lichii-dlss` (`MIT`), and `vkd3d-proton` watch branches.
- **[zortos293](https://github.com/zortos293)** (`Lichii`, `Lichii-Rewrite`, `Lichii-rust`, `XSEmu`), **[lethevimlet](https://github.com/lethevimlet/lichii-bc250)** (RADV `GFX1013` GPU/ASTC/JIT fixes), **[Frizti](https://github.com/Frizti/Fritchii)**, **[BuildCraft-Team](https://github.com/BuildCraft-Team/lichii-dusk)**, **[Shakoquo](https://github.com/Shakoquo/Lichii-sharkiix-version)**, **[Syyrhc](https://github.com/Syyrhc/Lichii-Ally)**, **[justr4mzi](https://github.com/justr4mzi/hortensia)**, **[Yousofalali](https://github.com/Yousofalali/guarana)**, and **[Balemuni](https://github.com/Balemuni/pulse-of-time)**.
- **[shadps4-emu](https://github.com/shadps4-emu/shadPS4)**, **[FelipePrado0](https://github.com/FelipePrado0/SpartanPort)**, **[DiscoStarslayer](https://github.com/DiscoStarslayer/pcsx2-reliquary)**, **[AzaharPlus](https://github.com/AzaharPlus/AzaharPlus)**, **[JesseTG](https://github.com/JesseTG/melonds-ds)**, **[hydr0fx](https://github.com/hydr0fx/melonDS-Multiplayer)**, **[nckstwrt](https://github.com/nckstwrt/Vita3K-Plus)**, **[ymir-emu](https://github.com/ymir-emu/Ymir)**, **[gopher64](https://github.com/gopher64/gopher64)**, **[ares-emulator](https://github.com/ares-emulator/ares)**, **[skylersaleh](https://github.com/skylersaleh/SkyEmu)**, **[86Box](https://github.com/86Box/86Box)**, **[TASEmulators](https://github.com/TASEmulators/BizHawk)**, and **[DevYukine](https://github.com/DevYukine/rom-converto)**.
- **PS5 graphics & recompilation community:** **[Cloudiny](https://github.com/Cloudiny)**, **[Nazky](https://github.com/Nazky/plume-ps5)**, **[BlackBearRevived](https://github.com/BlackBearRevived/ps5-opengl)**, **[N64Recomp](https://github.com/N64Recomp/N64Recomp)**, and **[hedge-dev](https://github.com/hedge-dev/XenonRecomp)**.

## Networking, Shaders, Recompilation & UI Ecosystem

- **[Ronnie Sahlberg](https://github.com/sahlberg)** — `libsmb2` and `libnfs`.
- **[RetroAchievements](https://github.com/RetroAchievements/rcheevos)** — `rcheevos`, plus `glslang`, `mbedTLS`, and `slang-shaders`.
- **[RetroPortingToolKit](https://github.com/RetroPortingToolKit)** (`Retro-Runtime`, `psxrecomp`, `snesrecomp`, `ndsrecomp`), **[sp00nznet](https://github.com/sp00nznet/ps3recomp)**, **[ran-j](https://github.com/ran-j/PS2Recomp)**, **[aharonahdoot](https://github.com/aharonahdoot/RecompCore)**, **[rexglue](https://github.com/rexglue/rexglue-sdk)**, and **[Nio03](https://github.com/Nio03/unricopie)** — static recompilation and runtime research.
- **UI & metadata references:** `Boxshelf` (`neemanejad`), `iBox` (`atzski`), `PyroCade` (`Pyrodrifter`), `Game Stash` (`tayyab3245`), `NeoStation Theme Designer`, `Orion Media Center` (`XeN-Made`), `Libretro Thumbnails`, `ScreenScraper`, `Wikidata`, `Zacksly`, and `Lexend` (`SIL OFL 1.1`).

## Trademarks & Disclaimer

`PlayStation` and `PS5` are trademarks of Sony Interactive Entertainment Inc.
Console, handheld, and game platform names belong to their respective owners
and are used strictly to describe emulation compatibility. `NATIVE-EMUS-PS5` is
an independent homebrew project with no affiliation with or endorsement from
Sony Interactive Entertainment, Nintendo, Sega, Microsoft, or any third-party
platform holder.
