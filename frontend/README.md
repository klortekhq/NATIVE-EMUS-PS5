# NATIVE-EMUS-PS5 — unified shelf
One standalone KLØRTEK console-first frontend with native PS5 engines underneath. No Electron, Wine, Linux VM, or RetroArch binary is required by the native menu. Physical cases, shelf browsing, case inspection, front art, and controller navigation are built with an original design and implementation; no third-party source code or game artwork is copied. See [`../ACKNOWLEDGMENTS.md`](../ACKNOWLEDGMENTS.md) for visual and engineering inspirations.

## What exists
* Portable C++20 shelf state, explicit platform/extension decision gate, single-session dispatcher with separately registered verified native adapters, stable IDs, filtering and favourites.
* 73 frontend targets: 60 canonical repository targets, Switch 2 research, and 12 arcade board/profile additions (not compatibility claims). Regenerate the registry from `systems/targets.json` using `tools/generate_targets.py`.
* Native-oriented software rasterizer and PS5 VideoOut/DualSense entry point using the existing `ps5rt` APIs. PPM is the current bounded local cover format for the native renderer; the visible shelf uses a bounded twelve-entry cover cache. The build script supports a single archive or a namespace-isolated multi-core contract linking FCEUmm, Genesis Plus GX, FreeIntv, and O2EM (seven system routes cross-built and packaged; hardware validation pending). By default execution remains disabled until physical validation is supplied; menu services are released before core execution, then reopened on return.
* Original TV-scale, controller/keyboard navigable browser preview: 8 layouts, cases rotate/open, distinctive CD/DVD/carton/cartridge silhouettes, per-game Original/Enhanced preference and favourites persisted when localStorage is available, no network/upload, local TSV/JSON import and session-local artwork.
* Read-only inventory scanner; catalog paths are candidates, not a game count or verified identity. Never fuses updates, alters originals, or fetches BIOS/keys/ROMs. Formats requiring verification are explicitly gated. User data is not part of this public repository.

## Run locally
Open `preview/index.html` in a browser. Fictitious titles are explicitly labeled demonstration data. Import a TSV file with columns `system<TAB>stable_id<TAB>title<TAB>path<TAB>optional_cover.ppm`. JSON can contain a list of the corresponding keys or a `games` array. Use the layout selector and controller D-pad/shoulder buttons, A to inspect, B to return; X toggles favourites. Profile selection in the menu is a preference, **not an applied graphics setting** until a native engine adapter acknowledges it.

For a real local inventory, create a JSON mapping system IDs to directories, then run:
```sh
python3 frontend/tools/import_library.py roots.json library.tsv
```
The file is created exclusively, never overwriting an existing catalogue. Review unclassified files, descriptors, packages and platform-specific formats before launch.

## Build and validate
```sh
cmake -S . -B build-shelf -DNATIVE_SHELF_HOST_TESTS=ON
cmake --build build-shelf --target native-shelf-test native-shelf-preview
ctest --test-dir build-shelf -R native-shelf --output-on-failure
./build-shelf/frontend/native-shelf-preview shelf.ppm library.tsv
python3 -m unittest discover -s frontend/tests -p 'test_*.py'
```
`NATIVE_SHELF_PS5=ON` (with `PS5RT_BUILD_PS5_BACKEND=ON`) is an opt-in native target for an appropriate public SDK toolchain; it uses the existing runtime, consumes local `/data/NATIVE-EMUS-PS5/library.tsv`, and does not execute content by default. To link one genuine static core, configure `NATIVE_SHELF_LINKED_CORE_ARCHIVE` and `NATIVE_SHELF_LINKED_CORE_SYSTEM` (plus its actual dependent libraries). Keep `NATIVE_SHELF_LINKED_CORE_VALIDATED=OFF` until console evidence exists. Original mode only is supported by this adapter; Enhanced is never falsely applied. Explicit selected local content replaces boot.txt discovery only for the integrated path; a stable game identity is used for its saves. Existing legacy savedata paths remain unchanged; migration still needs verified mapping. Host syntax/renderer tests are not cross-build or firmware verification.

