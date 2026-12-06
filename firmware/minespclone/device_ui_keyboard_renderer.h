#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>

#if defined(ARDUINO)
  #include <pgmspace.h>
#else
  #ifndef PROGMEM
    #define PROGMEM
  #endif
  #ifndef pgm_read_byte
    #define pgm_read_byte(p) (*(const uint8_t*)(p))
  #endif
#endif

// Shared Wi-Fi keyboard renderer. Geometry, labels and colors live here;
// firmware and host preview provide only primitive drawing callbacks.
namespace deviceUiKeyboard {
struct Backend {
  void* context;
  void (*clear)(void*, uint16_t);
  void (*fillRect)(void*, int, int, int, int, uint16_t);
  void (*drawRect)(void*, int, int, int, int, uint16_t);
  void (*drawHLine)(void*, int, int, int, uint16_t);
  void (*drawText)(void*, const char*, int, int, uint16_t, uint16_t, bool);
  int (*textWidth)(void*, const char*, bool);
};
struct State {
  bool upper;
  bool numbers;
  bool symbols;
  bool passwordVisible;
  uint8_t selectedRow;
  uint8_t selectedCol;
  const char* networkName;
  const char* password;
};

// Logical coordinates are retained for the existing action handler, while
// physical bounds drive directional navigation. All entries fit in flash.
enum KeyType : uint8_t { KEY_CHAR, KEY_SHIFT, KEY_MODE, KEY_DELETE, KEY_SHOW, KEY_SPACE, KEY_BACK, KEY_DONE };
struct KeyPosition { int8_t x, y; uint8_t w, h, type, row, col; };
static const KeyPosition KEY_MAP[] PROGMEM = {
  {4,48,11,14,KEY_CHAR,0,0},{16,48,11,14,KEY_CHAR,0,1},{28,48,11,14,KEY_CHAR,0,2},{40,48,11,14,KEY_CHAR,0,3},{52,48,11,14,KEY_CHAR,0,4},{64,48,11,14,KEY_CHAR,0,5},{76,48,11,14,KEY_CHAR,0,6},{88,48,11,14,KEY_CHAR,0,7},{100,48,11,14,KEY_CHAR,0,8},{112,48,11,14,KEY_CHAR,0,9},
  {10,64,11,14,KEY_CHAR,1,0},{22,64,11,14,KEY_CHAR,1,1},{34,64,11,14,KEY_CHAR,1,2},{46,64,11,14,KEY_CHAR,1,3},{58,64,11,14,KEY_CHAR,1,4},{70,64,11,14,KEY_CHAR,1,5},{82,64,11,14,KEY_CHAR,1,6},{94,64,11,14,KEY_CHAR,1,7},{106,64,11,14,KEY_CHAR,1,8},
  {2,80,19,14,KEY_SHIFT,2,0},{22,80,11,14,KEY_CHAR,2,1},{34,80,11,14,KEY_CHAR,2,2},{46,80,11,14,KEY_CHAR,2,3},{58,80,11,14,KEY_CHAR,2,4},{70,80,11,14,KEY_CHAR,2,5},{82,80,11,14,KEY_CHAR,2,6},{94,80,11,14,KEY_CHAR,2,7},{106,80,19,14,KEY_DELETE,2,8},
  {2,98,28,14,KEY_MODE,3,0},{32,98,38,14,KEY_SPACE,3,1},{72,98,28,14,KEY_BACK,3,2},{102,98,24,14,KEY_DONE,3,3},
  {98,30,26,14,KEY_SHOW,4,0}
};
static constexpr uint8_t KEY_COUNT = sizeof(KEY_MAP)/sizeof(KEY_MAP[0]);
static inline KeyPosition keyPosition(uint8_t i) {
  KeyPosition k;
  const uint8_t* src=(const uint8_t*)&KEY_MAP[i]; uint8_t* dst=(uint8_t*)&k;
  for(uint8_t n=0;n<sizeof(KeyPosition);++n) dst[n]=pgm_read_byte(src+n);
  return k;
}
static inline int selectedKeyIndex(uint8_t row,uint8_t col) {
  for(uint8_t i=0;i<KEY_COUNT;++i){KeyPosition k=keyPosition(i);if(k.row==row&&k.col==col)return i;}
  return -1;
}
static inline bool navigate(uint8_t& row,uint8_t& col,int dx,int dy) {
  const int current=selectedKeyIndex(row,col);
  if(current<0) return false;
  const KeyPosition from=keyPosition((uint8_t)current);
  const int fx=from.x+from.w/2, fy=from.y+from.h/2;
  int best=-1, bestDistance=0x7fffffff, bestForward=0x7fff;
  for(uint8_t i=0;i<KEY_COUNT;++i) {
    if(i==(uint8_t)current) continue;
    const KeyPosition k=keyPosition(i);
    const int cx=k.x+k.w/2, cy=k.y+k.h/2;
    const int vx=cx-fx, vy=cy-fy;
    const int forward=dx?vx*dx:vy*dy;
    if(forward<=0) continue;
    const int distance=vx*vx+vy*vy;
    if(distance<bestDistance || (distance==bestDistance && forward<bestForward)) {
      best=(int)i; bestDistance=distance; bestForward=forward;
    }
  }
  if(best<0) return false;
  const KeyPosition target=keyPosition((uint8_t)best);
  row=target.row; col=target.col;
  return true;
}

static constexpr uint16_t color(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
static constexpr uint16_t BG = color(10,15,28);
static constexpr uint16_t HEAD = color(20,35,60);
static constexpr uint16_t KEY = color(31,41,55);
static constexpr uint16_t SELECT = color(16,185,129);
static constexpr uint16_t WHITE = color(245,248,255);
static constexpr uint16_t CYAN = color(34,211,238);
static constexpr uint16_t GREY = color(75,85,99);
static constexpr uint16_t FIELD = color(18,27,43);
static constexpr uint16_t GREEN = color(132,204,22);
static constexpr uint16_t PURPLE = color(167,139,250);
static constexpr uint16_t DONE = color(22,101,52);

static inline void text(const Backend& b, const char* s, int x, int y,
                        uint16_t fg, uint16_t bg, bool title=false) {
  b.drawText(b.context, s, x, y, fg, bg, title);
}
static inline void button(const Backend& b, const char* label, int x, int y, int w,
                          bool selected=false, uint16_t normal=KEY) {
  const uint16_t bg = selected ? SELECT : normal;
  const uint16_t fg = selected ? BG : WHITE;
  b.fillRect(b.context,x,y,w,14,bg);
  b.drawRect(b.context,x,y,w,14,selected ? CYAN : GREY);
  const int tw=b.textWidth(b.context,label,false);
  text(b,label,x+(w-tw)/2,y+4,fg,bg);
}
static inline void key(const Backend& b, char ch, int x, int y, bool selected=false) {
  const uint16_t bg=selected?SELECT:KEY;
  b.fillRect(b.context,x,y,11,14,bg);
  b.drawRect(b.context,x,y,11,14,selected?CYAN:GREY);
  char s[2]={ch,0};
  const int tw=b.textWidth(b.context,s,false);
  text(b,s,x+(11-tw)/2,y+4,selected?BG:WHITE,bg);
}
static inline void render(const Backend& b, const State& st) {
  b.clear(b.context,BG);
  b.fillRect(b.context,0,0,128,16,HEAD);
  text(b,"ENTER PASSWORD",4,5,CYAN,HEAD,true);
  text(b,st.networkName&&*st.networkName?st.networkName:"Network name here",4,20,WHITE,BG);
  b.fillRect(b.context,3,29,122,16,FIELD);
  b.drawRect(b.context,3,29,122,16,GREY);
  char masked[20];
  const char* pass=st.password?st.password:"";
  size_t n=strlen(pass); if(n>19){pass+=n-19;n=19;}
  if(st.passwordVisible) text(b,pass,7,33,GREEN,FIELD);
  else { memset(masked,'*',n); masked[n]=0; text(b,masked,7,33,GREEN,FIELD); }
  button(b,"SHOW",98,30,26,st.selectedRow==4&&st.selectedCol==0,FIELD);

  static const char* alphalo[3]={"qwertyuiop","asdfghjkl","zxcvbnm"};
  static const char* alphahi[3]={"QWERTYUIOP","ASDFGHJKL","ZXCVBNM"};
  static const char* numbers[3]={"1234567890","@#$%&-+()","_!?.,;="};
  static const char* symbols[3]={"1234567890","[\\]^`{|}~","\"'*/:<>"};
  const char** rows=st.symbols?symbols:st.numbers?numbers:st.upper?alphahi:alphalo;
  for(unsigned row=0;row<2;++row){
    const int sx=row==1?10:4;
    for(unsigned col=0;col<strlen(rows[row]);++col)
      key(b,rows[row][col],sx+(int)col*12,48+(int)row*16,st.selectedRow==row&&st.selectedCol==col);
  }
  button(b,"SFT",2,80,19,st.selectedRow==2&&st.selectedCol==0);
  for(unsigned i=0;i<strlen(rows[2])&&i<7;++i)
    key(b,rows[2][i],22+(int)i*12,80,st.selectedRow==2&&st.selectedCol==i+1);
  button(b,"DEL",106,80,19,st.selectedRow==2&&st.selectedCol==8);
  button(b,"?123",2,98,28,st.selectedRow==3&&st.selectedCol==0);
  button(b,"SPACE",32,98,38,st.selectedRow==3&&st.selectedCol==1);
  button(b,"BACK",72,98,28,st.selectedRow==3&&st.selectedCol==2,PURPLE);
  button(b,"DONE",102,98,24,st.selectedRow==3&&st.selectedCol==3,DONE);
  text(b,"Use arrows to move / select",4,117,WHITE,BG);
  b.drawHLine(b.context,0,126,128,GREY);
}
} // namespace deviceUiKeyboard
