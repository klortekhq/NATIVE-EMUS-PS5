#include "shelf/render.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
int main(int argc,char**argv){
 std::string raw;
 if(argc>2){std::ifstream f(argv[2],std::ios::binary|std::ios::ate);if(!f||f.tellg()<0||f.tellg()>32*1024*1024)return 2;f.seekg(0);raw.assign(std::istreambuf_iterator<char>(f),{});}
 else raw="# Demo only\nps2\tastral\tAstral Circuit\t/demo/astral.iso\nps1\teuropa\tEchoes of Europa\t/demo/europa.chd\ngamecube\tjade\tJade Meridian\t/demo/jade.rvz\nsnes\tstarwood\tStarwood Quest\t/demo/starwood.sfc\ndreamcast\ttide\tChromatic Tide\t/demo/tide.chd\n";
 auto result=shelf::parse_catalog(raw);shelf::Library lib(std::move(result.games));
 shelf::Image cover;if(auto*g=lib.selected();g&&!g->cover.empty())cover=shelf::load_ppm(g->cover);
 return shelf::write_ppm(shelf::render(lib,&cover),argc>1?argv[1]:"shelf.ppm")?0:1;
}