## Next native gate
1. Package an owned application title and validate the implemented menu-to-core lifecycle on physical hardware.
2. Validate and extend the implemented symbol-isolated multi-core build contract to more pinned engines; GL/Vulkan and memory ownership remain engine-specific. Existing separately linked ports must not be blindly linked due to duplicate `retro_*` symbols. Register only physically validated adapters in the ready state.
3. Use a single logical catalogue and profile service, engine-scoped savedata/BIOS/configuration and per-content stable identity, not cross-emulator save-state interchange. Preserve user paths and prior installations. Expose actual per-engine capabilities for resolution, frame pacing, shaders, audio and input.
4. Use async cover decode/thumbnail caching, native GPU-rendered textured cases, full Unicode typography, and actual manuals/artwork only when legally supplied. Native CPU preview is deliberately simpler than CSS prototype; avoid copied proprietary UI.
5. On target PS5 hardware and firmware, validate package/boot, content subtype, save/load, input, audio, exit/re-entry, sustained performance and profile. NX/NUP sources remain blocked until native binaries and verified runtime available. Do not mix ABI-incompatible RetroArch cores.

## References and decisions
- [Boxshelf](https://github.com/neemanejad/boxshelf): top visual reference, not a code dependency.
- [iBox](https://github.com/atzski/ibox), [PyroCade](https://github.com/Pyrodrifter/PyroCade), [Game Stash](https://github.com/tayyab3245/game-stash): box geometry, cover loading and library browsing concepts.
- [NeoStation Theme Designer](https://neostation.dev/theme-designer/): selectable themes. Bookshelf default; cinematic, grid, classic, minimal, coverflow, system style, modern are alternate layouts.
- [Orion Media Center](https://github.com/XeN-Made/Orion-Media-Center): PS5-specific launch/catalog reference, no unverified integration.
- [Mihawk RetroArch](https://github.com/mihawk-99/PS5_RetroArch), PS5SX2, existing ps5rt/corehost: native renderer, input, individual engine boundaries, firmware-specific tests. No cross-distribution ABI assumption.

The `native-shelf-build` CI workflow uses the existing pinned public SDK and native finalizer. The updated matrix builds menu-only, FCEUmm, a multi-core FCEUmm/Genesis Plus GX contract and a separate physical-QA candidate, with production launch kept disabled. Artifacts, if successful, remain unvalidated until a real console test. The script can be invoked locally only with a compatible SDK already installed; it does not install or change the device.

Build gate note: the cross-linked PIE is uploaded before the external finalizer, so the exact artefact survives a missing upstream finalization donor. A PIE alone is not an installable PS5 title.

## Unified Catalog, Graphics Routing, Packaging & Console QA

- `config/arcade_platforms.json`: board and metadata-only routing; MAME/FBNeo, Flycast and Supermodel remain separate engine integration tracks. TeknoParrot profiles are imported by `tools/import_arcade_profiles.py`; Windows executables are never launched by this menu.
- `include/shelf/graphics.hpp`: evidence-driven graphics routing. Vulkan presentation for software cores and native Vulkan for hardware-rendering cores require separate device/presenter/engine checks. Current menu remains VideoOut; no PS5 Vulkan claim is made by this policy.
- `tools/metadata_sync.py`: local enrichment from ScreenScraper (owner developer/account credentials), public Libretro exact release boxarts and Wikidata localized descriptions. No routes, credentials or art embedded in Git. Available languages are cached; missing translations remain missing. Pillow enables bounded JPG/PPM covers. Browser import can display available Unicode text/cover; native compact font does not yet support all scripts.
- `tools/package_exfat.py`: raw 64 KiB cluster exFAT with explicit native SELF digest, trusted MkPFS executable digest, app root layout and image verification. The PIE is NOT an installable title.
- `qa/console_qa.py`, `src/ps5_qa.cpp`, `qa/transport_runner.py`: a destructive-operation-free separate QA title and owner-side preparation/review/transport contract. The transport binds to an explicit user-configured local console adapter. Physical PS5 verification is recorded separately once executed on hardware.

See [`../docs/STATUS.md`](../docs/STATUS.md), [`../docs/ROADMAP.md`](../docs/ROADMAP.md), and [`../docs/BUILD-CONTRACT.md`](../docs/BUILD-CONTRACT.md) for current verification status, roadmap, and release gates.
