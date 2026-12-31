add_library(native_shelf STATIC src/model.cpp src/render.cpp src/font.cpp)
target_include_directories(native_shelf PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(native_shelf PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../runtime/include)

target_compile_features(native_shelf PUBLIC cxx_std_20)
add_library(native_emus::shelf ALIAS native_shelf)

option(NATIVE_SHELF_HOST_TESTS "Build host-side shelf regression tests and PPM preview" OFF)
if(NATIVE_SHELF_HOST_TESTS)
  add_executable(native-shelf-test tests/shelf_test.cpp)
  target_link_libraries(native-shelf-test PRIVATE native_emus::shelf)
  add_test(NAME native-shelf COMMAND native-shelf-test)
  add_executable(native-shelf-preview src/preview_main.cpp)
  target_link_libraries(native-shelf-preview PRIVATE native_emus::shelf)
endif()

option(NATIVE_SHELF_PS5 "Build experimental native PS5 shelf executable with a public SDK toolchain" OFF)
if(NATIVE_SHELF_PS5)
  if(NOT TARGET ps5rt::ps5)
    message(FATAL_ERROR "NATIVE_SHELF_PS5 requires PS5RT_BUILD_PS5_BACKEND=ON")
  endif()
  add_executable(native-emu-shelf src/ps5_main.cpp)
  target_link_libraries(native-emu-shelf PRIVATE native_emus::shelf ps5rt::ps5 ps5rt::ps5rt ps5rt::common)
endif()

# One actual corehost integration path. An archive is not itself runtime evidence.
# Multiple libretro archives need a symbol-isolation step before this can grow.
set(NATIVE_SHELF_LINKED_CORE_ARCHIVE "" CACHE FILEPATH "Optional native libretro archive to link")
set(NATIVE_SHELF_LINKED_CORE_SYSTEM "" CACHE STRING "Canonical target ID of the linked archive")
set(NATIVE_SHELF_LINKED_CORE_LIBRARIES "" CACHE STRING "Additional native static link libraries")
option(NATIVE_SHELF_LINKED_CORE_VALIDATED "Enable launch only after physical console validation" OFF)
if(NATIVE_SHELF_PS5 AND NATIVE_SHELF_LINKED_CORE_ARCHIVE)
  if(NOT EXISTS "${NATIVE_SHELF_LINKED_CORE_ARCHIVE}" OR NOT NATIVE_SHELF_LINKED_CORE_SYSTEM MATCHES "^[a-z0-9_]+$")
    message(FATAL_ERROR "Linked core archive and canonical system ID required")
  endif()
  target_compile_definitions(native-emu-shelf PRIVATE NATIVE_SHELF_LINKED_CORE
    NATIVE_SHELF_LINKED_CORE_SYSTEM="${NATIVE_SHELF_LINKED_CORE_SYSTEM}"
    NATIVE_SHELF_LINKED_CORE_VALIDATED=$<BOOL:${NATIVE_SHELF_LINKED_CORE_VALIDATED}>)
  target_link_libraries(native-emu-shelf PRIVATE native_emus::corehost
    "${NATIVE_SHELF_LINKED_CORE_ARCHIVE}" ${NATIVE_SHELF_LINKED_CORE_LIBRARIES})
endif()
