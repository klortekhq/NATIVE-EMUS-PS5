#include <corehost/static_core.hpp>
#include <ps5rt/input.hpp>
#include <ps5rt/io.hpp>
#include <cassert>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

using namespace corehost;

namespace mock {
lr::Environment env{}; lr::VideoRefresh video{}; lr::AudioSample audio{}; lr::AudioBatch batch{}; lr::InputPoll poll{}; lr::InputState input{};
bool init_called=false, load_called=false, unload_called=false, deinit_called=false;
std::size_t last_size=0; bool allow_any_size=false;
std::uint8_t sram[8]{};
std::vector<std::pair<unsigned, unsigned>> controller_calls;
void set_env(lr::Environment v){env=v;} void set_video(lr::VideoRefresh v){video=v;} void set_audio(lr::AudioSample v){audio=v;} void set_batch(lr::AudioBatch v){batch=v;} void set_poll(lr::InputPoll v){poll=v;} void set_input(lr::InputState v){input=v;}
void init(){
  init_called=true;
  lr::Variable vars[]={{"mock_speed","Speed; normal|fast"},{nullptr,nullptr}};
  assert(env(lr::env_set_variables,vars));
  lr::LogCallback logging{};
  assert(env(lr::env_get_log_interface,&logging));
  logging.log(lr::LogLevel::info,"mock core %s\n","initialized");
}
void deinit(){deinit_called=true;}
void info(lr::SystemInfo* out){ assert(out); *out={"Mock","1","rom",false,false}; }
void controller(unsigned port,unsigned device){controller_calls.emplace_back(port,device);}
bool load(const lr::GameInfo* info){last_size=info?info->size:0; load_called=info&&info->path&&info->data&&(allow_any_size?info->size>0:info->size==4); return load_called;}
void unload(){unload_called=true;}
void av(lr::SystemAvInfo* out){ assert(out); out->geometry={320,240,640,480,4.0f/3.0f}; out->timing={60.0,44100.0}; }
void run(){poll(); static std::uint32_t pix[4]={}; video(pix,2,2,8); std::int16_t samples[4]={1,1,2,2}; batch(samples,2);}
void reset(){}
std::size_t state_size(){return 4;}
bool save(void* p,std::size_t n){if(n!=4)return false; std::memcpy(p,"TEST",4); return true;}
bool load_state(const void* p,std::size_t n){return n==4&&std::memcmp(p,"TEST",4)==0;}
void* memory(unsigned id){return id==lr::memory_save_ram?sram:nullptr;}
std::size_t memory_size(unsigned id){return id==lr::memory_save_ram?sizeof(sram):0;}
}

namespace {
constexpr char kMockEmusHexId[] =
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

class MockEmusReader final : public ps5rt::RandomAccessReader {
public:
  explicit MockEmusReader(std::string bytes) : bytes_(std::move(bytes)) {}
  ps5rt::Result size(std::uint64_t& out) const noexcept override {
    out = bytes_.size();
    return ps5rt::Result::success();
  }
  ps5rt::Result read_at(std::uint64_t offset, std::span<std::byte> dest,
                        std::size_t& out_read) noexcept override {
    out_read = 0;
    if (offset > bytes_.size()) return {ps5rt::ErrorCode::invalid_argument, 0, "oob"};
    const auto avail = bytes_.size() - static_cast<std::size_t>(offset);
    out_read = dest.size() < avail ? dest.size() : avail;
    if (out_read) std::memcpy(dest.data(), bytes_.data() + offset, out_read);
    return ps5rt::Result::success();
  }
private:
  std::string bytes_;
};

ps5rt::Result open_mock_emus(std::string_view uri, ps5rt::OpenMode mode,
                             ps5rt::RandomAccessReaderPtr& out) noexcept {
  if (mode != ps5rt::OpenMode::read_only) return {ps5rt::ErrorCode::unsupported, 0, "ro"};
  if (uri.find(kMockEmusHexId) == std::string_view::npos)
    return {ps5rt::ErrorCode::io_error, 0, "not found"};
  out = std::make_unique<MockEmusReader>("EMUS-REMOTE-ROM-DATA");
  return ps5rt::Result::success();
}
} // namespace

