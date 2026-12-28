#include "shelf/model.hpp"
#include "shelf/render.hpp"
#include "shelf/presentation.hpp"
#include "shelf/graphics.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <unordered_set>
using namespace shelf;
int run(const Game& g,Profile p,void* raw){assert(g.id=="a");assert(p==Profile::enhanced);++*static_cast<int*>(raw);return 0;}
int main(){
 std::unordered_set<std::string_view> ids;for(auto x:targets())assert(ids.insert(x.id).second);assert(ids.contains("switch2"));assert(ids.size()>=73);
 assert(target("teknoparrot")&&target("mame")&&target("triforce"));
 Game tp{"teknoparrot","tp","profile","/local/a.exe",""};assert(classify(tp,{true,true,true,true,true})==Route::metadata_only);
 assert(graphics_path(*target("nes"),Profile::original,{true,true,true,false,false,false,false})==GraphicsPath::software_videoout);
 assert(graphics_path(*target("nes"),Profile::original,{true,true,true,true,true,false,false})==GraphicsPath::software_vulkan_present);
 assert(graphics_path(*target("ps2"),Profile::original,{true,false,false,true,true,true,false})==GraphicsPath::native_vulkan);
 assert(graphics_path(*target("ps2"),Profile::enhanced,{true,false,false,true,true,true,false})==GraphicsPath::unavailable);
 const std::string input="# comment\nps2\ta\tAstral\t/my/a.iso\nps1\tb\tEuropa\t/my/b.chd\nsnes\tc\tNebula\t/my/c.sfc\nps2\ta\tDuplicate\t/x.iso\nno\td\tUnknown\t/x.rom\nps2\tx/invalid\tBad\t/x.iso\nps3\td\tPKG\t/my/d.pkg\n";
 auto p=parse_catalog(input);assert(p.games.size()==4&&p.rejected==3&&!p.truncated);assert(parse_catalog(input,1).truncated);
 assert(classify(p.games[0])==Route::adapter_required);assert(classify(p.games[3])==Route::inspect_identity);
 Game a{"switch2","x","NX","/local/x.nx",""};assert(classify(a,{true,true,true,true,true})==Route::source_only);
 Game cue{"ps1","q","Cue","/local/q.cue",""};assert(classify(cue)==Route::inspect_descriptor);assert(classify(cue,{false,true,false,true,true})==Route::ready);
 Game xiso{"xbox","x","ISO","/local/x.iso",""};assert(classify(xiso)==Route::inspect_container);
 Game ext{"nes","z","NES","/local/z.CHD",""};assert(classify(ext)==Route::unsupported_format);
 Game gb{"gb","z","GB","/local/z.GB",""};assert(classify(gb)==Route::adapter_required);
 apply_metadata(p.games,"ps2\ta\ten\tEnglish\nps2\ta\tes\tEspañol\nps2\ta\tja\t日本語\n", "es-MX");assert(p.games[0].description=="Español"&&p.games[0].description_locale=="es");
 Library lib(p.games);assert(lib.selected()->id=="a");lib.command(Command::right);assert(lib.selected()->id=="b");lib.command(Command::right);assert(lib.selected()->id=="c");lib.command(Command::right);assert(lib.selected()->id=="d");lib.command(Command::right);assert(lib.selected()->id=="d");
 lib.filter("neb");assert(lib.visible().size()==1&&lib.selected()->id=="c");lib.command(Command::inspect);assert(lib.inspecting());lib.command(Command::back);assert(!lib.inspecting());lib.command(Command::favourite);lib.set_favourites_only(true);assert(lib.visible().size()==1);lib.command(Command::favourite);assert(!lib.selected());lib.set_favourites_only(false);lib.filter("");lib.select_system("ps2");assert(lib.visible().size()==1&&lib.selected()->id=="a");
 for(int i=0;i<8;i++){auto pic=render(lib);assert(pic.pixels.size()==960u*540u);lib.command(Command::change_layout);}assert(lib.layout()==Layout::bookshelf);
 assert(render(lib,nullptr,0,0).pixels.empty());assert(render(lib,nullptr,99999,99999).pixels.empty());
 Launcher launcher;int called=0;Adapter ad{"ps2",true,run,&called};Adapter unchecked{"ps2",false,run,&called};
 assert(launcher.launch(p.games[0],Profile::enhanced,{},std::span(&unchecked,1)).route==Route::adapter_required);
 assert(launcher.launch(p.games[0],Profile::enhanced,{},std::span(&ad,1)).exit_code==0&&called==1);
 assert(launcher.launch(a,Profile::enhanced,{},std::span(&ad,1)).route==Route::source_only&&called==1);
 Adapter duplicates[]={ad,ad};assert(launcher.launch(p.games[0],Profile::enhanced,{},duplicates).route==Route::adapter_required);
 assert(load_ppm("/nonexistent/cover").pixels.empty());
 Image sample{2,2,{0xffff0000,0xff00ff00,0xff0000ff,0xffffffff}};const char* path="shelf-test-fixture.ppm";
 assert(write_ppm(sample,path));auto check=load_ppm(path);assert(check.pixels==sample.pixels);std::remove(path);
 ps5rt::InputSnapshot pads{};pads.controllers[2].connected=true;pads.controllers[2].buttons=static_cast<unsigned>(ps5rt::Button::triangle);
 assert(menu_buttons(pads)==static_cast<unsigned>(ps5rt::Button::triangle));
 pads.controllers[0].buttons=static_cast<unsigned>(ps5rt::Button::cross);assert(menu_buttons(pads)==static_cast<unsigned>(ps5rt::Button::triangle));
 pads.controllers[2].buttons=0;pads.controllers[2].left.x=.8f;assert(menu_buttons(pads)&static_cast<unsigned>(ps5rt::Button::right));
 pads.controllers[2].left.x=.2f;assert(menu_buttons(pads)==0);
 Presentation motion;motion.advance(3.f,.016f);assert(motion.focus>0&&motion.focus<3);
 motion.reduced_motion=true;motion.advance(3.f,.016f);assert(motion.focus==3.f);
 Library empty;auto first=render(empty);empty.command(Command::change_layout);auto second=render(empty);assert(first.pixels!=second.pixels);
 std::puts("Shelf model, guarded dispatch, layout navigation and image tests passed");
}
