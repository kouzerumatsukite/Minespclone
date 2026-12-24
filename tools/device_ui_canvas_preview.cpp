// Host preview for the shared device_ui Wi-Fi keyboard renderer.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <stdexcept>
#define CANVAS_WIDTH 128
#define PROGMEM
#define IRAM_ATTR
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#define pgm_read_word_unaligned(p) (*(const uint16_t*)(p))
#define pgm_read_dword_unaligned(p) (*(const uint32_t*)(p))
#include "firmware/minespclone/src/ui/fonts.h"
#include "firmware/minespclone/src/ui/device_ui_keyboard_renderer.h"
void pixel(int,int,int,int) {}
namespace preview {
constexpr int W=128,H=128;
struct Canvas {
 std::array<uint16_t,W*H> pixels{};
 void clear(uint16_t c){pixels.fill(c);}
 void pixelAt(int x,int y,uint16_t c){if((unsigned)x<W&&(unsigned)y<H)pixels[y*W+x]=c;}
 void fill(int x,int y,int w,int h,uint16_t c){int x0=std::max(0,x),y0=std::max(0,y),x1=std::min(W,x+w),y1=std::min(H,y+h);for(int yy=y0;yy<y1;++yy)for(int xx=x0;xx<x1;++xx)pixelAt(xx,yy,c);}
 void rect(int x,int y,int w,int h,uint16_t c){if(w<=0||h<=0)return;fill(x,y,w,1,c);fill(x,y+h-1,w,1,c);fill(x,y,1,h,c);fill(x+w-1,y,1,h,c);}
 void ppm(const std::string& path)const{FILE*f=fopen(path.c_str(),"wb");if(!f)throw std::runtime_error("cannot open "+path);fprintf(f,"P6\n%d %d\n255\n",W,H);for(uint16_t c:pixels){uint8_t rgb[3]={(uint8_t)((((c>>11)&31)*255+15)/31),(uint8_t)((((c>>5)&63)*255+31)/63),(uint8_t)(((c&31)*255+15)/31)};fwrite(rgb,1,3,f);}fclose(f);}
};
static Canvas* active=nullptr;
static uint16_t blend(uint16_t f,uint16_t b,unsigned a){if(a>=255)return f;unsigned q=255-a;return (uint16_t)((((((f>>11)&31)*a+((b>>11)&31)*q+127)/255)<<11)|(((((f>>5)&63)*a+((b>>5)&63)*q+127)/255)<<5)|((((f&31)*a+(b&31)*q+127)/255)));}
static void fontPixel(int x,int y,int c,int a){if(active&&a>0&&(unsigned)x<W&&(unsigned)y<H)active->pixelAt(x,y,blend((uint16_t)c,active->pixels[y*W+x],(unsigned)std::min(a,255)));}
static void clear(void*ctx,uint16_t c){((Canvas*)ctx)->clear(c);}
static void fill(void*ctx,int x,int y,int w,int h,uint16_t c){((Canvas*)ctx)->fill(x,y,w,h,c);}
static void rect(void*ctx,int x,int y,int w,int h,uint16_t c){((Canvas*)ctx)->rect(x,y,w,h,c);}
static void line(void*ctx,int x,int y,int w,uint16_t c){((Canvas*)ctx)->fill(x,y,w,1,c);}
static void drawText(void*ctx,const char*s,int x,int y,uint16_t fg,uint16_t bg,bool title){active=(Canvas*)ctx;const font_1b8p*face=title?&font_kouzuNx8:&font_kouzuNx7;font_load(face,1);font_setClip(0,W);font_drawfunc(fontPixel);font_text(s,(float)x,(float)y,fg,255);}
static int width(void*,const char*s,bool title){font_load(title?&font_kouzuNx8:&font_kouzuNx7,1);return font_width(s);}
}
int main(int argc,char**argv){std::string out=argc>1?argv[1]:"preview";std::filesystem::create_directories(out);preview::Canvas c;deviceUiKeyboard::Backend b{&c,preview::clear,preview::fill,preview::rect,preview::line,preview::drawText,preview::width};const char*names[]={"lowercase","uppercase","numbers","symbols"};deviceUiKeyboard::State states[]={{false,false,false,false,255,255,"Network name here","123456789012345"},{true,false,false,false,255,255,"Network name here","123456789012345"},{false,true,false,false,255,255,"Network name here","123456789012345"},{false,false,true,false,255,255,"Network name here","123456789012345"}};for(int i=0;i<4;++i){deviceUiKeyboard::render(b,states[i]);c.ppm(out+"/wifi_keyboard_"+names[i]+".ppm");}printf("Rendered four 128x128 Wi-Fi keyboard canvases to %s\n",out.c_str());}
