#!/usr/bin/env bash
# Native shelf PIE build; no deployment. Uses the repository's pinned public SDK.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
: "${PS5_PAYLOAD_SDK:?Set PS5_PAYLOAD_SDK to the public SDK root}"
CXX="${REAL_CXX:-$PS5_PAYLOAD_SDK/bin/prospero-clang++}"
[[ -x "$CXX" ]] || { echo "Missing public PS5 compiler" >&2; exit 2; }
OUT="${OUT:-$ROOT/build/ps5/shelf}"
export JOBS="${JOBS:-$(nproc)}"
# Fresh output only, so no unrelated data is deleted.
mkdir -p "$OUT"
OBJ="$(mktemp -d "$OUT/obj.XXXXXXXX")"
PIE_LINKER="$(bash "$ROOT/tools/ps5/prepare_native_pie_linker.sh" "$OBJ/native-linker")"
LM_FLAG=()
if [[ -f "$PS5_PAYLOAD_SDK/target/lib/libm.a" || -f "$PS5_PAYLOAD_SDK/target/lib/libm.so" ]]; then
  LM_FLAG=(-lm)
fi
FLAGS=(-DNATIVE_SHELF_SYSTEM_FONT -std=c++20 -O3 -DNDEBUG -march=znver2 -msse4.1 -mavx2 -fno-strict-aliasing -fno-exceptions -fvisibility=hidden -pthread -I"$ROOT/frontend/include" -I"$ROOT/runtime/include" -I"$ROOT/corehost/include")
SRC=(
  tools/ps5/native_app_crt.cpp
  tools/ps5/native_app_runtime.cpp
  frontend/src/model.cpp
  frontend/src/render.cpp
  frontend/src/font.cpp
  frontend/src/ps5_main.cpp
  runtime/src/common/io.cpp
  runtime/src/common/lifecycle.cpp
  runtime/src/ps5/app.cpp
  runtime/src/ps5/input.cpp
  runtime/src/ps5/input_hid.cpp
  runtime/src/ps5/io.cpp
  runtime/src/ps5/vfs.cpp
  runtime/src/ps5/video.cpp
)
LINK=()
EXTRA_OBJECTS=()
EMUS_LIBS=()
if [[ "${SHELF_LINK_EMUS:-0}" == 1 ]]; then
  FLAGS+=(-DNATIVE_SHELF_EMUS_CLIENT=1)
  SRC+=(runtime/src/ps5/io_emu_server.cpp)
  EMUS_LIBS=(-lSceHttp -lSceSsl)
fi
if [[ "${SHELF_LINK_MULTI:-0}" == 1 ]]; then
  # Reuse prebuilt core directories when provided (e.g. shared between prod/QA
  # builds of the same commit), otherwise build from pinned upstream sources.
  NES="${PREBUILT_NES_DIR:-$OBJ/nes-core}"
  SNES="${PREBUILT_SNES_DIR:-$OBJ/snes-core}"
  GB="${PREBUILT_GB_DIR:-$OBJ/gb-core}"
  GX="${PREBUILT_GX_DIR:-$OBJ/gx-core}"
  INTV="${PREBUILT_INTV_DIR:-$OBJ/intv-core}"
  O2EM="${PREBUILT_O2EM_DIR:-$OBJ/o2em-core}"
  [[ -s "$NES/libfceumm_libretro.a" ]] || OUT="$NES" bash "$ROOT/ports/nes-fceumm/build_ps5.sh"
  [[ -s "$SNES/libsnes9x_libretro.a" ]] || OUT="$SNES" bash "$ROOT/ports/snes9x-ps5/build_ps5.sh"
  [[ -s "$GB/libgambatte_libretro.a" ]] || OUT="$GB" bash "$ROOT/ports/gambatte-ps5/build_ps5.sh"
  [[ -s "$GX/libgenesis_plus_gx_libretro.a" ]] || OUT="$GX" bash "$ROOT/ports/genesis-plus-gx-ps5/build_ps5.sh"
  [[ -s "$INTV/freeintv_libretro.a" ]] || OUT="$INTV" bash "$ROOT/ports/freeintv-ps5/build_ps5.sh"
  [[ -s "$O2EM/o2em_libretro.a" ]] || OUT="$O2EM" bash "$ROOT/ports/o2em-ps5/build_ps5.sh"
  python3 "$ROOT/frontend/tools/isolate_core.py" fceumm "$OBJ/iso-nes" "$NES/libfceumm_libretro.a" "$NES"/obj/lrc_*.o
  python3 "$ROOT/frontend/tools/isolate_core.py" snes9x "$OBJ/iso-snes" "$SNES/libsnes9x_libretro.a" "$SNES"/obj/lrc_*.o
  python3 "$ROOT/frontend/tools/isolate_core.py" gambatte "$OBJ/iso-gb" "$GB/libgambatte_libretro.a" "$GB"/obj/lrc_*.o
  python3 "$ROOT/frontend/tools/isolate_core.py" genesis "$OBJ/iso-gx" "$GX/libgenesis_plus_gx_libretro.a" "$GX"/obj/lrc_*.o
  python3 "$ROOT/frontend/tools/isolate_core.py" freeintv "$OBJ/iso-intv" "$INTV/freeintv_libretro.a" "$INTV"/obj/freeintv_lrc_*.o
  python3 "$ROOT/frontend/tools/isolate_core.py" o2em "$OBJ/iso-o2em" "$O2EM/o2em_libretro.a" "$O2EM"/obj/o2em_lrc_*.o
  LINK+=(
    "$OBJ/iso-nes/libfceumm_libretro.a" "$OBJ/iso-nes"/lrc_*.o
    "$OBJ/iso-snes/libsnes9x_libretro.a" "$OBJ/iso-snes"/lrc_*.o
    "$OBJ/iso-gb/libgambatte_libretro.a" "$OBJ/iso-gb"/lrc_*.o
    "$OBJ/iso-gx/libgenesis_plus_gx_libretro.a" "$OBJ/iso-gx"/lrc_*.o
    "$OBJ/iso-intv/freeintv_libretro.a" "$OBJ/iso-intv"/freeintv_lrc_*.o
    "$OBJ/iso-o2em/o2em_libretro.a" "$OBJ/iso-o2em"/o2em_lrc_*.o
  )
  FLAGS+=(-DNATIVE_SHELF_MULTI_CORE)
  SRC+=(runtime/src/ps5/audio.cpp corehost/src/static_core.cpp corehost/src/ps5rt_bridge.cpp corehost/src/vfs.cpp corehost/src/ps5_runner.cpp)
  python3 "$ROOT/frontend/tools/generate_linked_engines.py" "$ROOT/corehost/src/linked_core.cpp" "$OBJ/linked_engines.cpp" \
    fceumm:nes snes9x:snes gambatte:gb,gbc genesis:sg1000,mastersystem,gamegear,megadrive freeintv:intellivision o2em:odyssey2
  "$CXX" "${FLAGS[@]}" -c "$OBJ/linked_engines.cpp" -o "$OBJ/linked_engines.o"
  EXTRA_OBJECTS+=("$OBJ/linked_engines.o")
