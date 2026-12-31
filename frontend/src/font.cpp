#include "shelf/font.hpp"
#include "shelf/render.hpp"
#include <algorithm>
#include <map>
#include <vector>
#ifdef NATIVE_SHELF_SYSTEM_FONT
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "../../third_party/stb/stb_truetype.h"
#endif
namespace shelf {
bool draw_system_text(Image& image,int x,int y,int height,std::string_view text,std::uint32_t color,int width){
#ifdef NATIVE_SHELF_SYSTEM_FONT
 struct Glyph {int w{},h{},dx{},dy{},advance{};std::vector<unsigned char> pixels;};
 struct Font {
  std::vector<unsigned char> bytes;stbtt_fontinfo info{};bool ready{};std::map<std::pair<int,unsigned>,Glyph> glyphs;
  Font(){
   for(const char* path:{"/preinst/common/font/SST-Roman.otf","/preinst/common/font/SST-Medium.otf","/preinst/common/font/DFHEI5-SONY.ttf"}){
    int fd=open(path,O_RDONLY);if(fd<0)continue;struct stat st{};
    if(fstat(fd,&st)||st.st_size<=0||st.st_size>16*1024*1024){close(fd);continue;}
    bytes.resize(st.st_size);std::size_t done=0;while(done<bytes.size()){auto n=read(fd,bytes.data()+done,bytes.size()-done);if(n<=0)break;done+=n;}close(fd);
    if(done==bytes.size()&&stbtt_InitFont(&info,bytes.data(),stbtt_GetFontOffsetForIndex(bytes.data(),0))){ready=true;break;}
   }
  }
  const Glyph& glyph(int size,unsigned cp){
   auto key=std::pair{size,cp};auto it=glyphs.find(key);if(it!=glyphs.end())return it->second;
   if(glyphs.size()>2048)glyphs.clear();Glyph g;float scale=stbtt_ScaleForPixelHeight(&info,size);int adv,bearing;
   stbtt_GetCodepointHMetrics(&info,cp,&adv,&bearing);g.advance=static_cast<int>(adv*scale+.5f);
   auto* bitmap=stbtt_GetCodepointBitmap(&info,0,scale,cp,&g.w,&g.h,&g.dx,&g.dy);
   if(bitmap){g.pixels.assign(bitmap,bitmap+g.w*g.h);stbtt_FreeBitmap(bitmap,nullptr);}return glyphs.emplace(key,std::move(g)).first->second;
  }
 };
 static Font font;if(!font.ready)return false;
 int pen=x;for(std::size_t i=0;i<text.size();){unsigned cp=static_cast<unsigned char>(text[i++]);
  if(cp>=0xc0){unsigned n=cp<0xe0?1:cp<0xf0?2:3;cp&=(1u<<(6-n))-1;while(n--&&i<text.size())cp=(cp<<6)|(static_cast<unsigned char>(text[i++])&63);}
  const auto& g=font.glyph(height,cp);if(pen+g.advance>x+width)break;
  for(int yy=0;yy<g.h;yy++)for(int xx=0;xx<g.w;xx++){int px=pen+g.dx+xx,py=y+height+g.dy+yy;if(px<0||py<0||px>=static_cast<int>(image.width)||py>=static_cast<int>(image.height))continue;
   unsigned a=g.pixels[yy*g.w+xx];auto& dest=image.pixels[std::size_t(py)*image.width+px];unsigned out=0xff000000;
   for(unsigned shift:{0u,8u,16u})out|=((((color>>shift)&255)*a+((dest>>shift)&255)*(255-a))/255)<<shift;dest=out;
  }pen+=g.advance;
 }return true;
#else
 (void)image;(void)x;(void)y;(void)height;(void)text;(void)color;(void)width;return false;
#endif
}
}
