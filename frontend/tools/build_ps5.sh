#!/usr/bin/env bash
# Native shelf PIE build; no deployment. Uses the repository's pinned public SDK.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
: "${PS5_PAYLOAD_SDK:?Set PS5_PAYLOAD_SDK to the public SDK root}"
CXX="${REAL_CXX:-$PS5_PAYLOAD_SDK/bin/prospero-clang++}"
[[ -x "$CXX" ]] || { echo "Missing public PS5 compiler" >&2; exit 2; }
OUT="${OUT:-$ROOT/build/ps5/shelf}"
# Fresh output only, so no unrelated data is deleted.
mkdir -p "$OUT"
OBJ="$(mktemp -d "$OUT/obj.XXXXXXXX")"
FLAGS=(-std=c++20 -O3 -DNDEBUG -march=znver2 -msse4.1 -mavx2 -fno-strict-aliasing -fno-exceptions -fvisibility=hidden -pthread -I"$ROOT/frontend/include" -I"$ROOT/runtime/include" -I"$ROOT/corehost/include")
SRC=(frontend/src/model.cpp frontend/src/render.cpp frontend/src/ps5_main.cpp runtime/src/common/io.cpp runtime/src/common/lifecycle.cpp runtime/src/ps5/app.cpp runtime/src/ps5/input.cpp runtime/src/ps5/input_hid.cpp runtime/src/ps5/io.cpp runtime/src/ps5/vfs.cpp runtime/src/ps5/video.cpp)
LINK=()
if [[ "${SHELF_LINK_NES:-0}" == 1 ]]; then
  # The existing pinned NES port builds the native archive and its exact,
  # upstream-vendored support objects. Launch is deliberately not enabled.
  NES="$OBJ/nes-core"
  OUT="$NES" bash "$ROOT/ports/nes-fceumm/build_ps5.sh"
  FLAGS+=(-DNATIVE_SHELF_LINKED_CORE '-DNATIVE_SHELF_LINKED_CORE_SYSTEM="nes"' -DNATIVE_SHELF_LINKED_CORE_VALIDATED=0)
  SRC+=(runtime/src/ps5/audio.cpp corehost/src/static_core.cpp corehost/src/ps5rt_bridge.cpp corehost/src/vfs.cpp corehost/src/linked_core.cpp corehost/src/ps5_runner.cpp)
  LINK+=("$NES/libfceumm_libretro.a" "$NES"/obj/lrc_*.o)
fi
OBJECTS=()
for src in "${SRC[@]}"; do
  obj="$OBJ/${src//\//_}.o"
  "$CXX" "${FLAGS[@]}" -c "$ROOT/$src" -o "$obj"
  OBJECTS+=("$obj")
done
PIE="$OUT/shelf_pie.elf"
[[ ! -e "$PIE" ]] || { echo "Refusing to overwrite an existing PIE" >&2; exit 3; }
"$CXX" -o "$PIE" "${OBJECTS[@]}" "${LINK[@]}"   -Wl,--version-script="$ROOT/tools/ps5/app-hidden.map" -Wl,--exclude-libs,ALL   -pthread -lm -lSceAudioOut -lScePad -lSceUserService -lSceVideoOut -lSceSystemService
[[ -s "$PIE" ]]
bad="$(readelf --dyn-syms --wide "$PIE" | awk 'NR > 3 && $7 != "UND" && $7 != "ABS" {print}')"
[[ -z "$bad" ]] || { printf 'Defined dynamic symbols:\n%s\n' "$bad" >&2; exit 4; }
sha256sum "$PIE" > "$OUT/PIE_SHA256SUMS"
printf 'Cross-linked shelf: %s\n' "$PIE"
