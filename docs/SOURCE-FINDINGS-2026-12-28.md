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
The focused PS5SX2, RT64 and tasarren findings below extend this review. Their
complete backends, other scheduling changes and further runtimes remain outside
this focused source audit.
This is a focused review and importer correction, not completion of the full survey
or physical compatibility programme.


## PS5SX2: roots, loader and settings review
Revision [6c3a620f](https://github.com/Swordpdf/PS5SX2/tree/6c3a620f1b09f579990c219f815067faf5b7cd41/ps5/frontend).
Files: fe_roots.h, fe_vk.cpp and fe_settings.cpp. GPL-3.0-or-later headers
confirmed in roots and Vulkan loader; no reuse approval or code import.
A single root resolver feeds consumers; explicit roots replace default/USB roots,
missing configured folders are reported and cache identity follows requested
configuration rather than only mounts currently present. This supports stable
library identity across temporary mount loss. The server's existing catalog ETag
must still cover content; a roots signature is not a replacement.
Vulkan function loading distinguishes global/instance/device stages and optional
WSI with explicit missing-symbol errors. Future QA should retain those separate
failure categories. Settings use temporary files and rename; this is atomic
replacement, not evidence of power-loss durability. The reviewed implementation
does not establish an fsync guarantee. Neither renderer nor saves were changed.

## RT64: asynchronous shader work and presentation
Pinned [d9817c68](https://github.com/rt64/rt64/tree/d9817c68ffd7328cd0af383af124971489366e18/src).
Files: render/rt64_raster_shader_cache.{cpp,h}, hle/rt64_present_queue.h,
hle/rt64_shared_queue_resources.h and LICENSE (MIT, RT64 Contributors).
The raster cache deduplicates submissions by description hash, queues compilation
under a mutex, and uses an ubershader while optimized variants compile at idle
priority. Publication into the GPU-shader map has its own lock.
Crucially, waitForAll clears queued descriptions before waiting for active workers:
it is not a promise to compile every submitted shader. It polls the active count.
Do not copy that method as a generic drain contract. A native adapter needs
separate cancel-pending, drain-active and shutdown operations with bounded waits.
The present queue declares four slots, independent cursors/conditions and explicit
semaphores; shared configuration changes are marked for later validation.
Application: test queue saturation, resource lifetime and reconfiguration separately
from presentation. No local GPU scheduler currently justifies copying this code,
and no PS5 performance improvement is inferred from this source review.

## tasarren: verified CPU-to-driver handoff
Reviewed [6774e7ab68622bbbd938a6407657eca50f6fb7ea](https://github.com/tasarren/Lichii/commit/6774e7ab68622bbbd938a6407657eca50f6fb7ea)
and its shader_jobs.cpp/.h; both explicitly GPL-3.0-or-later.
The diff changes RunOrWait during the CPU stage to wait for that stage boundary,
release the per-job wait lock, reacquire the scheduler lock, then inspect state.
If the job is DriverQueued, the caller claims and executes its driver stage
instead of waiting behind the driver pool. RunCpu publishes that boundary under
the job mutex and notifies waiters; cancellation and shutdown remain separate paths.
Application: a future scheduler must recheck state after waking and claim a stage
once under the scheduler lock, with tests for cancellation/shutdown at the boundary.
This finding supports phase-aware waits; it does not justify generic work stealing,
copying GPL code into incompatible modules, or any of the older unmeasured speed
figures. No local scheduling or renderer change was made.

## Arcade regression traceability
Implementation and initial cases:
[bbc3d3f](https://github.com/klortekhq/NATIVE-EMUS-PS5/commit/bbc3d3f36d71fbffc84bc60465979df9c9243216).
In frontend/tests/test_integration.py:
- test_profile_encoded_declarations_and_size: a 1 MiB + 1 input is rejected;
  valid UTF-16 metadata is accepted; DTD with ENTITY in UTF-8/16/16-BE/32 is rejected.
- test_profile_nonexecution: executable metadata stays excluded and ASCII DTD is rejected.
- test_profile_invalid_xml_and_entity_only: added here to independently exercise
  ENTITY rejection in those encodings, plus empty/truncated/mismatched XML.
These are importer cases. The skipped test_two_isolated_cores requires ELF host
tools and says nothing about importer validation. Only the three importer test
methods were rerun for the added cases; no physical-console result is implied.

## Recovered physical procedure and exact missing capability
The successful run's actual host command was recovered from the bounded history
window 2026-12-28 18:29–18:36 UTC. It verified a temporary QA image over FTP,
replaced only NEQA00001.exfat, waited for scanner registration, checked ShellUI
and the QA title in the current log, then invoked transport_runner once.
It contains no reservation/lock and no local ShadowMount HTTP invocation.
It does not establish a reusable exclusive ownership guarantee.

Current host session discovery found no competing PS5 task; the two unrelated
open tasks were confirmed finished. No global console reservation was thereby
proved. The recovered adapter only supports verify/stage/launch/collect. The
ShadowMount API is console-loopback-only; no existing host-to-local-API transport
was recovered. No rescan, port change, new remote helper, image replacement or
launch was performed to compensate for these missing capabilities.

Original current/rotated logs and installed image link are now preserved on NAS
via authorized SSH, with all destination SHA-256 values checked. A private
preservation-receipt.json records each file. SMB-copy failure did not provide
that preservation; the later SSH copy did. Physical five-core/streaming QA and
human visual/audio/input/sustained review remain explicitly open.
