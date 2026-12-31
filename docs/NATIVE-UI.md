# Native library interface

The TV interface uses the native shelf renderer and ps5rt VideoOut. It is not a
browser or a web preview. The case/shelf reference is functional inspiration;
composition, fallback case art and transitions are original project code.

## Interaction
The menu accepts buttons from every connected local controller, rather than only
slot zero. The left stick has a dead zone and directional repeat is time-based. Triangle changes the named view; the view name remains visible even
with no games. Arrows select games, L1/R1 change systems, Cross opens details and
Circle returns. An empty library explains the missing local catalog and Cross
reloads it. Connected-controller state and action feedback are visible.

The focus follows selection with delta-time smoothing. View and details transitions
are short and do not sleep in the input handler. Idle rendering stops once motion
settles. A local reduced-motion.txt containing 1 disables interpolation. Mean
render-and-present time is recorded locally after each 60 rendered frames; host
results do not certify physical frame pacing.

## Fonts and covers
The native text rasterizer uses licensed stb_truetype and reads an installed console
font at runtime. No system font is distributed. Rasterized glyphs are cached with a
bounded entry count. UTF-8 decoding is supported; complex shaping, RTL layout and
font fallback across every script remain separate work and are not claimed complete.

Only locally supplied compatible PPM covers are decoded by the current bounded
cover cache. Missing art uses original geometric case graphics, not guessed game
art. Remote JPEG/PNG URLs do not imply native decoding support. Image decoding is
currently synchronous on a cache miss; a worker-based thumbnail cache and GPU
textured cases remain open renderer improvements.

## Catalog and engine boundaries
The server sync tool produces a validated local TSV of emus:// references. Importing
this catalog reads metadata, not complete ROMs. The installed build must include
SHELF_LINK_EMUS for network content. A displayed entry is not a compatibility claim.
Core registration still defaults to launch disabled until physical validation is
explicitly supplied; UI, catalog, transport and emulation must be tested separately.

## Current validation
Host shelf tests cover a controller in a nonzero slot, ignored disconnected input,
reduced motion, bounded focus interpolation and visibly distinct empty-library
views. The native font module cross-compiles with the public SDK. Physical input,
visual quality and frame pacing are pending the candidate build's console run.
The prior production image showed its first interface on the owner console, but
that observation applies only to that prior image, not this redesign.

## Console candidate — 2026-12-28

Source `7da5647a76f93434f82a1ec64488e2d33e966010` was cross-linked with
the public SDK and installed as production title **NEPS00001**, version
**01.002.000**. This incremental interface candidate links NES and the emus://
backend; it is not the previous six-core package and does not certify those cores.

- Packaged image SHA-256: `e1ecdf0d1eed88d20e4f0413870029d779cb6f71fb475c666cfaf41eb9c51727`.
- SELF SHA-256: `cca28d7c48fe18fc8eaab6a924082dfd3bf2890bcf768461683668e0601579b7`.
- Console image round-trip digest matched. Every file-backed ELF load segment read
  from the active mount matched the candidate. The existing FTP path exposes ELF
  bytes for the executable, so its whole-file digest differs from the SELF.
- The isolated update preserved the prior production image and copied title
  metadata. The natural scanner remounted the image but retained old metadata;
  only this title's metadata was refreshed from the verified application package.
- Launch receipt: 2026-12-28 20:38:22 UTC. Runtime recorded 760 catalog entries,
  zero rejected entries, input initialization success, one connected controller,
  and first frame submitted. No crash marker appeared in the initial observation.

These logs do **not** establish visible output, button response, sustained frame
pacing, or successful game execution. A fresh owner observation of the redesigned
shelf, selection and view change is pending. The prior photograph only establishes
visible output for the older production image. No cover art was supplied by this
server catalog; the candidate uses original fallback case art. All launch validation
gates remain in place.

## On-console diagnostic capture

The optional local capture request is handled by the running frontend. A file named
`capture.request` in the application's data directory contains one unique ASCII
run identifier (letters, digits, hyphen or underscore, at most 48 characters).
Publish the completed request atomically through the existing authorized file
transfer channel. The frontend consumes it once and creates new
`capture-<run>.ppm` and `capture-<run>.json` files. Existing captures are never
overwritten. No listener, remote input command or automatic game launch is added.

The PPM is read on the PS5 from the application's **last submitted registered
VideoOut buffer**, untiled at 1920 × 1080; it is not a host preview. The receipt
records the run, title, rendered frame count, controller count, last input edge,
selection, view and catalog size. Match these with the installed image digest,
current title/focus log, request time and downloaded-file digest. Requesting a
capture performs synchronous diagnostic disk I/O, so capture latency must not be
reported as normal animation performance.

This app-owned buffer readback is not an external system screenshot and does not
prove TV scanout, display color calibration or physical button response. No
other application's capture configuration or data is used. Physical input still
requires real input events; changing model state in a host test is not a substitute.
