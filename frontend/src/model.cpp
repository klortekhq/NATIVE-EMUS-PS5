#include "shelf/model.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <unordered_set>
#include <unordered_map>
namespace shelf {
namespace {
constexpr Target system_table[] = {
#include "../generated/targets.inc"
};
std::string lower(std::string_view s) {
 std::string out(s); for (auto& c:out) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return out;
}
std::string_view extension(std::string_view s) {
 const auto dot=s.find_last_of('.'), slash=s.find_last_of("/\\");
 return dot==s.npos || (slash!=s.npos&&dot<slash) ? std::string_view{} : s.substr(dot+1);
}
bool in(std::string_view ext,std::string_view list) {
 while(!list.empty()) {auto n=list.find(' ');if(ext==list.substr(0,n))return true;if(n==list.npos)break;list.remove_prefix(n+1);} return false;
}
std::string_view formats(std::string_view s) {
 if(s=="nes")return "nes fds unf unif";
 if(s=="snes")return "sfc smc fig bs";
 if(s=="gb"||s=="gbc")return "gb gbc";
 if(s=="gba")return "gba";
 if(s=="n64")return "n64 v64 z64";
 if(s=="nds")return "nds";
 if(s=="3ds")return "3ds cci cxi";
 if(s=="gamecube"||s=="wii")return "iso gcm rvz ciso gcz wbfs wia wad";
 if(s=="wiiu")return "wud wux wua rpx";
 if(s=="sg1000"||s=="mastersystem"||s=="gamegear"||s=="megadrive"||s=="sega32x")return "sg sms gg md gen smd 32x bin";
 if(s=="segacd"||s=="saturn")return "chd cue iso m3u ccd";
 if(s=="dreamcast"||s=="naomi"||s=="atomiswave")return "chd gdi cdi cue zip 7z";
 if(s=="ps1")return "chd cue iso img pbp ecm mds m3u";
 if(s=="ps2")return "chd iso cso zso cue";
 if(s=="ps3")return "iso pkg";
 if(s=="psp")return "iso cso chd pbp";
 if(s=="xbox")return "iso cci chd cso xiso";
 if(s=="xbox360")return "iso god stfs";
 if(s=="switch")return "nsp xci nx nup";
 if(s=="switch2")return "nx nup";
 if(s=="mame"||s=="neogeo"||s=="cps1"||s=="cps2"||s=="cps3")return "zip 7z chd";
 if(s=="pcenginecd"||s=="neogeocd"||s=="pcfx"||s=="3do"||s=="cdi")return "chd cue iso";
 if(s=="pcengine"||s=="supergrafx")return "pce sgx";
 if(s=="virtualboy")return "vb vboy";
 if(s=="wonderswan")return "ws wsc";
 if(s=="ngp")return "ngp ngc";
 if(s=="atari2600")return "a26 bin";
 if(s=="atari5200")return "a52";
 if(s=="atari7800")return "a78";
 if(s=="atarilynx")return "lnx";
 if(s=="atarijaguar")return "j64 jag";
 if(s=="c64")return "d64 t64 prg crt";
 if(s=="msx")return "rom dsk mx1 mx2";
 if(s=="zxspectrum")return "tap tzx z80 sna";
 if(s=="colecovision")return "col";
 if(s=="intellivision")return "int";
 if(s=="amiga")return "adf hdf";
 if(s=="atarist")return "st stx";
 if(s=="odyssey2")return "bin";
 // Explicit arcade board/container routing; status gates prevent launch of metadata-only entries.
 constexpr std::pair<std::string_view,std::string_view> extra[]={
#include "../generated/arcade_formats.inc"
 };
 for(auto& row:extra)if(row.first==s)return row.second;
 if(s=="model2"||s=="model3")return "zip 7z";
 // Do not guess formats for unsupported or unproven systems.
 return {};
}
bool valid_id(std::string_view id) {
 if(id.empty()||id.size()>96)return false;
 return std::all_of(id.begin(),id.end(),[](unsigned char c){return std::isalnum(c)||c=='_'||c=='-'||c=='.';});
}
bool clean(std::string_view x,std::size_t max) {
 return !x.empty()&&x.size()<=max&&std::none_of(x.begin(),x.end(),[](unsigned char c){return c<32||c==127;});
}
}
std::span<const Target> targets() noexcept { return system_table; }
const Target* target(std::string_view id) noexcept {for(auto& x:system_table)if(x.id==id)return &x;return nullptr;}
Route classify(const Game& g,Evidence e) noexcept {
 const auto* t=target(g.system);if(!t)return Route::unknown_system;
 if(t->status=="metadata-only")return Route::metadata_only;
 std::string_view ext=extension(g.path);
 char buf[16]{};if(ext.empty()||ext.size()>=sizeof buf)return Route::unsupported_format;
 for(std::size_t i=0;i<ext.size();i++)buf[i]=static_cast<char>(std::tolower(static_cast<unsigned char>(ext[i])));
 ext=std::string_view(buf,ext.size());
 if((g.system=="switch"||g.system=="switch2")&&in(ext,"nx nup nsp xci"))return Route::source_only;
 if(!in(ext,formats(g.system)))return Route::unsupported_format;
 if((in(ext,"zip 7z rar")||((g.system=="xbox"||g.system=="xbox360")&&in(ext,"iso chd cci xiso god stfs")))&&!e.container)return Route::inspect_container;
 if((in(ext,"cue gdi ccd m3u mds")||(g.system=="laserdisc"&&ext=="txt"))&&!e.descriptor)return Route::inspect_descriptor;
 if(in(ext,"pkg god stfs")&&!e.identity)return Route::inspect_identity;
 return e.runtime_adapter&&e.runtime_verified?Route::ready:Route::adapter_required;
}
std::string_view route_label(Route r) noexcept {
 switch(r){case Route::unknown_system:return "SISTEMA DESCONOCIDO";case Route::unsupported_format:return "FORMATO SIN RUTA";
 case Route::inspect_container:return "REVISAR CONTENEDOR";case Route::inspect_descriptor:return "REVISAR DESCRIPTOR";
 case Route::inspect_identity:return "VERIFICAR JUEGO BASE";case Route::source_only:return "SOLO FUENTES";
 case Route::metadata_only:return "SOLO METADATOS ARCADE";
 case Route::ready:return "LISTO";default:return "MOTOR PENDIENTE DE VALIDAR";}
}
ParseReport parse_catalog(std::string_view text,std::size_t limit) {
 ParseReport out;if(limit>100000)limit=100000;std::unordered_set<std::string> ids;
 while(!text.empty()){
  auto n=text.find('\n');auto line=text.substr(0,n);if(n==text.npos)text={};else text.remove_prefix(n+1);
  if(!line.empty()&&line.back()=='\r')line.remove_suffix(1);
  if(line.empty()||line.front()=='#')continue;
  if(out.games.size()>=limit){out.truncated=true;break;}
  if(line.size()>8192){++out.rejected;continue;}
  std::array<std::string_view,5> f{};std::size_t fields=0;
  while(fields<f.size()){auto t=line.find('\t');f[fields++]=line.substr(0,t);if(t==line.npos)break;line.remove_prefix(t+1);if(fields==f.size()){fields=6;break;}}
  if(fields<4||fields>5||!target(f[0])||!valid_id(f[1])||!clean(f[2],512)||!clean(f[3],4096)||(fields==5&&!f[4].empty()&&!clean(f[4],4096))){++out.rejected;continue;}
  std::string key=std::string(f[0])+":"+std::string(f[1]);if(!ids.insert(key).second){++out.rejected;continue;}
  out.games.push_back({std::string(f[0]),std::string(f[1]),std::string(f[2]),std::string(f[3]),std::string(f[4]),false});
 }return out;
}
void apply_metadata(std::vector<Game>& games,std::string_view text,std::string_view locale){
 std::unordered_map<std::string,std::size_t> index;
 for(std::size_t i=0;i<games.size();++i)index.emplace(games[i].system+":"+games[i].id,i);
 std::vector<unsigned> scores(games.size());auto preferred=lower(locale);auto base=preferred.substr(0,preferred.find('-'));
 while(!text.empty()){
  auto n=text.find('\n');auto line=text.substr(0,n);if(n==text.npos)text={};else text.remove_prefix(n+1);
  if(!line.empty()&&line.back()=='\r')line.remove_suffix(1);
  std::array<std::string_view,4> f{};bool valid=true;
  for(std::size_t i=0;i<3;i++){auto cut=line.find('\t');if(cut==line.npos){valid=false;break;}f[i]=line.substr(0,cut);line.remove_prefix(cut+1);}
  if(!valid)continue;f[3]=line;
  if(!valid_id(f[0])||!valid_id(f[1])||!clean(f[2],24)||!clean(f[3],12000))continue;
  auto it=index.find(std::string(f[0])+":"+std::string(f[1]));if(it==index.end())continue;
  auto lang=lower(f[2]);unsigned score=lang==preferred?4:lang==base?3:lang=="en"?2:1;
  auto& g=games[it->second];if(score>scores[it->second]||(score==scores[it->second]&&lang<g.description_locale)){g.description=std::string(f[3]);g.description_locale=lang;scores[it->second]=score;}
 }
}
Library::Library(std::vector<Game> games):games_(std::move(games)) {
 systems_.push_back("");for(auto& t:targets())if(std::any_of(games_.begin(),games_.end(),[&](const auto& g){return g.system==t.id;}))systems_.emplace_back(t.id);rebuild();
}
std::string_view Library::system()const noexcept{return systems_[system_index_];}
const Game* Library::selected()const noexcept{return index_<visible_.size()?&games_[visible_[index_]]:nullptr;}
void Library::rebuild(){
 std::string prior_system,prior_id;if(auto* g=selected()){prior_system=g->system;prior_id=g->id;}
 visible_.clear();index_=0;inspecting_=false;
 for(std::size_t i=0;i<games_.size();i++){const auto& g=games_[i];if((system().empty()||g.system==system())&&(!favourites_only_||g.favourite)&&(query_.empty()||lower(g.title+" "+g.system).find(query_)!=std::string::npos)){if(g.system==prior_system&&g.id==prior_id)index_=visible_.size();visible_.push_back(i);}}
}
void Library::filter(std::string_view text){query_=lower(text);rebuild();}
void Library::select_system(std::string_view id){auto it=std::find(systems_.begin(),systems_.end(),id);if(it!=systems_.end()){system_index_=static_cast<std::size_t>(it-systems_.begin());rebuild();}}
void Library::set_favourites_only(bool b){favourites_only_=b;rebuild();}
void Library::command(Command c){
 switch(c){case Command::left:if(index_>0)--index_;inspecting_=false;break;
 case Command::right:if(index_+1<visible_.size())++index_;inspecting_=false;break;
 case Command::previous_system:if(system_index_>0){--system_index_;rebuild();}break;
 case Command::next_system:if(system_index_+1<systems_.size()){++system_index_;rebuild();}break;
 case Command::inspect:if(selected())inspecting_=true;break;
 case Command::back:inspecting_=false;break;
 case Command::favourite:if(selected()){games_[visible_[index_]].favourite=!games_[visible_[index_]].favourite;if(favourites_only_)rebuild();}break;
 case Command::change_layout:layout_=static_cast<Layout>((static_cast<unsigned>(layout_)+1)%8);break;
 case Command::change_profile:profile_=profile_==Profile::original?Profile::enhanced:Profile::original;break;
 }
}
SessionResult Launcher::launch(const Game& game,Profile profile,Evidence evidence,std::span<const Adapter> adapters){
 evidence.runtime_adapter=false;evidence.runtime_verified=false;
 if(running_)return {Route::adapter_required,-1};
 const Adapter* match=nullptr;for(auto& adapter:adapters)if(adapter.system==game.system&&adapter.run&&adapter.verified){if(match)return {Route::adapter_required,-1};match=&adapter;}
 if(match){evidence.runtime_adapter=true;evidence.runtime_verified=true;}
 auto route=classify(game,evidence);if(route!=Route::ready||!match)return {route,-1};
 struct Guard{bool& flag;~Guard(){flag=false;}};running_=true;Guard guard{running_};
 return {Route::ready,match->run(game,profile,match->state)};
}
}
