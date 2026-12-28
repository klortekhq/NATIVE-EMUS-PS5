# NATIVE-EMUS-PS5 — unified shelf
One console-first frontend, native engines underneath. The application is independent of Velora/Tidako. No Electron, Wine, Linux VM or RetroArch binary is required by the native menu. Boxshelf is the primary interaction reference: physical cases, shelf, case inspection, front art and controller navigation. The design and implementation here are original; no source or game artwork is copied.

## What exists
* Portable C++20 shelf state, explicit platform/extension decision gate, single-session dispatcher with separately registered verified native adapters, stable IDs, filtering and favourites.
* 60 repository targets plus Switch 2 as a research candidate (not a compatibility claim). Regenerate the registry from `systems/targets.json` using `tools/generate_targets.py`.
* Native-oriented software rasterizer and PS5 VideoOut/DualSense entry point using the existing `ps5rt` APIs. PPM is the current bounded local cover format for the native renderer; only the selected case loads art. An opt-in linked corehost adapter now supports one explicitly configured native archive. By default execution remains disabled until physical validation is supplied; menu services are released before core execution, then reopened on return.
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
2. Extend the opt-in single-corehost adapter to multiple symbol-isolated static engines; GL/Vulkan and memory ownership remain engine-specific. Existing separately linked ports must not be blindly linked due to duplicate `retro_*` symbols. Register only physically validated adapters in the ready state.
3. Use a single logical catalogue and profile service, engine-scoped savedata/BIOS/configuration and per-content stable identity, not cross-emulator save-state interchange. Preserve user paths and prior installations. Expose actual per-engine capabilities for resolution, frame pacing, shaders, audio and input.
4. Use async cover decode/thumbnail caching, native GPU-rendered textured cases, full Unicode typography, and actual manuals/artwork only when legally supplied. Native CPU preview is deliberately simpler than CSS prototype; avoid copied proprietary UI.
5. On Fat 12.02, validate package/boot, content subtype, save/load, input, audio, exit/re-entry, sustained performance and profile. NX/NUP sources remain blocked until native binaries and verified runtime available. Do not mix ABI-incompatible RetroArch cores.

## References and decisions
- [Boxshelf](https://github.com/neemanejad/boxshelf): top visual reference, not a code dependency.
- [iBox](https://github.com/atzski/ibox), [PyroCade](https://github.com/Pyrodrifter/PyroCade), [Game Stash](https://github.com/tayyab3245/game-stash): box geometry, cover loading and library browsing concepts.
- [NeoStation Theme Designer](https://neostation.dev/theme-designer/): selectable themes. Bookshelf default; cinematic, grid, classic, minimal, coverflow, system style, modern are alternate layouts.
- [Orion Media Center](https://github.com/XeN-Made/Orion-Media-Center): PS5-specific launch/catalog reference, no unverified integration.
- [Mihawk RetroArch](https://github.com/mihawk-99/PS5_RetroArch), PS5SX2, existing ps5rt/corehost: native renderer, input, individual engine boundaries, firmware-specific tests. No cross-distribution ABI assumption.

The `native-shelf-build` CI workflow uses the existing pinned public SDK and native finalizer. It builds menu-only and one FCEUmm archive link-contract candidates, with launch kept disabled. Artifacts, if successful, remain unvalidated until a real console test. The script can be invoked locally only with a compatible SDK already installed; it does not install or change the device.

Build gate note: the cross-linked PIE is uploaded before the external finalizer, so the exact artefact survives a missing upstream finalization donor. A PIE alone is not an installable PS5 title.
