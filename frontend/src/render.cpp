#include "shelf/render.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <limits>
#include <string>
namespace shelf {
namespace {
using U=std::uint32_t;
constexpr U rgb(unsigned r,unsigned g,unsigned b){return 0xff000000u|(r<<16)|(g<<8)|b;}
constexpr U ink=rgb(243,239,222),muted=rgb(177,181,164),gold=rgb(218,189,136);
constexpr std::array<U,8> palette{rgb(65,91,78),rgb(77,81,106),rgb(116,76,53),rgb(77,100,106),rgb(96,72,112),rgb(62,95,101),rgb(126,99,61),rgb(89,77,68)};
constexpr std::array<std::array<unsigned char,7>,37> chars={{
{{14,17,17,31,17,17,17}},{{30,17,17,30,17,17,30}},{{14,17,16,16,16,17,14}},{{30,17,17,17,17,17,30}},{{31,16,16,30,16,16,31}},{{31,16,16,30,16,16,16}},{{14,17,16,23,17,17,15}},{{17,17,17,31,17,17,17}},{{14,4,4,4,4,4,14}},{{7,2,2,2,18,18,12}},{{17,18,20,24,20,18,17}},{{16,16,16,16,16,16,31}},{{17,27,21,21,17,17,17}},{{17,25,21,19,17,17,17}},{{14,17,17,17,17,17,14}},{{30,17,17,30,16,16,16}},{{14,17,17,17,21,18,13}},{{30,17,17,30,20,18,17}},{{15,16,16,14,1,1,30}},{{31,4,4,4,4,4,4}},{{17,17,17,17,17,17,14}},{{17,17,17,17,17,10,4}},{{17,17,17,21,21,21,10}},{{17,17,10,4,10,17,17}},{{17,17,10,4,4,4,4}},{{31,1,2,4,8,16,31}},
{{14,17,19,21,25,17,14}},{{4,12,4,4,4,4,14}},{{14,17,1,2,4,8,31}},{{30,1,1,14,1,1,30}},{{2,6,10,18,31,2,2}},{{31,16,16,30,1,1,30}},{{14,16,16,30,17,17,14}},{{31,1,2,4,8,8,8}},{{14,17,17,14,17,17,14}},{{14,17,17,15,1,1,14}},{{0,0,0,31,0,0,0}}}};
unsigned char glyph(char c){auto u=static_cast<unsigned char>(std::toupper(static_cast<unsigned char>(c)));if(u>='A'&&u<='Z')return u-'A';if(u>='0'&&u<='9')return u-'0'+26;if(u=='-')return 36;return 255;}
void rect(Image& im,int x,int y,int w,int h,U c){int left=std::max(0,x),right=std::min<int>(im.width,x+w),top=std::max(0,y),bottom=std::min<int>(im.height,y+h);if(right<=left||bottom<=top)return;for(int yy=top;yy<bottom;yy++)std::fill(im.pixels.begin()+static_cast<std::size_t>(yy)*im.width+left,im.pixels.begin()+static_cast<std::size_t>(yy)*im.width+right,c);}
void text(Image& im,int x,int y,int s,std::string_view str,U color,int maxw){if(s<1)return;int n=0;for(char c:str){if(n+6*s>maxw)break;auto idx=glyph(c);if(idx!=255)for(int yy=0;yy<7;yy++)for(int xx=0;xx<5;xx++)if(chars[idx][yy]&(1u<<(4-xx)))rect(im,x+n+xx*s,y+yy*s,s,s,color);n+=6*s;}}
U shade(U c,unsigned p){return rgb(((c>>16)&255)*p/100,((c>>8)&255)*p/100,(c&255)*p/100);}
unsigned hash(std::string_view x){unsigned n=2166136261u;for(unsigned char c:x)n=(n^c)*16777619u;return n;}
void art(Image& im,const Image* cover,int x,int y,int w,int h){if(!cover||!cover->width||!cover->height||cover->pixels.size()!=static_cast<std::size_t>(cover->width)*cover->height)return;for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++){int px=x+xx,py=y+yy;if(px>=0&&py>=0&&px<static_cast<int>(im.width)&&py<static_cast<int>(im.height))im.pixels[static_cast<std::size_t>(py)*im.width+px]=cover->pixels[static_cast<std::size_t>(yy)*cover->height/h*cover->width+static_cast<std::size_t>(xx)*cover->width/w];}}
void box(Image& im,const Game& g,int x,int y,int w,int h,bool selected,const Image* cover){
 const U c=palette[hash(g.system)%palette.size()];int depth=std::max(5,w/11);
 rect(im,x+5,y+7,w+depth,h+3,rgb(20,19,15));rect(im,x+w,y+depth,w/10,h-depth,shade(c,55));
 rect(im,x,y,w,h,selected?gold:shade(c,68));rect(im,x+2,y+2,w-4,h-4,c);
 if(cover&&cover->width)art(im,cover,x+3,y+3,w-6,h-6);
 else{rect(im,x+3,y+3,w-6,h/8,shade(c,65));text(im,x+7,y+6,1,g.system,ink,w-12);rect(im,x+w/5,y+h/3,w*3/5,h/4,shade(c,82));rect(im,x+w/5+4,y+h/3+4,w*3/5-8,h/4-8,c);text(im,x+6,y+h*3/4,1,g.title,ink,w-12);}
 rect(im,x+1,y+1,w-2,2,selected?gold:shade(c,90));if(g.favourite)rect(im,x+w-12,y+5,7,7,gold);
}
}
Image load_ppm(std::string_view path){std::ifstream f(std::string(path),std::ios::binary);if(!f)return {};std::string magic;unsigned w=0,h=0,max=0;f>>magic>>w>>h>>max;if(magic!="P6"||!w||!h||w>2048||h>2048||max!=255)return {};char ws{};f.get(ws);if(!std::isspace(static_cast<unsigned char>(ws)))return {};Image im{w,h,std::vector<U>(static_cast<std::size_t>(w)*h)};for(auto& p:im.pixels){unsigned char b[3];if(!f.read(reinterpret_cast<char*>(b),3))return {};p=rgb(b[0],b[1],b[2]);}return im;}
Image render(const Library& lib,const Image* selected_cover,unsigned w,unsigned h,Evidence evidence,CoverLookup lookup,void* state){
 if(w<480||h<270||w>1920||h>1080)return {};
 Image im{w,h,std::vector<U>(static_cast<std::size_t>(w)*h)};
 for(unsigned y=0;y<h;y++){auto c=rgb(27-(y*8/h),31-(y*9/h),25-(y*6/h));std::fill_n(im.pixels.begin()+static_cast<std::size_t>(y)*w,w,c);}
 int unit=std::max(1,static_cast<int>(w)/960);int m=w/25;
 text(im,m,h/20,3*unit,"KLORTEK  NATIVE EMUS",gold,w-2*m);
 std::string system=lib.system().empty()?"TODAS LAS CONSOLAS":std::string(target(lib.system())->name);
 text(im,m,h/9,unit,system,muted,w-2*m);
 const auto* g=lib.selected();const auto mode=lib.profile()==Profile::original?"ORIGINAL":"ENHANCED";
 text(im,m,h/6,2*unit,g?g->title:"IMPORTA TU BIBLIOTECA",ink,w*2/3-m);
 if(g){auto* t=target(g->system);text(im,m,h/4,unit,t?t->core:"",muted,w*2/3-m);text(im,m,h/4+16*unit,unit,route_label(classify(*g,evidence)),gold,w*2/3-m);}
 text(im,m,h/3+8*unit,unit,mode,ink,w*2/3-m);
 if(lib.inspecting()&&g){
  // The compact built-in font only supports Latin glyphs. Preserve UTF-8 data
  // verbatim; do not pretend unsupported scripts are rendered.
  bool latin=std::all_of(g->description.begin(),g->description.end(),[](unsigned char c){return c<128;});
  if(!g->description.empty()&&latin){const auto cols=static_cast<std::size_t>((w*2/3-m)/(6*unit));std::string_view remain=g->description;
   for(int row=0;row<8&&!remain.empty();row++){auto take=std::min(cols,remain.size());if(take<remain.size()){auto space=remain.substr(0,take).find_last_of(' ');if(space!=std::string_view::npos&&space>0)take=space;}text(im,m,h*39/100+row*12*unit,unit,remain.substr(0,take),muted,w*2/3-m);remain.remove_prefix(take);while(!remain.empty()&&remain.front()==' ')remain.remove_prefix(1);}
  }else if(!g->description.empty())text(im,m,h*39/100,unit,"TEXTO UTF-8 GUARDADO - FUENTE PENDIENTE",muted,w*2/3-m);
  int bw=w/4,bh=h/2;box(im,*g,w-bw-m-14,h/8,bw,bh,true,selected_cover);text(im,m,h*7/10,2*unit,"CIRCULO VOLVER",ink,w-2*m);text(im,m,h*8/10,unit,classify(*g,evidence)==Route::ready?"X  JUGAR":"MOTOR NATIVO NO VALIDADO",muted,w-2*m);return im;}
 if(g)box(im,*g,w*3/4,h/12,w/7,h/3,true,selected_cover);
 const int shelf_y=h*49/100,base=h*88/100;rect(im,m/2,shelf_y-10,w-m,h*40/100,rgb(22,24,19));rect(im,m/2,base,w-m,h/60,rgb(158,116,76));rect(im,m/2,base+h/60,w-m,h/35,rgb(84,58,35));
 const auto indices=lib.visible();const auto games=lib.games();
 if(lib.layout()==Layout::minimal||lib.layout()==Layout::classic){
  std::size_t start=lib.index()>2?lib.index()-2:0;for(std::size_t i=start;i<indices.size()&&i<start+5;i++){int y=shelf_y+10+static_cast<int>(i-start)*((base-shelf_y)/5);if(i==lib.index())rect(im,m,y-3,w-2*m,20*unit,rgb(59,64,50));text(im,m+10,y,unit,games[indices[i]].title,ink,w-2*m-20);}
 }else{
  int bw=w/(lib.layout()==Layout::cinematic?8:10),bh=(base-shelf_y)*84/100,step=bw+bw/4,slots=(w-2*m)/step;
  std::size_t start=lib.index()>static_cast<std::size_t>(slots/2)?lib.index()-slots/2:0;
  if(indices.size()>static_cast<std::size_t>(slots))start=std::min(start,indices.size()-slots);else start=0;
  int columns=lib.layout()==Layout::grid?slots*2:slots;
  for(int i=0;i<columns&&start+static_cast<std::size_t>(i)<indices.size();i++){auto index=start+i;bool sel=index==lib.index();int x=m+(i%slots)*step,y=base-bh-(sel?8:0);int height=bh;if(lib.layout()==Layout::grid){height=bh/2;y=base-bh+(i/slots)*(bh/2);}if(lib.layout()==Layout::coverflow&&!sel){height=height*9/10;y=base-height;}const auto& entry=games[indices[index]];const Image* cover=sel?selected_cover:(lookup&&!entry.cover.empty()?lookup(entry.cover,state):nullptr);box(im,entry,x,y,bw,height,sel,cover);}
 }
 text(im,m,h*94/100,unit,"FLECHAS NAVEGAR   X EXAMINAR   L1 R1 SISTEMA   TRIANGULO VISTA",muted,w-2*m);return im;
}
bool write_ppm(const Image& im,std::string_view path){if(im.pixels.size()!=static_cast<std::size_t>(im.width)*im.height||!im.width||!im.height)return false;std::ofstream f(std::string(path),std::ios::binary);if(!f)return false;f<<"P6\n"<<im.width<<" "<<im.height<<"\n255\n";for(auto p:im.pixels){char a[]={static_cast<char>(p>>16),static_cast<char>(p>>8),static_cast<char>(p)};f.write(a,3);}return !!f;}
}
