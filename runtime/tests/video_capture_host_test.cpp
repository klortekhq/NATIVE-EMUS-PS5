#include <ps5rt/video.hpp>
#include <cassert>
#include <cstdlib>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
extern "C" {
std::size_t sceKernelGetDirectMemorySize(){return 64*1024*1024;}
int sceKernelAllocateDirectMemory(std::int64_t,std::int64_t,std::size_t,std::size_t,int,std::int64_t* out){*out=0;return 0;}
int sceKernelMapDirectMemory(void** out,std::size_t n,int,int,std::int64_t,std::size_t){*out=std::calloc(1,n);return *out?0:-1;}
int sceKernelMunmap(void* p,std::size_t){std::free(p);return 0;}
int sceKernelReleaseDirectMemory(std::int64_t,std::size_t){return 0;}
int sceSystemServiceHideSplashScreen(){return 0;}
int sceVideoOutOpen(std::int32_t,std::int32_t,std::int32_t,const void*){return 1;}
int sceVideoOutClose(std::int32_t){return 0;}
int sceVideoOutSetFlipRate(std::int32_t,std::int32_t){return 0;}
int sceVideoOutSubmitFlip(std::int32_t,std::int32_t,std::uint32_t,std::int64_t){return 0;}
int sceVideoOutWaitVblank(std::int32_t){return 0;}
int sceVideoOutGetFlipStatus(std::int32_t,void*){return 0;}
int sceVideoOutUnregisterBuffers(std::int32_t,std::int32_t){return 0;}
void sceVideoOutSetBufferAttribute2(void*,std::uint64_t,std::uint32_t,std::uint32_t,std::uint32_t,std::uint64_t,std::uint32_t,std::uint64_t){}
int sceVideoOutRegisterBuffers2(std::int32_t,std::int32_t,std::int32_t,void*,std::int32_t,void*,std::int32_t,void*){return 0;}
}
int main(){
 ps5rt::VideoDevice v;assert(!v.capture_submitted_ppm("capture-unused.ppm"));assert(v.open());
 std::uint32_t pixels[]={0xffff0000,0xff0000ff};
 assert(v.present({pixels,2,1,8,ps5rt::PixelFormat::xrgb8888,16.f/9.f}));
 assert(!v.capture_submitted_ppm(nullptr));
 const char* path="video-capture-fixture.ppm";std::remove(path);assert(v.capture_submitted_ppm(path));
 assert(!v.capture_submitted_ppm(path)); // Never overwrite evidence.
 std::ifstream f(path,std::ios::binary);std::string magic;unsigned w,h,max;f>>magic>>w>>h>>max;f.get();
 assert(magic=="P6"&&w==1920&&h==1080&&max==255);
 std::vector<unsigned char> data((std::istreambuf_iterator<char>(f)),{});assert(data.size()==1920u*1080u*3);
 for(unsigned y:{0u,539u,1079u})for(unsigned x:{0u,959u,960u,1919u}){
  auto p=(y*1920u+x)*3;assert(data[p]==(x<960?255:0));assert(data[p+1]==0);assert(data[p+2]==(x<960?0:255));
 }
 std::remove(path);v.close();assert(!v.capture_submitted_ppm(path));
 std::puts("Submitted VideoOut buffer readback, tiled pixels and exclusive output passed");
}
