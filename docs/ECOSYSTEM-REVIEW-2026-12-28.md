# Ecosystem review and integration decisions
Date: 2026-12-28. Status: PARTIAL (reference verification and documentation).
Scope: native PS5, PC forks, static recompilation and arcade interoperability.
This review supplements the broader surveys; it does not certify their unreviewed claims.

## Evidence and provenance
GitHub metadata and default-branch commit APIs were queried through the installed
GitHub connector. Revisions below are immutable review anchors, not dependency upgrades.
SPDX values are API classifications, not a per-file license audit. Unresolved,
NOASSERTION and inaccessible sources are blocked for code reuse. Even MIT components
require attribution and dependency review; GPL components require compatible distribution
and corresponding-source obligations. Existing authorship and notices must survive branding.

| Reference | Revision checked | API license classification |
|---|---|---|
| [teknogods/OpenParrot](https://github.com/teknogods/OpenParrot) | `fc8ba632e1f67c5c340ff88f30efca743e8d38f5` | GPL-3.0 |
| [teknogods/TeknoParrotUI](https://github.com/teknogods/TeknoParrotUI) | HTTP 404 / no access | Unresolved |
| [djyt/lindbergh-loader](https://github.com/djyt/lindbergh-loader) | HTTP 404 / no access | Unresolved |
| [trzy/Supermodel](https://github.com/trzy/Supermodel) | `8fe8406f45ea825eed3b04e1a65e185c28b069e6` | unresolved |
| [jpd002/Play-](https://github.com/jpd002/Play-) | `fcca0c4ad8dc6cbc4f182194a067247a9c564f7c` | NOASSERTION |
| [Nazky/plume-ps5](https://github.com/Nazky/plume-ps5) | `c78514ff05194d52b4726e994be258642c575ecd` | MIT |
| [N64Recomp/N64Recomp](https://github.com/N64Recomp/N64Recomp) | `598ce2080004a5672d604dceadbda436045307b7` | MIT |
| [rt64/rt64](https://github.com/rt64/rt64) | `d9817c68ffd7328cd0af383af124971489366e18` | MIT |
| [Zelda64Recomp/Zelda64Recomp](https://github.com/Zelda64Recomp/Zelda64Recomp) | `b65c482ed672258eb684ab94a4e8c8aa662615ee` | GPL-3.0 |
| [hedge-dev/XenonRecomp](https://github.com/hedge-dev/XenonRecomp) | `ddd128bcca99fe8bfbb99bea583c972351fa6ace` | MIT |
| [rexglue/rexglue-sdk](https://github.com/rexglue/rexglue-sdk) | `62ca06cdb403dcd7c3b87407d8295d6ec90d5e60` | NOASSERTION |
| [Swordpdf/PS5SX2](https://github.com/Swordpdf/PS5SX2) | `6c3a620f1b09f579990c219f815067faf5b7cd41` | GPL-3.0 |
| [BlackBearReloaded/ps5-native-app-boilerplate](https://github.com/BlackBearReloaded/ps5-native-app-boilerplate) | HTTP 404 / no access | Unresolved |
| [ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk) | `ca939c8d983adfce23df9d58d803695452424e3b` | GPL-3.0 |
| [mpereiraesaa/ps5-vulkan](https://github.com/mpereiraesaa/ps5-vulkan) | `e6d3c3f82f3c8a574e28c174b15b287f9c0ecc6d` | GPL-3.0 |
| [tasarren/Lichii](https://github.com/tasarren/Lichii) | `19a44d7b791efd3d53b3d0eef7ac44f29abcdbd0` | GPL-3.0 |

## Decisions applicable to this repository
1. **Native PS5:** PS5SX2 is a direct platform-port reference; plume is a rendering
   abstraction reference; ps5-vulkan is experimental driver research. None proves
   that our renderer, JIT, firmware combination or packaged title works.
   Keep ps5rt platform services separate from engine adapters. Before any GPU port,
   prove device creation, presentation, shader compilation, fence completion and
   shutdown independently on the exact hardware. Preserve the existing VideoOut path.
2. **tasarren / PC forks:** retain the Lichii queue/cold-compile watch as research.
   The older survey's speed figures are upstream observations, not local measurements.
   Do not transfer a scheduling change without a pinned diff, GPL review, and a
   bounded queue test covering cancellation, shutdown and memory high-water mark.
   Record cold/warm compile time, frame-time percentiles and stutter counts before
   accepting an optimization. No implementation or performance gain is claimed here.
3. **Static recompilation:** N64Recomp translates a particular game's code; RT64 is
   its own graphics component. Neither is universal N64 compatibility. XenonRecomp
   likewise needs title-specific analysis and a runtime for OS, graphics, audio and
   input. Its README documents Clang-specific requirements and generated-code tests.
   Prefer owned/homebrew test programs for CPU-semantics validation; generated game
   code/assets do not enter this repository. Zelda64Recomp is a GPL application
   reference, not a drop-in permissive core. rexglue needs per-file license resolution.
4. **Arcade / TeknoParrot:** OpenParrot's README describes a Windows Visual Studio
   x86/x64 build and collaboration with TeknoParrotUI. This is not a native PS5 core.
   Keep the existing arcade profile importer metadata-only; never execute downloaded
   profiles, game executables or DLLs. Supermodel models Model 3 hardware and is a
   separate engine track. Do not equate PC arcade launch profiles with MAME sets,
   Dreamcast/Naomi compatibility or a PS5 engine. The UI and lindbergh URLs returned
   404/no access: no claim about their current license or revision is justified.
5. **SERVER-EMUS-PS5:** retain byte-range transport, stable IDs and anchored sidecars.
   Title-specific recompilation manifests could later reference existing user files,
   but the server must remain a file/catalog service, never a remote executable or
   compilation service. Any future manifest needs schema version, exact content
   identity, runtime revision and provenance. Do not infer identity from filename.
6. **No speculative code import:** the useful immediate changes are accurate
   operational instructions and evidence boundaries. GPU/JIT changes require source
   review and physical tests, so no external code was copied in this review.

## Verification and release gates
The NAS checkout was clean at f085a928 (native) and b0a49577 (server).
Windows SMB reported 17 modified paths; NAS Git reported no content or mode
changes. The SMB discrepancy was not adopted as a source edit. No build scripts
were rewritten to hide it.

Machine-readable metadata is in REFERENCE-SNAPSHOT-2026-12-28.json.

On NAS, Python frontend discovery ran 11 tests: 10 passed and one was skipped
because ELF host tools were unavailable. This is not an 11/11 pass.
Historical 23 CTest results were not rerun here: cmake and Go are absent on the NAS
host PATH. No compiler/container was installed and the running service was not rebuilt.
Physical evidence remains the previously recorded NES smoke (180 frames); five
other linked cores, sustained gameplay, save/restore and emus:// on-console remain open.

Before publication, compare the remote head and preserve unique commits. Native
origin is a local recovery bundle, not GitHub; never push to it as though it were a
remote repository. A read-only fetch verified that GitHub main (72cd5c79) is an ancestor of
the native shelf branch. The existing draft PR is retained for review; this
documentation update does not close its physical-validation gates. No history rewriting or duplicate release.

## Recovery
Pre-edit documentation tar snapshots and verified complete-history Git bundles are
in the private NAS backup directory, snapshot emus-doc-review-20261228T185616Z.
Bundle verification and tar listing succeeded. Restore individual documents for
review; do not reset a checkout over later work.
