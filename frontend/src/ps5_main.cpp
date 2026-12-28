#include "shelf/model.hpp"
#include "shelf/render.hpp"
#include "shelf/presentation.hpp"
#include <chrono>
#include <fcntl.h>
#include <unistd.h>
#include <ps5rt/app.hpp>
#include <ps5rt/input.hpp>
#include <ps5rt/video.hpp>
#ifdef NATIVE_SHELF_EMUS_CLIENT
#include <ps5rt/emu_server.hpp>
#include <cstdlib>
#endif
#include <fstream>
#include <cstdio>
#include <string>
#include <utility>
#include <list>
#include <algorithm>
#ifdef NATIVE_SHELF_MULTI_CORE
#include "shelf/multi_core.hpp"
#include <corehost/ps5_runner.hpp>
#elif defined(NATIVE_SHELF_LINKED_CORE)
#include <corehost/linked_core.hpp>
#include <corehost/ps5_runner.hpp>
#endif
extern "C" std::int32_t sceKernelUsleep(std::uint32_t);
namespace {
void trace(const char* stage,int value=0){int fd=open("/data/NATIVE-EMUS-PS5/frontend.log",O_WRONLY|O_CREAT|O_APPEND,0644);if(fd<0)return;char line[160];int n=std::snprintf(line,sizeof line,"%s %d\n",stage,value);if(n>0)write(fd,line,std::min<int>(n,sizeof(line)-1));close(fd);}
void capture_request(ps5rt::VideoDevice& video,const shelf::Library& library,
                     unsigned frames,unsigned controllers,unsigned buttons){
 int fd=open("/data/NATIVE-EMUS-PS5/capture.request",O_RDONLY);if(fd<0)return;
 char run[50]{};auto n=read(fd,run,sizeof(run)-1);close(fd);
 if(n<=0||n>48){trace("capture.invalid_request");return;}
 while(n>0&&(run[n-1]=='\n'||run[n-1]=='\r'))run[--n]=0;
 if(!n)return;
 for(int i=0;i<n;i++)if(!((run[i]>='a'&&run[i]<='z')||(run[i]>='A'&&run[i]<='Z')||(run[i]>='0'&&run[i]<='9')||run[i]=='-'||run[i]=='_')){trace("capture.invalid_request");return;}
 // Consume an explicit local request; no remote input or automatic game launch.
 unlink("/data/NATIVE-EMUS-PS5/capture.request");
 char path[160];std::snprintf(path,sizeof path,"/data/NATIVE-EMUS-PS5/capture-%s.ppm",run);
 auto result=video.capture_submitted_ppm(path);trace(result?"capture.saved":"capture.failed",result.native_code);
 if(!result)return;
 std::snprintf(path,sizeof path,"/data/NATIVE-EMUS-PS5/capture-%s.json",run);
 fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0644);if(fd<0)return;
 char receipt[640];int size=std::snprintf(receipt,sizeof receipt,
  "{\"title\":\"NEPS00001\",\"run\":\"%s\",\"source\":\"registered_videoout_buffer_last_submitted\",\"width\":1920,\"height\":1080,\"rendered_frames\":%u,\"connected_controllers\":%u,\"last_buttons\":%u,\"selection\":%zu,\"view\":%u,\"games\":%zu}\n",run,frames,controllers,buttons,library.index(),unsigned(library.layout()),library.games().size());
 if(size>0&&size<int(sizeof receipt))write(fd,receipt,size);close(fd);
}
std::string read_catalog(const char* path){std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)return {};auto n=f.tellg();if(n<0||n>32*1024*1024)return {};std::string s(static_cast<std::size_t>(n),'\0');f.seekg(0);if(!f.read(s.data(),n))return {};return s;}
struct CoverCache {
 struct Item{std::string path;shelf::Image art;};std::list<Item> items;
 const shelf::Image* get(std::string_view path){
  auto it=std::find_if(items.begin(),items.end(),[&](const auto& x){return x.path==path;});
  if(it==items.end()){
   auto image=shelf::load_ppm(path);
   // Limit memory even if a hand-supplied image exceeds preview dimensions.
   if(image.pixels.size()>384u*576u)image={};
   items.push_front({std::string(path),std::move(image)});if(items.size()>12)items.pop_back();
  }else items.splice(items.begin(),items,it);
  return &items.front().art;
 }
 static const shelf::Image* lookup(std::string_view path,void* state){return static_cast<CoverCache*>(state)->get(path);}
};
std::uint32_t bits(ps5rt::Button b){return static_cast<std::uint32_t>(b);}
#ifdef NATIVE_SHELF_MULTI_CORE
int run_multi(const shelf::Game& game,shelf::Profile profile,void* raw){
 if(profile!=shelf::Profile::original||!raw)return 64;
 const auto* engine=static_cast<const shelf::LinkedEngine*>(raw);
 if(engine->system!=game.system||!engine->verified)return 65;
 const corehost::Ps5RunnerConfig config{"NATIVE-EMUS-PS5",game.system.c_str(),nullptr,
  "/data/NATIVE-EMUS-PS5",game.path.c_str(),game.id.c_str()};
 return corehost::run_linked_core_ps5(config,engine->api);
}
#elif defined(NATIVE_SHELF_LINKED_CORE)
int run_linked(const shelf::Game& game,shelf::Profile profile,void*){
 // Only the explicit original profile can be honored by this adapter today.
 if(profile!=shelf::Profile::original)return 64;
 const corehost::Ps5RunnerConfig config{"NATIVE-EMUS-PS5",game.system.c_str(),nullptr,
  "/data/NATIVE-EMUS-PS5",game.path.c_str(),game.id.c_str()};
 return corehost::run_linked_core_ps5(config,corehost::linked_core_api());
}
#endif
}
int main(int argc,char** argv){
 trace("frontend.start");
 const char* catalog_path=argc>1?argv[1]:"/data/NATIVE-EMUS-PS5/library.tsv";
 auto parsed=shelf::parse_catalog(read_catalog(catalog_path));
 trace("catalog.accepted",int(parsed.games.size()));trace("catalog.rejected",int(parsed.rejected));
 shelf::Presentation view;view.status=parsed.rejected?"Algunas entradas se han rechazado":"";
 view.reduced_motion=read_catalog("/data/NATIVE-EMUS-PS5/reduced-motion.txt").starts_with("1");
 auto locale=read_catalog("/data/NATIVE-EMUS-PS5/metadata/language.txt");
 while(!locale.empty()&&(locale.back()=='\n'||locale.back()=='\r'))locale.pop_back();
 if(locale.empty()||locale.size()>24)locale="es";
 shelf::apply_metadata(parsed.games,read_catalog("/data/NATIVE-EMUS-PS5/metadata/metadata.tsv"),locale);
 shelf::Library library(std::move(parsed.games));ps5rt::AppInfo info{};ps5rt::VideoDevice video;
 bool app_open=false,input_open=false;
 auto close_menu=[&](){if(input_open){ps5rt::shutdown_input();input_open=false;}video.close();if(app_open){ps5rt::shutdown_app();app_open=false;}};
 auto open_menu=[&](){if(!ps5rt::initialize_app({"NATIVE-EMUS-PS5","/data/NATIVE-EMUS-PS5",true,false,true},info))return false;app_open=true;auto vr=video.open();trace("video.open",vr.native_code);if(!vr){close_menu();return false;}auto ir=ps5rt::initialize_input();trace("input.initialize",ir.native_code);if(!ir){view.status="No se pudo iniciar el mando";}else input_open=true;return true;};
#ifdef NATIVE_SHELF_EMUS_CLIENT
 std::string emus_token;
 std::size_t emus_read_ahead=0;
 {
  std::ifstream cfg("/data/NATIVE-EMUS-PS5/emu-server.conf");
  std::string line;
  while(std::getline(cfg,line)){
   while(!line.empty()&&(line.back()=='\r'||line.back()=='\n'))line.pop_back();
   if(line.starts_with("token="))emus_token=line.substr(6);
   else if(line.starts_with("read_ahead_bytes="))emus_read_ahead=static_cast<std::size_t>(std::strtoull(line.c_str()+17,nullptr,10));
  }
 }
 (void)ps5rt::initialize_emu_server_backend({emus_token,"NATIVE-EMUS-PS5/1",emus_read_ahead,0});
#endif
 if(!open_menu()){
#ifdef NATIVE_SHELF_EMUS_CLIENT
  ps5rt::shutdown_emu_server_backend();
#endif
  return 1;
 }
 shelf::Launcher launcher;CoverCache covers;
 #ifdef NATIVE_SHELF_MULTI_CORE
 std::vector<shelf::Adapter> linked;
 for(const auto& e:shelf::linked_engines())linked.push_back({e.system,e.verified,run_multi,const_cast<shelf::LinkedEngine*>(&e)});
 const std::span<const shelf::Adapter> adapters(linked);
 #elif defined(NATIVE_SHELF_LINKED_CORE)
 const shelf::Adapter linked{NATIVE_SHELF_LINKED_CORE_SYSTEM,NATIVE_SHELF_LINKED_CORE_VALIDATED,run_linked,nullptr};
 const std::span<const shelf::Adapter> adapters(&linked,1);
 #else
 const std::span<const shelf::Adapter> adapters;
 #endif
 auto evidence=[&](){shelf::Evidence ev{};if(auto*g=library.selected())for(auto& a:adapters)if(a.system==g->system&&a.verified&&a.run&&library.profile()==shelf::Profile::original){ev.runtime_adapter=true;ev.runtime_verified=true;}return ev;};
 bool quit=false,dirty=true;std::uint32_t last=0;int result=0;
 auto last_time=std::chrono::steady_clock::now();unsigned rendered=0;double render_total=0;unsigned last_count=99;unsigned capture_ticks=0;
 view.focus=float(library.index());float held_seconds=0.f,repeat_seconds=0.f;
 while(!quit){
  auto now=std::chrono::steady_clock::now();float dt=std::chrono::duration<float>(now-last_time).count();last_time=now;
  ps5rt::InputSnapshot snapshot{};auto polled=ps5rt::poll_input(snapshot);
  const unsigned count=ps5rt::connected_controller_count();view.input_known=true;view.controllers=count;
  if(count!=last_count){trace("input.connected",int(count));trace("input.poll",polled.native_code);last_count=count;dirty=true;}
  if(!polled)view.status="Mando no disponible - revisa la conexion";
  auto buttons=shelf::menu_buttons(snapshot);
  auto edge=buttons&~last;
  const auto directions=bits(ps5rt::Button::left)|bits(ps5rt::Button::right)|bits(ps5rt::Button::up)|bits(ps5rt::Button::down);
  if(buttons!=last){held_seconds=0.f;repeat_seconds=0.f;}else{
   held_seconds+=dt;repeat_seconds+=dt;
   if(held_seconds>.32f&&repeat_seconds>.12f){edge|=buttons&directions;repeat_seconds=0.f;}
  }
  last=buttons;if(edge){trace("input.edge",int(edge));view.last_buttons=edge;view.status="Entrada recibida";dirty=true;}
  if((buttons&bits(ps5rt::Button::options))&&(buttons&bits(ps5rt::Button::touchpad)))quit=true;
  const auto command=[&](ps5rt::Button button,shelf::Command cmd){if(edge&bits(button)){library.command(cmd);view.reveal=0.f;dirty=true;}};
  command(ps5rt::Button::left,shelf::Command::left);command(ps5rt::Button::right,shelf::Command::right);
  if(edge&bits(ps5rt::Button::up)){for(int i=0;i<(library.layout()==shelf::Layout::grid?4:1);i++)library.command(shelf::Command::left);dirty=true;}
  if(edge&bits(ps5rt::Button::down)){for(int i=0;i<(library.layout()==shelf::Layout::grid?4:1);i++)library.command(shelf::Command::right);dirty=true;}
  command(ps5rt::Button::l1,shelf::Command::previous_system);command(ps5rt::Button::r1,shelf::Command::next_system);
  if(edge&bits(ps5rt::Button::cross)){
   if(library.games().empty()){auto reload=shelf::parse_catalog(read_catalog(catalog_path));trace("catalog.reload",int(reload.games.size()));library=shelf::Library(std::move(reload.games));view.status=library.games().empty()?"Catalogo no disponible - sincroniza el servidor":"Biblioteca cargada";view.focus=0;dirty=true;}
   const auto* selected=library.selected();auto ev=evidence();
   if(selected&&library.inspecting()&&shelf::classify(*selected,ev)==shelf::Route::ready){
    // Close all host services before the standalone core owns them. Preserve selection on return.
    auto game=*selected;close_menu();auto session=launcher.launch(game,library.profile(),ev,adapters);
    if(!open_menu()){result=6;break;}
    if(session.exit_code!=0)std::fprintf(stderr,"shelf core exit %d\n",session.exit_code);
    last=buttons;library.command(shelf::Command::back);dirty=true;
   }else{library.command(shelf::Command::inspect);view.reveal=0.f;dirty=true;}
  }
  command(ps5rt::Button::circle,shelf::Command::back);command(ps5rt::Button::square,shelf::Command::favourite);command(ps5rt::Button::triangle,shelf::Command::change_layout);
  command(ps5rt::Button::options,shelf::Command::change_profile);
  const bool moving=view.moving(float(library.index()));
  view.advance(float(library.index()),dt);
  if((dirty||moving)&&!quit){
   const auto begin=std::chrono::steady_clock::now();
   shelf::Image art;if(auto* g=library.selected();g&&!g->cover.empty())art=*covers.get(g->cover);
   auto frame=shelf::render(library,&art,960,540,evidence(),CoverCache::lookup,&covers,&view);
   auto presented=video.present({frame.pixels.data(),frame.width,frame.height,frame.width*4,ps5rt::PixelFormat::xrgb8888,16.f/9.f});
   if(!presented){trace("video.present.failed",presented.native_code);result=5;break;}
   if(rendered++==0)trace("frontend.first_frame_submitted");
   render_total+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
   if(rendered%60==0)trace("frontend.mean_render_present_ms",int(render_total/rendered));
   dirty=false;
  }
  if(rendered&&++capture_ticks>=60){capture_ticks=0;capture_request(video,library,rendered,count,view.last_buttons);}
  // Delta-time transitions render while moving; idle frames do not spin the renderer.
  (void)sceKernelUsleep(16000);
 }
 close_menu();
#ifdef NATIVE_SHELF_EMUS_CLIENT
 ps5rt::shutdown_emu_server_backend();
#endif
 return result;
}
