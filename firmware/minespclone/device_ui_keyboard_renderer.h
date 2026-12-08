#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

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
  bool lock = false;   // caps lock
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
  button(b,"SHOW",98,30,26,false,FIELD);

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
  button(b,(st.upper&&st.lock)?"CAP":"SFT",2,80,19,st.selectedRow==2&&st.selectedCol==0);
  for(unsigned i=0;i<strlen(rows[2])&&i<7;++i)
    key(b,rows[2][i],22+(int)i*12,80,st.selectedRow==2&&st.selectedCol==i+1);
  button(b,"DEL",106,80,19,st.selectedRow==1&&st.selectedCol==9);
  button(b,"BACK",72,98,28,st.selectedRow==3&&st.selectedCol==0,PURPLE);
  button(b,"SPACE",32,98,38,st.selectedRow==3&&st.selectedCol==1);
  button(b,"?123",2,98,28,st.selectedRow==3&&st.selectedCol==2);
  button(b,"DONE",102,98,24,st.selectedRow==3&&st.selectedCol==3,DONE);
  text(b,"Use arrows to move / select",4,117,WHITE,BG);
  b.drawHLine(b.context,0,126,128,GREY);
}
} // namespace deviceUiKeyboard
