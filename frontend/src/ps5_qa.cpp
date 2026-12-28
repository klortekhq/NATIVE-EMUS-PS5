// Standalone native QA executable. Build and install as a separate user-owned
// test title; never replace the production launcher. No network or payloads.
#include "shelf/model.hpp"
#include "shelf/render.hpp"
#include <ps5rt/app.hpp>
#include <ps5rt/audio.hpp>
#include <ps5rt/input.hpp>
#include <ps5rt/video.hpp>
#ifdef NATIVE_SHELF_MULTI_CORE
#include "shelf/multi_core.hpp"
#include <corehost/static_core.hpp>
#endif
#include <algorithm>
#include <array>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
namespace {
constexpr char root[] = "/data/NATIVE-EMUS-PS5/qa";
constexpr char boot_error_path[] = "/data/NATIVE-EMUS-PS5/qa/qa-boot-error.log";
constexpr std::size_t kMaxRequestBytes = 65536U;

bool safe(std::string_view s) {
  return !s.empty() && s.size() <= 80 && s != "." && s != ".." &&
         std::all_of(s.begin(), s.end(), [](unsigned char c) {
           return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
         });
}
bool digest(std::string_view s) {
  return s.size() == 64 &&
         std::all_of(s.begin(), s.end(), [](unsigned char c) {
           return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
         });
}
bool dir(const std::string& p) {
  struct stat st {};
  return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}
bool regular(const std::string& p) {
  struct stat st {};
  return stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0;
}
bool mkdir_new(const std::string& p) { return mkdir(p.c_str(), 0700) == 0; }

void write_all(int fd, std::string_view data) {
  std::size_t offset = 0;
  while (offset < data.size()) {
    const auto n = write(fd, data.data() + offset, data.size() - offset);
    if (n <= 0) {
      if (n < 0 && errno == EINTR) continue;
      break;
    }
    offset += static_cast<std::size_t>(n);
  }
}

void write_boot_error(const char* stage, int err) {
  const int fd = open(boot_error_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (fd < 0) return;
  char buf[160]{};
  const int n = std::snprintf(buf, sizeof(buf), "stage=%s errno=%d\n", stage, err);
  if (n > 0) {
    const auto len = std::min<std::size_t>(static_cast<std::size_t>(n), sizeof(buf) - 1);
    write_all(fd, std::string_view(buf, len));
  }
  (void)fsync(fd);
  (void)close(fd);
}

bool read_file_bounded(const std::string& path, std::string& out, int& err_out) {
  out.clear();
  err_out = 0;
  const int fd = open(path.c_str(), O_RDONLY);
  if (fd < 0) {
    err_out = errno;
    return false;
  }
  char chunk[1024]{};
  while (out.size() < kMaxRequestBytes) {
    const std::size_t want = std::min<std::size_t>(sizeof(chunk), kMaxRequestBytes - out.size());
    const auto n = read(fd, chunk, want);
    if (n == 0) break;
    if (n < 0) {
      if (errno == EINTR) continue;
      err_out = errno;
      (void)close(fd);
      return false;
    }
    out.append(chunk, static_cast<std::size_t>(n));
  }
  (void)close(fd);
  return !out.empty();
}

struct Report {
  int fd{-1};
  unsigned failures{};
  ~Report() {
    if (fd >= 0) {
      (void)fsync(fd);
      (void)close(fd);
    }
  }
  void line(const char* type, std::string_view key, std::string_view value,
            std::string_view detail = {}) {
    if (fd < 0) return;
    std::string row;
    row.reserve(std::strlen(type) + key.size() + value.size() + detail.size() + 4);
    row.append(type);
    row.push_back('\t');
    row.append(key);
    row.push_back('\t');
    row.append(value);
    row.push_back('\t');
    row.append(detail);
    row.push_back('\n');
    write_all(fd, row);
    if (std::string_view(type) == "META" && key == "complete") {
      (void)fsync(fd);
    }
  }
  void result(std::string_view key, bool ok, std::string_view detail = {}) {
    if (!ok) ++failures;
    line("TEST", key, ok ? "PASS" : "FAIL", detail);
  }
  void skip(std::string_view key, std::string_view detail) {
    line("TEST", key, "SKIP", detail);
  }
};

struct Fixture {
  std::string system, file;
};

bool request(std::string& id, std::string& build, std::vector<Fixture>& fixtures,
             const char*& fail_stage, int& fail_errno) {
  fail_stage = "request.root_dir";
  fail_errno = 0;
  errno = 0;
  if (!dir(root)) {
    fail_errno = errno;
    return false;
  }
  const std::string req = std::string(root) + "/request.tsv";
  fail_stage = "request.regular";
  errno = 0;
  if (!regular(req)) {
    fail_errno = errno;
    return false;
  }
  std::string content;
  fail_stage = "request.read";
  if (!read_file_bounded(req, content, fail_errno)) return false;

  std::vector<std::string_view> lines;
  std::size_t pos = 0;
  while (pos < content.size()) {
    const auto nl = content.find('\n', pos);
    const auto end = (nl == std::string::npos) ? content.size() : nl;
    std::string_view lv(content.data() + pos, end - pos);
    if (!lv.empty() && lv.back() == '\r') lv.remove_suffix(1);
    lines.push_back(lv);
    if (nl == std::string::npos) break;
    pos = nl + 1;
  }
  fail_stage = "request.header";
  if (lines.empty() || lines[0].size() > 200) return false;
  const auto header = lines[0];
  const auto first = header.find('\t');
  const auto second = header.find('\t', first == std::string_view::npos ? 0 : first + 1);
  if (first == std::string_view::npos || second == std::string_view::npos ||
      header.substr(0, first) != "NATIVE-EMUS-QA-1") {
    return false;
  }
  id = std::string(header.substr(first + 1, second - first - 1));
  build = std::string(header.substr(second + 1));
  fail_stage = "request.id_digest";
  if (!safe(id) || !digest(build)) return false;

  fail_stage = "request.fixture";
  for (std::size_t i = 1; i < lines.size(); ++i) {
    const auto line = lines[i];
    if (line.empty()) continue;
    const auto t = line.find('\t');
    if (t == std::string_view::npos || fixtures.size() >= 16) return false;
    Fixture x{std::string(line.substr(0, t)), std::string(line.substr(t + 1))};
    if (!safe(x.system) || !safe(x.file) || !shelf::target(x.system)) return false;
    if (std::any_of(fixtures.begin(), fixtures.end(),
                    [&](const auto& y) { return x.system == y.system; })) {
      return false;
    }
    fixtures.push_back(std::move(x));
  }
  fail_stage = "ok";
  return true;
}

bool roundtrip(const std::string& path) {
  const char bytes[] = "native-emus-qa-v1";
  int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
  if (fd < 0) return false;
  auto wrote = write(fd, bytes, sizeof bytes);
  bool sync = fsync(fd) == 0;
  close(fd);
  fd = open(path.c_str(), O_RDONLY);
  if (fd < 0) return false;
  char result[sizeof bytes]{};
  auto readn = read(fd, result, sizeof result);
  close(fd);
  return wrote == (ssize_t)sizeof bytes && readn == (ssize_t)sizeof bytes && sync &&
         std::memcmp(bytes, result, sizeof bytes) == 0;
}

#ifdef NATIVE_SHELF_MULTI_CORE
void core_smoke(Report& r, const Fixture& fx, const std::string& run) {
  const shelf::LinkedEngine* engine = nullptr;
  for (const auto& e : shelf::linked_engines())
    if (e.system == fx.system) engine = &e;
  std::string tag = "core." + fx.system;
  if (!engine) {
    r.skip(tag, "not linked in this build");
    return;
  }
  auto fixture = run + "/fixtures/" + fx.file;
  if (!dir(run + "/fixtures") || !regular(fixture)) {
    r.result(tag, false, "fixture missing");
    return;
  }
  auto save = run + "/save-" + fx.system, system = run + "/system-" + fx.system;
  if (!mkdir_new(save) || !mkdir_new(system)) {
    r.result(tag, false, "isolated data directories unavailable");
    return;
  }
  // The production verified flag is intentionally NOT altered by a QA run.
  unsigned video = 0;
  std::size_t audio = 0;
  corehost::Hooks hooks{};
  hooks.video = [&](const void* pixels, unsigned w, unsigned h, std::size_t pitch, auto) {
    if (pixels && w && h && pitch) ++video;
  };
  hooks.audio_batch = [&](const std::int16_t*, std::size_t n) {
    audio += n;
    return n;
  };
  hooks.input = [](unsigned) { return corehost::InputState{}; };
  hooks.log = [](std::string_view) {};
  corehost::StaticCore core(tag, engine->api, {system, save}, std::move(hooks));
  std::string error;
  if (!core.initialize(error)) {
    r.result(tag + ".init", false, "initialization rejected");
    return;
  }
  r.result(tag + ".init", true);
  if (!core.load_path(fixture, error)) {
    r.result(tag + ".load", false, "fixture load rejected");
    core.shutdown();
    return;
  }
  r.result(tag + ".load", true);
  auto start = std::chrono::steady_clock::now();
  unsigned frames = 0;
  for (; frames < 180; ++frames) {
    core.run_frame();
    if (std::chrono::steady_clock::now() - start > std::chrono::seconds(30)) break;
  }
  r.result(tag + ".frames", frames == 180 && video > 0, "180 frames and video callbacks required");
  if (audio)
    r.result(tag + ".audio_callbacks", true);
  else
    r.skip(tag + ".audio_callbacks", "silent or unsupported test fixture");
  std::vector<std::uint8_t> state;
  if (core.save_state(state) && !state.empty())
    r.result(tag + ".state_roundtrip", core.load_state(state.data(), state.size()));
  else
    r.skip(tag + ".state_roundtrip", "serialization unavailable in this core or fixture");
  core.unload();
  core.shutdown();
  r.result(tag + ".shutdown", true, "returned from unload/shutdown");
}
#endif
}  // namespace

int main() {
  std::string id, build;
  std::vector<Fixture> fixtures;
  const char* fail_stage = "init";
  int fail_errno = 0;
  if (!request(id, build, fixtures, fail_stage, fail_errno)) {
    write_boot_error(fail_stage, fail_errno);
    return 2;
  }
  const std::string run = std::string(root) + "/" + id;
  // The owner-side preparer creates this unique directory. Existing report
  // means the test has already run or crashed; never overwrite/retry in a loop.
  errno = 0;
  if (!dir(run)) {
    write_boot_error("run.dir", errno);
    return 3;
  }
  const auto path = run + "/result.tsv";
  errno = 0;
  const int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);
  if (fd < 0) {
    write_boot_error("result.open", errno);
    return 4;
  }
  Report report{fd, 0};
  report.line("META", "run_id", id);
  report.line("META", "requested_build_sha256", build);
  report.line("META", "protocol", "NATIVE-EMUS-QA-1");
  report.result("storage.roundtrip", roundtrip(run + "/roundtrip.bin"));
  ps5rt::AppInfo info{};
  auto app = ps5rt::initialize_app({"NATIVE-EMUS-PS5-QA", run, true, false, true}, info);
  report.result("runtime.app", bool(app));
  if (app) {
    ps5rt::VideoDevice video;
    auto v = video.open();
    report.result("videoout.open", bool(v));
    if (v) {
      shelf::Library lib;
      auto frame = shelf::render(lib);
      report.result("videoout.present",
                    bool(video.present({frame.pixels.data(), frame.width, frame.height,
                                        frame.width * 4, ps5rt::PixelFormat::xrgb8888,
                                        16.f / 9.f})));
      video.close();
    } else {
      report.skip("videoout.present", "open failed");
    }
    auto inp = ps5rt::initialize_input();
    report.result("input.initialize", bool(inp));
    if (inp) {
      ps5rt::InputSnapshot snapshot{};
      auto polled = ps5rt::poll_input(snapshot);
      report.result("input.poll", bool(polled));
      report.line("INFO", "input.connected", std::to_string(ps5rt::connected_controller_count()));
      ps5rt::shutdown_input();
    } else {
      report.skip("input.poll", "initialize failed");
    }
    ps5rt::AudioDevice audio;
    auto a = audio.open({48000, 2, 256, ps5rt::SampleFormat::s16});
    report.result("audioout.open", bool(a));
    if (a) {
      auto s = audio.spec();
      auto n = std::size_t(s.channels) * s.frames_per_grain *
               (s.format == ps5rt::SampleFormat::s16 ? 2 : 4);
      if (n == 0 || n > 65536) {
        report.result("audioout.write_silence", false, "invalid negotiated grain");
      } else {
        std::vector<std::byte> silence(n);
        report.result("audioout.write_silence", bool(audio.write(silence)));
      }
      audio.close();
    } else {
      report.skip("audioout.write_silence", "open failed");
    }
    ps5rt::shutdown_app();
  }
  report.skip("vulkan.device_present",
              "no shared native Vulkan implementation linked; run validated per-engine RADV probe");
  report.skip("firmware.identity",
              "record actual system firmware and model in owner-side evidence; request hash alone is not attestation");
#ifdef NATIVE_SHELF_MULTI_CORE
  for (const auto& fixture : fixtures) core_smoke(report, fixture, run);
#else
  for (const auto& fixture : fixtures) report.skip("core." + fixture.system, "no multi-core QA build");
#endif
  report.line("META", "complete", report.failures ? "FAIL" : "PASS");
  return report.failures ? 1 : 0;
}
