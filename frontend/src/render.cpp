#include "shelf/render.hpp"
#include "shelf/font.hpp"
#include "shelf/presentation.hpp"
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
void text(Image& im,int x,int y,int s,std::string_view str,U color,int maxw){if(s<1)return;if(draw_system_text(im,x,y,s*11,str,color,maxw))return;int n=0;for(char c:str){if(n+6*s>maxw)break;auto idx=glyph(c);if(idx!=255)for(int yy=0;yy<7;yy++)for(int xx=0;xx<5;xx++)if(chars[idx][yy]&(1u<<(4-xx)))rect(im,x+n+xx*s,y+yy*s,s,s,color);n+=6*s;}}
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
Image render(const Library& lib,const Image* selected_cover,unsigned w,unsigned h,Evidence evidence,CoverLookup lookup,void* state,const Presentation* ui){
 if(w<480||h<270||w>1920||h>1080)return {};
 Image im{w,h,std::vector<U>(static_cast<std::size_t>(w)*h)};
 const float scale=float(w)/960.f;const int m=w/20;
 auto txt=[&](int x,int y,int size,std::string_view value,U color,int maxw){text(im,x,y,std::max(1,int(size*scale)),value,color,maxw);};
 for(unsigned y=0;y<h;y++){auto c=rgb(18+unsigned(y)*8/h,25+unsigned(y)*5/h,32+unsigned(y)*3/h);std::fill_n(im.pixels.begin()+std::size_t(y)*w,w,c);}
 // A quiet architectural frame; the collection, not dashboard chrome, is the hero.
 rect(im,m,h/8,w-2*m,1,rgb(60,70,78));
 txt(m,h/32,2,"KLORTEK",gold,w/3);txt(m+w/6,h/30,1,"Tu coleccion, a mano",muted,w/2);
 static constexpr const char* names[]={"Estanteria","Mosaico","Caratulas","Cine","Lista","Esencial","Sistemas","Moderna"};
 char label[128];std::snprintf(label,sizeof label,"%s  %u/8",names[unsigned(lib.layout())],unsigned(lib.layout())+1);
 txt(w*7/10,h/30,1,label,ink,w*3/10-m);
 std::string system=lib.system().empty()?"Todas las consolas":std::string(target(lib.system())->name);
 txt(m,h*15/100,2,system,ink,w*3/4);
 std::snprintf(label,sizeof label,"%zu juegos",lib.visible().size());txt(w*4/5,h*16/100,1,label,muted,w/5-m);
 const auto* game=lib.selected();const auto indices=lib.visible();const auto games=lib.games();
 if(!game){
  const int base=h*70/100;
  for(int i=0;i<3;i++){Game placeholder{"nes","","",{},{}};
   box(im,placeholder,w*62/100+i*w/22,base-h/3-i*4,w/10,h/3+i*4,false,nullptr);}
  txt(m,h*30/100,4,"Tu estanteria empieza aqui",ink,w*58/100);
  txt(m,h*43/100,1,"Importa tu biblioteca desde el servidor",muted,w*58/100);
  txt(m,h*49/100,1,"No hay juegos en el catalogo local.",muted,w*58/100);
  rect(im,m,h*59/100,w*37/100,h/12,rgb(53,78,87));
  txt(m+14,h*60/100,1,"X  Volver a cargar biblioteca",ink,w*37/100-28);
 }else{
  txt(m,h*24/100,3,game->title,ink,w-2*m);
  const float focus=ui?ui->focus:float(lib.index());const float reveal=ui?ui->reveal:1.f;
  const int offset=ui&&!ui->reduced_motion?int((1.f-reveal)*w/35):0;
  if(lib.layout()==Layout::minimal||lib.layout()==Layout::classic){
   std::size_t start=lib.index()>2?lib.index()-2:0;
   for(std::size_t i=start;i<indices.size()&&i<start+5;i++){
    int y=h*39/100+int(i-start)*h/11;
    bool chosen=i==lib.index();if(chosen)rect(im,m-10,y-9,w*62/100,h/12,rgb(46,66,79));
    txt(m,y,chosen?2:1,games[indices[i]].title,chosen?ink:muted,w*60/100);
   }
   box(im,*game,w*74/100+offset,h*38/100,w/7,h*40/100,true,selected_cover);
  }else if(lib.layout()==Layout::grid){
   std::size_t first=(lib.index()/8)*8;
   for(unsigned k=0;k<8&&first+k<indices.size();k++){auto i=first+k;const auto& g=games[indices[i]];
    bool selected=i==lib.index();const Image* cover=selected?selected_cover:(lookup&&!g.cover.empty()?lookup(g.cover,state):nullptr);
    int cw=w/10,ch=h*21/100,x=m+(k%4)*w*23/100,y=h*36/100+(k/4)*h*25/100;
    box(im,g,x+offset,y,cw,ch,selected,cover);txt(x+cw+9,y+8,1,g.title,selected?ink:muted,w/9);
   }
  }else{
   const int base=h*81/100;rect(im,m/2,base,w-m,h/60,rgb(157,111,72));rect(im,m/2,base+h/60,w-m,h/30,rgb(71,52,43));
   int start=std::max(0,int(focus)-4),stop=std::min(int(indices.size()),int(focus)+6);
   for(int i=start;i<stop;i++){
    const auto& g=games[indices[i]];float distance=std::abs(float(i)-focus);float prominence=std::max(0.f,1.f-distance);
    int cw=int(w*(.12f+.045f*prominence)),ch=int(h*(.36f+.09f*prominence));
    if(lib.layout()==Layout::cinematic){cw=int(cw*1.14f);ch=int(ch*1.07f);}
    int x=int(w*.5f+(float(i)-focus)*w*.17f)-cw/2+offset,y=base-ch-int(10*prominence);
    const Image* cover=std::size_t(i)==lib.index()?selected_cover:(lookup&&!g.cover.empty()?lookup(g.cover,state):nullptr);
    if(prominence>.1f)rect(im,x-6,y-6,cw+12,ch+12,rgb(73,98,109));
    box(im,g,x,y,cw,ch,std::size_t(i)==lib.index(),cover);
   }
  }
  if(lib.inspecting()){
   const int x=w*41/100+offset;rect(im,x-12,h*31/100,w-x+12,h*58/100,rgb(24,36,47));
   txt(x+18,h*34/100,2,"En detalle",gold,w-x-36);
   txt(x+18,h*43/100,2,game->title,ink,w-x-36);
   txt(x+18,h*53/100,1,route_label(classify(*game,evidence)),muted,w-x-36);
   std::string_view remaining=game->description;
   const std::size_t cols=std::max(12,(int(w)-x-36)/11);
   for(int row=0;row<3&&!remaining.empty();row++){auto n=std::min(cols,remaining.size());txt(x+18,h*60/100+row*20,1,remaining.substr(0,n),muted,w-x-36);remaining.remove_prefix(n);}
   txt(x+18,h*78/100,1,classify(*game,evidence)==Route::ready?"X  Iniciar juego":"Motor pendiente de validacion",ink,w-x-36);
   txt(x+18,h*84/100,1,"Circulo  Volver a la estanteria",muted,w-x-36);
  }
 }
 if(ui&&ui->input_known){
  std::snprintf(label,sizeof label,"%s  %u",ui->controllers?"Mando conectado":"Sin mando detectado",ui->controllers);
  txt(m,h*89/100,1,label,ui->controllers?muted:gold,w/3);
  if(!ui->status.empty())txt(w/3,h*89/100,1,ui->status,gold,w*2/3-m);
 }
 txt(m,h*95/100,1,"Flechas  Elegir     X  Detalles     L1 / R1  Sistemas     Triangulo  Vista",muted,w-2*m);
 return im;
}
bool write_ppm(const Image& im,std::string_view path){if(im.pixels.size()!=static_cast<std::size_t>(im.width)*im.height||!im.width||!im.height)return false;std::ofstream f(std::string(path),std::ios::binary);if(!f)return false;f<<"P6\n"<<im.width<<" "<<im.height<<"\n255\n";for(auto p:im.pixels){char a[]={static_cast<char>(p>>16),static_cast<char>(p>>8),static_cast<char>(p)};f.write(a,3);}return !!f;}
}