elif [[ "${SHELF_LINK_NES:-0}" == 1 ]]; then
  NES="${PREBUILT_NES_DIR:-$OBJ/nes-core}"
  [[ -s "$NES/libfceumm_libretro.a" ]] || OUT="$NES" bash "$ROOT/ports/nes-fceumm/build_ps5.sh"
  FLAGS+=(-DNATIVE_SHELF_LINKED_CORE '-DNATIVE_SHELF_LINKED_CORE_SYSTEM="nes"' -DNATIVE_SHELF_LINKED_CORE_VALIDATED=0)
  SRC+=(runtime/src/ps5/audio.cpp corehost/src/static_core.cpp corehost/src/ps5rt_bridge.cpp corehost/src/vfs.cpp corehost/src/linked_core.cpp corehost/src/ps5_runner.cpp)
  LINK+=("$NES/libfceumm_libretro.a" "$NES"/obj/lrc_*.o)
fi
if [[ "${SHELF_QA:-0}" == 1 ]]; then
  for i in "${!SRC[@]}"; do
    [[ "${SRC[$i]}" != frontend/src/ps5_main.cpp ]] || SRC[$i]=frontend/src/ps5_qa.cpp
  done
  if [[ " ${SRC[*]} " != *" runtime/src/ps5/audio.cpp "* ]]; then SRC+=(runtime/src/ps5/audio.cpp); fi
fi
OBJECTS=()
for src in "${SRC[@]}"; do
  obj="$OBJ/${src//\//_}.o"
  "$CXX" "${FLAGS[@]}" -c "$ROOT/$src" -o "$obj"
  OBJECTS+=("$obj")
done
PIE="$OUT/shelf_pie.elf"
[[ "${SHELF_QA:-0}" != 1 ]] || PIE="$OUT/shelf_qa_pie.elf"
[[ ! -e "$PIE" ]] || { echo "Refusing to overwrite an existing PIE" >&2; exit 3; }
"$CXX" -nostartfiles -nodefaultlibs -o "$PIE" "${OBJECTS[@]}" "${EXTRA_OBJECTS[@]}" "${LINK[@]}" \
  -Wl,-z,max-page-size=0x4000 \
  -Wl,--hash-style=gnu \
  -Wl,--eh-frame-hdr \
  -Wl,--build-id=none \
  -Wl,-e,_start \
  -Wl,-T,"$PIE_LINKER" \
  -Wl,--version-script="$ROOT/tools/ps5/app-hidden.map" -Wl,--exclude-libs,ALL \
  -lkernel -lSceAudioOut -lScePad -lSceUserService -lSceVideoOut -lSceSystemService \
  "${EMUS_LIBS[@]}" \
  -lSceLibcInternal -lSceNet \
  -lc++ -lc++abi -lunwind -lc "${LM_FLAG[@]}"
[[ -s "$PIE" ]]
bad="$(readelf --dyn-syms --wide "$PIE" | awk 'NR > 3 && $7 != "UND" && $7 != "ABS" {print}')"
[[ -z "$bad" ]] || { printf 'Defined dynamic symbols:\n%s\n' "$bad" >&2; exit 4; }
syms="$(readelf -sW "$PIE")"
if grep -qE ' (KERNEL_ADDRESS_|payload_get_args|payload_exit|kernel_mprotect)$' <<< "$syms"; then
  echo "Refusing PIE containing payload CRT or unsupported kernel_mprotect symbols" >&2
  exit 5
fi
sha256sum "$PIE" > "$OUT/PIE_SHA256SUMS"
printf 'Cross-linked shelf: %s\n' "$PIE"
