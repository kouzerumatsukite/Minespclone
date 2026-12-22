#include <Arduino.h>
#include <LittleFS.h>
extern "C" uint32_t nosdk_free_heap_bytes(void);
extern "C" void setup() {
  printf("[LFS] mount begin\n");
  if (!LittleFS.begin()) { printf("[LFS] FAIL mount\n"); return; }
  FSInfo info;
  if (!LittleFS.info(info)) { printf("[LFS] FAIL info\n"); return; }
  File f = LittleFS.open("/probe", "w");
  const uint8_t data[] = {0x12,0x34,0x56,0x78};
  if (!f || f.write(data, 4)!=4) { printf("[LFS] FAIL write\n"); return; }
  f.flush(); f.close();
  f=LittleFS.open("/probe","r");
  uint8_t got[4]={};
  if (!f || f.read(got,4)!=4 || memcmp(data,got,4)) { printf("[LFS] FAIL read\n"); return; }
  f.close();
  printf("[LFS] PASS total=%u used=%u heap=%u\n",(unsigned)info.totalBytes,(unsigned)info.usedBytes,(unsigned)nosdk_free_heap_bytes());
  nosdk_uart_flush();
}
extern "C" void loop() { nosdk_uart_pump(); }
