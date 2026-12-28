# Focused source review: PS5, recompilation and arcade
Status: PARTIAL. Date: 2026-12-28. No upstream code imported.

## PS5 RHI: plume
Reviewed [Makefile](https://github.com/Nazky/plume-ps5/blob/c78514ff05194d52b4726e994be258642c575ecd/Makefile),
[interface](https://github.com/Nazky/plume-ps5/blob/c78514ff05194d52b4726e994be258642c575ecd/plume_render_interface.h)
and LICENSE at c78514ff. File license is MIT, renderbag and contributors;
dependency licenses still require separate review.
The Makefile builds a static archive from Vulkan, volk and SPIRV-Reflect objects,
targets x86_64-sie-ps5, enables emulated TLS and disables stack protection.
Its SDK target can clone/install mihawk-99/PS5_PayloadSDK at a pinned revision if
the SDK header is absent. This is different from the project's explicit SDK
requirement and must not be run as an implicit dependency installer.
The interface separates texture acquisition, semaphore waits, queue submission and
fence completion. A future adapter must own these lifetimes rather than equating
present() with completion. Device capabilities gate refresh-rate access. Keep the
VideoOut presenter until those paths have physical evidence; the interface alone
does not establish working Vulkan. No renderer was replaced.

## N64Recomp: configuration and title-specific generation
Reviewed LICENSE (MIT, Wiseguy), src/config.h and the complete src/config.cpp
at [598ce208](https://github.com/N64Recomp/N64Recomp/blob/598ce2080004a5672d604dceadbda436045307b7/src/config.cpp).
The complete implementation was fetched as a single pinned file after the plugin's
large-response file export failed; no clone or toolchain installation occurred.
Snapshot SHA-256: 6e3ab1c527bc05c77bf239ebe3101c0777fe008ef6a94f609425dcd616171b37.

Config.cpp resolves paths relative to its config, checks positive output group size
(default 50 functions per output), and restricts data reference symbols to ELF mode
with function reference symbols (lines 435–498). Symbol loading checks word alignment
and ROM extent before reading function words (611–631). Relocation parsing accepts
an explicit subset of relocation kinds (668–669). These are concrete build-manifest
and validation requirements, not universal ROM loading.
Application: any future recompilation adapter needs an exact input-content revision,
symbol/config identity, generator revision and runtime version. Keep generated
function outputs outside the transport server; the server must not execute configs,
patch hooks or arbitrary compilation commands. No game code or assets were generated.
Strict patch configuration is an offline build concern, never permission to apply
a downloaded manifest during native shelf launch.

## TeknoParrot / OpenParrot
Reviewed [premake5.lua](https://github.com/teknogods/OpenParrot/blob/fc8ba632e1f67c5c340ff88f30efca743e8d38f5/OpenParrot/premake5.lua)
at fc8ba632. It builds a C++ SharedLib, links MinHook/udis86, adds x64 assembly and
copies DLL outputs using Windows build commands. This concretely rules out treating
it as a portable PS5 libretro archive.
The metadata importer must remain a data-only boundary. It already whitelists
descriptive fields and omits executable fields. Review identified two local issues:
the input size limit was checked after allocating the entire file, and the byte
DTD/entity guard did not recognize UTF-16 declarations accepted by ElementTree.
The original local implementation now reads at most 1 MiB + one sentinel byte and
checks declaration bytes with NUL padding removed before parsing. Valid UTF-16
metadata remains accepted. Tests cover UTF-8/16/16-BE/32 declarations, oversized
input, valid UTF-16 and continued omission of executable fields.
No hooking, game-detection or protection-related code was adopted.
OpenParrot API classification remains GPL-3.0; this review grants no import approval.
NOASSERTION and inaccessible references remain explicitly prohibited for reuse
until per-file licensing is resolved.

## Physical QA diagnosis
The private adapter verifies local executable identity, deployment metadata,
remote exFAT size/hash, ShellUI focus and a title mention in current ShadowMountPlus
debug.log. The last condition is a weak historical presence check rather than a
mount query, but it remains enforced unchanged.
Read-only evidence shows debug.log.1 contains the prior NEQA00001 install, launches
and orderly runtime unmount after exit. The current debug.log begins with a fresh
ShadowMountPlus startup and contains no QA title. The installed mount_img.lnk still
points to the expected QA image, whose size/hash previously passed preflight.
Log rotation/restart therefore explains the missing mention; absence of the title
in the current log does not by itself prove a corrupt image or missing installation.
There was no new launch, rescan, image rename, console reboot or service edit.

A current-gate-compliant isolated QA rescan/refresh must be established through the
existing ShadowMount workflow before launching; do not copy old log lines into the
new log or weaken verification. The collector also uses a byte offset into debug.log,
so rotation during a future run needs explicit handling before trusting crash coverage.
Other-core fixtures and physical streaming remain open. The current core_smoke loads
local fixture paths; a streaming test needs a separately measured remote-I/O path.
Human visual/audio/input inspection and sustained gameplay remain separate criteria.

## Validation and remaining work
Targeted Python integration suite: six discovered, five PASS and one ELF-tools SKIP
on NAS. git diff --check passes. No broader test rerun is implied.
Source snapshots and pre-edit bundle are outside the repository in the NAS backup;
private console logs remain in the existing local recovery directory.
Unreviewed PS5SX2 implementation details, RT64 backend specifics, tasarren scheduling
diffs and further recompilation runtimes still need source-level investigation.
This is a focused review and importer correction, not completion of the full survey
or physical compatibility programme.
