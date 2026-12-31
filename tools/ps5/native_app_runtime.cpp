// Native PS5 C++ allocation and exit runtime for multi-core static titles.
// Serves allocations < 512 KiB from libc malloc() and >= 512 KiB directly
// from native kernel flexible memory pages so large core buffers never
// exhaust the small heap provided by the bundled clean-room libc module.
// Exits through sceSystemServiceLoadExec("exit", nullptr) because returning
// into libSceLibcInternal exit() triggers SIGSYS in this launch context.

#include <cstddef>
#include <cstdint>
#include <new>

extern "C" {
void* malloc(std::size_t size);
void free(void* address);
int sceKernelMapFlexibleMemory(void** address, std::size_t size, int protection, int flags);
int sceKernelReleaseFlexibleMemory(void* address, std::size_t size);
int sceSystemServiceLoadExec(const char* path, char* const argv[]);
int sceKernelUsleep(unsigned int microseconds);
}

extern "C" void catchReturnFromMain(int status) {
  (void)status;
  (void)sceSystemServiceLoadExec("exit", nullptr);
  for (;;) {
    (void)sceKernelUsleep(1000000U);
  }
}

namespace {

constexpr std::size_t kLargeThreshold = 512U * 1024U;
constexpr std::size_t kPageSize = 16384U;
constexpr std::uint32_t kHeaderMagic = 0x4E455035U;  // "NEP5"
constexpr int kProtReadWrite = 0x3;

struct AllocHeader {
  void* base;
  std::size_t total;
  std::uint32_t kind;  // 0 = malloc, 1 = flexible memory
  std::uint32_t magic;
};
static_assert(sizeof(AllocHeader) == 24);
constexpr std::size_t kHeaderPad = 32;

[[nodiscard]] void* alloc_block(std::size_t size, std::size_t alignment) noexcept {
  if (size == 0) size = 1;
  if (alignment < 16) alignment = 16;
  if ((alignment & (alignment - 1)) != 0) return nullptr;
  const std::size_t total = size + alignment + kHeaderPad;
  if (total < size) return nullptr;

  void* base = nullptr;
  std::uint32_t kind = 0;
  std::size_t reserved = total;
  if (total < kLargeThreshold) {
    base = malloc(total);
  }
  if (base == nullptr) {
    reserved = (total + kPageSize - 1U) & ~(kPageSize - 1U);
    void* pages = nullptr;
    if (sceKernelMapFlexibleMemory(&pages, reserved, kProtReadWrite, 0) != 0 || pages == nullptr) {
      return nullptr;
    }
    base = pages;
    kind = 1;
  }

  const auto start = reinterpret_cast<std::uintptr_t>(base) + kHeaderPad;
  const auto user = (start + alignment - 1U) & ~(alignment - 1U);
  auto* hdr = reinterpret_cast<AllocHeader*>(user - sizeof(AllocHeader));
  hdr->base = base;
  hdr->total = reserved;
  hdr->kind = kind;
  hdr->magic = kHeaderMagic;
  return reinterpret_cast<void*>(user);
}

void free_block(void* user) noexcept {
  if (user == nullptr) return;
  auto* hdr = reinterpret_cast<AllocHeader*>(
      reinterpret_cast<std::uintptr_t>(user) - sizeof(AllocHeader));
  if (hdr->magic != kHeaderMagic) __builtin_trap();
  hdr->magic = 0;
  if (hdr->kind == 1) {
    (void)sceKernelReleaseFlexibleMemory(hdr->base, hdr->total);
  } else {
    free(hdr->base);
  }
}

[[noreturn]] void oom_trap() noexcept { __builtin_trap(); }

}  // namespace

void* operator new(std::size_t n) {
  if (void* p = alloc_block(n, 16)) return p;
  oom_trap();
}
void* operator new[](std::size_t n) { return ::operator new(n); }
void* operator new(std::size_t n, const std::nothrow_t&) noexcept { return alloc_block(n, 16); }
void* operator new[](std::size_t n, const std::nothrow_t&) noexcept { return alloc_block(n, 16); }
void* operator new(std::size_t n, std::align_val_t a) {
  if (void* p = alloc_block(n, static_cast<std::size_t>(a))) return p;
  oom_trap();
}
void* operator new[](std::size_t n, std::align_val_t a) { return ::operator new(n, a); }
void* operator new(std::size_t n, std::align_val_t a, const std::nothrow_t&) noexcept {
  return alloc_block(n, static_cast<std::size_t>(a));
}
void* operator new[](std::size_t n, std::align_val_t a, const std::nothrow_t&) noexcept {
  return alloc_block(n, static_cast<std::size_t>(a));
}

void operator delete(void* p) noexcept { free_block(p); }
void operator delete[](void* p) noexcept { free_block(p); }
void operator delete(void* p, std::size_t) noexcept { free_block(p); }
void operator delete[](void* p, std::size_t) noexcept { free_block(p); }
void operator delete(void* p, std::align_val_t) noexcept { free_block(p); }
void operator delete[](void* p, std::align_val_t) noexcept { free_block(p); }
void operator delete(void* p, std::size_t, std::align_val_t) noexcept { free_block(p); }
void operator delete[](void* p, std::size_t, std::align_val_t) noexcept { free_block(p); }
void operator delete(void* p, const std::nothrow_t&) noexcept { free_block(p); }
void operator delete[](void* p, const std::nothrow_t&) noexcept { free_block(p); }
void operator delete(void* p, std::align_val_t, const std::nothrow_t&) noexcept { free_block(p); }
void operator delete[](void* p, std::align_val_t, const std::nothrow_t&) noexcept { free_block(p); }
