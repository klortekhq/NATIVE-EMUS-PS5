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