int main(){
  const char* path="/tmp/corehost_mock.rom";
  { std::FILE* f=std::fopen(path,"wb"); assert(f); assert(std::fwrite("ROM!",1,4,f)==4); std::fclose(f); }

  lr::StaticApi api{
    mock::set_env,mock::set_video,mock::set_audio,mock::set_batch,mock::set_poll,mock::set_input,
    mock::init,mock::deinit,mock::info,mock::controller,mock::load,mock::unload,mock::av,mock::run,
    mock::reset,mock::state_size,mock::save,mock::load_state,mock::memory,mock::memory_size};

  int frames=0; int audio_frames=0; int logs=0; int custom_env_calls=0;
  Hooks hooks{};
  hooks.video=[&](const void*,unsigned w,unsigned h,std::size_t,lr::PixelFormat){ assert(w==2&&h==2); ++frames; };
  hooks.audio_batch=[&](const std::int16_t*,std::size_t n){audio_frames+=static_cast<int>(n);return n;};
  hooks.log=[&](std::string_view msg){ assert(msg.find("initialized")!=std::string_view::npos); ++logs; };
  hooks.environment=[&](unsigned cmd, void* data){
    if (cmd != 0x7f00u || !data) return false;
    ++custom_env_calls;
    *static_cast<unsigned*>(data)=0x505331u;
    return true;
  };
  hooks.input=[](unsigned port){
    InputState s{};
    s.joypad_mask=1u<<(8u+port);
    s.left_x=123;
    s.keyboard[32u >> 6u] |= (std::uint64_t{1} << (32u & 63u));
    s.mouse_x=7; s.mouse_y=-4; s.mouse_wheel_y=1; s.mouse_buttons=1u<<0;
    return s;
  };

  StaticCore core("mock",api,{"/system","/save"},hooks);
  std::string err; assert(core.initialize(err)); assert(mock::init_called); assert(logs==1);
  assert(mock::controller_calls.size()==ps5rt::max_local_players);
  for (std::size_t port=0; port<ps5rt::max_local_players; ++port) {
    assert(mock::controller_calls[port].first==port);
    assert(mock::controller_calls[port].second==lr::device_joypad);
  }
  assert(std::string(core.system_info().library_name)=="Mock");
  assert(core.av_info().timing.sample_rate==44100.0);
  unsigned custom_env_value=0;
  assert(mock::env(0x7f00u,&custom_env_value));
  assert(custom_env_calls==1 && custom_env_value==0x505331u);
  assert(!mock::env(0x7f01u,&custom_env_value));

  lr::VfsInterfaceInfo vfs5{5, nullptr};
  assert(!mock::env(lr::env_get_vfs_interface, &vfs5));
  assert(vfs5.iface == nullptr);

  lr::VfsInterfaceInfo vfs1{1, nullptr};
  assert(mock::env(lr::env_get_vfs_interface, &vfs1));
  assert(vfs1.required_interface_version == 1);
  assert(vfs1.iface != nullptr);
  assert(vfs1.iface->open != nullptr);
  assert(vfs1.iface->read != nullptr);
  assert(vfs1.iface->write != nullptr);

  lr::Variable var{"mock_speed",nullptr};
  assert(mock::env(lr::env_get_variable,&var)); assert(std::string(var.value)=="normal");
  bool dirty=true; assert(mock::env(lr::env_get_variable_update,&dirty)); assert(!dirty);
  core.set_option("mock_speed","fast");
  assert(mock::env(lr::env_get_variable_update,&dirty)); assert(dirty);
  assert(mock::env(lr::env_get_variable_update,&dirty)); assert(!dirty);
  assert(mock::env(lr::env_get_variable,&var)); assert(std::string(var.value)=="fast");

  assert(core.load_path(path,err));
  assert(core.memory_data(lr::memory_save_ram)==mock::sram);
  assert(core.memory_size(lr::memory_save_ram)==sizeof(mock::sram));
  core.run_frame(); assert(frames==1&&audio_frames==2);
  assert(mock::input(0,lr::device_joypad,0,8)==1);
  assert(mock::input(1,lr::device_joypad,0,9)==1);
  assert(mock::input(2,lr::device_joypad,0,10)==1);
  assert(mock::input(3,lr::device_joypad,0,11)==1);
  assert(mock::input(0,lr::device_analog,lr::analog_left,lr::analog_x)==123);
  assert(mock::input(0,lr::device_keyboard,0,32)==1);
  assert(mock::input(0,lr::device_mouse,0,lr::mouse_x)==7);
  assert(mock::input(0,lr::device_mouse,0,lr::mouse_y)==-4);
  assert(mock::input(0,lr::device_mouse,0,lr::mouse_left)==1);
  assert(mock::input(0,lr::device_mouse,0,lr::mouse_wheel_up)==1);

  std::vector<std::uint8_t> state; assert(core.save_state(state)&&state.size()==4);
  assert(core.load_state(state.data(),state.size()));
  core.shutdown(); assert(mock::unload_called&&mock::deinit_called);
  std::remove(path);
  
  // Verify StaticCore loads non-need_fullpath ROMs through registered emus:// reader.
  {
    assert(ps5rt::register_random_access_backend("emus", open_mock_emus));
    StaticCore remote_core("mock-emus", api, {"/system", "/save"}, hooks);
    std::string emus_err;
    assert(remote_core.initialize(emus_err));
    mock::allow_any_size = true;
    const std::string uri = std::string("emus://mock:8787/") + kMockEmusHexId + "/game.nes";
    assert(remote_core.load_path(uri, emus_err));
    assert(mock::last_size == std::strlen("EMUS-REMOTE-ROM-DATA"));
    assert(!remote_core.load_path("emus://mock:8787/deadbeef/missing.nes", emus_err));
    remote_core.shutdown();
    assert(ps5rt::unregister_random_access_backend("emus", open_mock_emus));
  }
  return 0;
}
