#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "keyboard_layout.h"

// TFT Wi-Fi keyboard renderer. Key positions, kinds and characters come from keyboard_layout.h (V63bw); this file
// only has the ST7735 look (colours, field, title). Firmware and host preview provide primitive drawing callbacks.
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
  uint8_t selected;    // index into kb::KEYS
  const char* networkName;
  const char* password;
  bool lock = false;   // caps lock
  uint8_t cursor = 0xFF;   // V63bx: caret position in the password (0xFF or past the end = after the last character)
  bool caretOn = true;     // V63by: blink phase
  bool clearArmed = false; // V63cb: CLR pressed once, shows "OK?"
};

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
static constexpr uint16_t DANGER = color(185,28,28);   // V63cb: armed CLR

static inline void text(const Backend& b, const char* s, int x, int y,
                        uint16_t fg, uint16_t bg, bool title=false) {
  b.drawText(b.context, s, x, y, fg, bg, title);
}
// Password field: the visible part of the (masked) password, scrolled so the cursor stays visible, ending before the
// SHOW key. Characters never move for the caret: it sits in the 1 px gap before the character at the cursor.
// Returns the text to draw; *caretX (if given) gets the caret column.
static inline const char* passwordText(const Backend& b, const State& st, int* caretX) {
  static char vis[40];
  char shown[40];
  const char* pass=st.password?st.password:"";
  const size_t plen=strlen(pass)<sizeof(shown)-1?strlen(pass):sizeof(shown)-1;
  if(st.passwordVisible) memcpy(shown,pass,plen); else memset(shown,'*',plen);
  shown[plen]=0;
  const int showIdx=kb::find(kb::SHOW);
  const int avail=(showIdx>=0?kb::keyAt((uint8_t)showIdx).x:125)-4-7-2;
  auto width=[&](const char* t,int cnt){ char tmp[40]; const int m=cnt<39?cnt:39; memcpy(tmp,t,m); tmp[m]=0; return b.textWidth(b.context,tmp,false); };
  const int cur=st.cursor>(int)plen?(int)plen:st.cursor;
  const int start=kb::windowStart(shown,cur,avail,width);
  int end=start; while(shown[end] && width(shown+start,end+1-start)<=avail) ++end;
  memcpy(vis,shown+start,end-start); vis[end-start]=0;
  if(caretX) *caretX=7+width(shown+start,cur-start)-1;
  return vis;
}
// The caret alone (white, or erased with the field colour): the blink redraws only this column.
static inline void drawCaret(const Backend& b, const State& st, bool on) {
  int x; passwordText(b,st,&x);
  b.fillRect(b.context,x,32,1,9,on?WHITE:FIELD);
}

static inline void render(const Backend& b, const State& st) {
  b.clear(b.context,BG);
  b.fillRect(b.context,0,0,128,16,HEAD);
  text(b,"ENTER PASSWORD",4,5,CYAN,HEAD,true);
  text(b,st.networkName&&*st.networkName?st.networkName:"Network name here",4,20,WHITE,BG);
  b.fillRect(b.context,3,29,122,16,FIELD);
  b.drawRect(b.context,3,29,122,16,GREY);
  text(b,passwordText(b,st,nullptr),7,33,GREEN,FIELD);
  drawCaret(b,st,st.caretOn);

  const uint8_t pg=kb::page(st.numbers,st.symbols);
  for(uint8_t i=0;i<kb::KEY_COUNT;++i){
    const kb::Key k=kb::keyAt(i);
    if(!kb::present(k,pg)) continue;
    const int x=k.x, y=kb::TFT_LINES.y[k.line], w=k.w, h=kb::TFT_LINES.h[k.line];
    const bool sel=i==st.selected;
    const bool armed=k.kind==kb::CLR&&st.clearArmed;
    const uint16_t normal=k.kind==kb::BACK?PURPLE:k.kind==kb::DONE?DONE:k.kind==kb::SHOW?FIELD:KEY;
    const uint16_t bg=armed?DANGER:sel?SELECT:normal, fg=(sel&&!armed)?BG:WHITE;
    b.fillRect(b.context,x,y,w,h,bg);
    b.drawRect(b.context,x,y,w,h,sel?CYAN:GREY);
    if(kb::hasIcon(k.kind)){   // backspace, <- and ->
      kb::drawIcon([&](int sx,int sy,int sw,bool){ b.fillRect(b.context,sx,sy,sw,1,fg); },k.kind,x+w/2,y+(h-7)/2);
      continue;
    }
    if(k.kind==kb::SHIFT){   // same icon as the OLED: ABC = capitals, 123 = symbol layer; bar = locked
      const bool active=pg==kb::PAGE_ABC?st.upper:pg==kb::PAGE_SYM;
      const bool locked=active&&st.lock;
      kb::shiftIcon([&](int sx,int sy,int sw,bool on){ b.fillRect(b.context,sx,sy,sw,1,on?fg:bg); },
                    x+w/2,y+3,active,locked);
      continue;
    }
    char one[2]={0,0};
    const char* label=one;
    switch(k.kind){
      case kb::CHAR: one[0]=kb::charOf(k,pg,st.upper); break;
      case kb::FDEL: label="del"; break;
      case kb::CLR: label=armed?"OK?":"CLR"; break;
      case kb::MODE: label=pg==kb::PAGE_ABC?"?123":"abc"; break;
      case kb::SPACE: label="SPACE"; break;
      case kb::BACK: label="BACK"; break;
      case kb::DONE: label="DONE"; break;
      case kb::SHOW: label=st.passwordVisible?"HIDE":"SHOW"; break;
    }
    const int tw=b.textWidth(b.context,label,false);
    text(b,label,x+(w-tw)/2,y+3,fg,bg);   // V63bz: 1 px higher (icons keep their place)
  }
  text(b,"Use arrows to move / select",4,117,WHITE,BG);
  b.drawHLine(b.context,0,126,128,GREY);
}
} // namespace deviceUiKeyboard
