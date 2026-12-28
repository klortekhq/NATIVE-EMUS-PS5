#include "shelf/model.hpp"
#include "shelf/render.hpp"
#include <ps5rt/app.hpp>
#include <ps5rt/input.hpp>
#include <ps5rt/video.hpp>
#include <fstream>
#include <string>
#include <utility>
extern "C" std::int32_t sceKernelUsleep(std::uint32_t);
namespace {
std::string read_catalog(const char* path){std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)return {};auto n=f.tellg();if(n<0||n>32*1024*1024)return {};std::string s(static_cast<std::size_t>(n),'\0');f.seekg(0);if(!f.read(s.data(),n))return {};return s;}
std::uint32_t bits(ps5rt::Button b){return static_cast<std::uint32_t>(b);}
}
int main(int argc,char** argv){
 auto parsed=shelf::parse_catalog(read_catalog(argc>1?argv[1]:"/data/NATIVE-EMUS-PS5/library.tsv"));
 shelf::Library library(std::move(parsed.games));ps5rt::AppInfo info{};
 if(!ps5rt::initialize_app({"NATIVE-EMUS-PS5","/data/NATIVE-EMUS-PS5",true,false,true},info))return 1;
 ps5rt::VideoDevice video;if(!video.open()){ps5rt::shutdown_app();return 2;}if(!ps5rt::initialize_input()){video.close();ps5rt::shutdown_app();return 3;}
 bool quit=false,dirty=true;std::uint32_t last=0;int result=0;
 while(!quit){
  ps5rt::InputSnapshot snapshot{};if(!ps5rt::poll_input(snapshot)){result=4;break;}
  auto buttons=snapshot.controllers[0].connected?snapshot.controllers[0].buttons:0u;
  auto edge=buttons&~last;last=buttons;
  if((buttons&bits(ps5rt::Button::options))&&(buttons&bits(ps5rt::Button::touchpad)))quit=true;
  const auto command=[&](ps5rt::Button button,shelf::Command cmd){if(edge&bits(button)){library.command(cmd);dirty=true;}};
  command(ps5rt::Button::left,shelf::Command::left);command(ps5rt::Button::right,shelf::Command::right);
  command(ps5rt::Button::l1,shelf::Command::previous_system);command(ps5rt::Button::r1,shelf::Command::next_system);
  command(ps5rt::Button::cross,shelf::Command::inspect);command(ps5rt::Button::circle,shelf::Command::back);
  command(ps5rt::Button::square,shelf::Command::favourite);command(ps5rt::Button::triangle,shelf::Command::change_layout);
  command(ps5rt::Button::options,shelf::Command::change_profile);
  if(dirty&&!quit){shelf::Image art;if(auto* g=library.selected();g&&!g->cover.empty())art=shelf::load_ppm(g->cover);auto frame=shelf::render(library,&art);if(!video.present({frame.pixels.data(),frame.width,frame.height,frame.width*4,ps5rt::PixelFormat::xrgb8888,16.f/9.f})){result=5;break;}dirty=false;}
  (void)sceKernelUsleep(16000);
 }
 ps5rt::shutdown_input();video.close();ps5rt::shutdown_app();return result;
}
