// Host unit test for upstream LittleFS v2.9.3 over nosdk8266 bare-metal SPI flash.
// Build & run:
//   gcc -O2 -DLFS_NO_DEBUG -DLFS_NO_WARN -DLFS_NO_ERROR -c platforms/nosdk8266/littlefs/lfs.c -o /tmp/lfs.o
//   gcc -O2 -DLFS_NO_DEBUG -DLFS_NO_WARN -DLFS_NO_ERROR -c platforms/nosdk8266/littlefs/lfs_util.c -o /tmp/lfs_util.o
//   g++ -std=gnu++17 -O2 -Wall -Iplatforms/nosdk8266/shim platforms/nosdk8266/test_flash_fs.cpp /tmp/lfs.o /tmp/lfs_util.o -o /tmp/test_flash_fs && /tmp/test_flash_fs

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

// Simulated 4 MiB SPI NOR flash (0xFF erased, writes can only clear 1->0 bits,
// 4-byte alignment enforced just like ESP8266 mask ROM SPIRead/SPIWrite).
static constexpr uint32_t SIM_FLASH_SIZE = 4u * 1024u * 1024u;
static std::vector<uint8_t> g_flash(SIM_FLASH_SIZE, 0xFF);
static uint32_t g_reads = 0, g_writes = 0, g_erases = 0;

extern "C" {
void nosdk_uart_putc(char c) { (void)c; }
void nosdk_uart_pump(void) {}
void nosdk_uart_flush(void) {}
int nosdk_uart_getc(void) { return -1; }
int nosdk_uart_available(void) { return 0; }
void nosdk_uart_write_str(const char* s) { (void)s; }
uint32_t nosdk_millis(void) { return 0; }
uint32_t nosdk_micros(void) { return 0; }
void nosdk_delay_ms(uint32_t ms) { (void)ms; }
void nosdk_delay_us(uint32_t us) { (void)us; }
uint32_t nosdk_get_ccount(void) { return 0; }
uint32_t nosdk_get_cpu_mhz(void) { return 160; }
uint32_t nosdk_free_heap(void) { return 64000; }
void nosdk_wdt_feed(void) {}
void nosdk_reboot(void) {}
int nosdk_rtc_read(uint32_t, void*, uint32_t) { return 0; }
int nosdk_rtc_write(uint32_t, const void*, uint32_t) { return 0; }

int nosdk_flash_read(uint32_t addr, void* dst, uint32_t len) {
  assert((addr & 3u) == 0 && (len & 3u) == 0);
  assert(addr + len <= SIM_FLASH_SIZE);
  memcpy(dst, &g_flash[addr], len);
  ++g_reads;
  return 0;
}

int nosdk_flash_write(uint32_t addr, const void* src, uint32_t len) {
  assert((addr & 3u) == 0 && (len & 3u) == 0);
  assert(addr + len <= SIM_FLASH_SIZE);
  const uint8_t* s = (const uint8_t*)src;
  for (uint32_t i = 0; i < len; ++i) {
    // NOR flash: cannot flip 0 -> 1 without erasing the sector first.
    assert((g_flash[addr + i] & s[i]) == s[i]);
    g_flash[addr + i] &= s[i];
  }
  ++g_writes;
  return 0;
}

int nosdk_flash_erase_sector(uint32_t sector) {
  assert(sector >= 512u && sector < 512u + 504u);
  memset(&g_flash[sector * 4096u], 0xFF, 4096u);
  ++g_erases;
  return 0;
}
} // extern "C"

#include <LittleFS.h>

int main() {
  // 1. Auto-format on blank 0xFF flash
  assert(LittleFS.begin());
  FSInfo info;
  assert(LittleFS.info(info));
  assert(info.totalBytes == 504u * 4096u);

  // 2. Multi-sector write/read (> 10 KiB in 73-byte chunks)
  std::vector<uint8_t> payload(10500);
  for (size_t i = 0; i < payload.size(); ++i) payload[i] = (uint8_t)((i * 37u + 13u) & 0xFFu);
  {
    File f = LittleFS.open("/w0/r_0_0.r55", "w");
    assert(f);
    for (size_t off = 0; off < payload.size(); off += 73) {
      size_t n = (off + 73 <= payload.size()) ? 73 : (payload.size() - off);
      assert(f.write(&payload[off], n) == n);
    }
    f.close();
  }
  assert(LittleFS.exists("/w0/r_0_0.r55"));

  {
    File f = LittleFS.open("/w0/r_0_0.r55", "r");
    assert(f && f.size() == payload.size());
    std::vector<uint8_t> got(payload.size());
    assert(f.read(got.data(), got.size()) == got.size());
    assert(got == payload);
    assert(f.seek(4090, SeekSet));
    uint8_t slice[16];
    assert(f.read(slice, 16) == 16);
    assert(memcmp(slice, &payload[4090], 16) == 0);
  }

  // 3. Append + r+ overwrite + truncate across sector boundary
  {
    File f = LittleFS.open("/w0/log.txt", "a");
    assert(f);
    assert(f.print("hello ") == 6);
    assert(f.print("littlefs") == 8);
    f.close();
  }
  {
    File f = LittleFS.open("/w0/log.txt", "r+");
    assert(f && f.size() == 14);
    assert(f.seek(6, SeekSet));
    assert(f.write((const uint8_t*)"LITTLEFS", 8) == 8);
    assert(f.truncate(10));
    f.close();
  }
  {
    File f = LittleFS.open("/w0/log.txt", "r");
    char buf[16] = {};
    assert(f.size() == 10);
    assert(f.read((uint8_t*)buf, 10) == 10);
    assert(strcmp(buf, "hello LITT") == 0);
  }

  // 4. Atomic rename + openDir
  assert(LittleFS.rename("/w0/log.txt", "/w0/log_renamed.txt"));
  assert(!LittleFS.exists("/w0/log.txt"));
  assert(LittleFS.exists("/w0/log_renamed.txt"));

  int seen = 0;
  {
    Dir d = LittleFS.openDir("/w0");
    while (d.next()) {
      if (d.isFile()) ++seen;
    }
  }
  assert(seen == 2);

  // 5. Unlimited files test: create 80 files (> old 64-file cap!)
  for (int i = 0; i < 80; ++i) {
    char path[48];
    snprintf(path, sizeof(path), "/many/f_%03d.bin", i);
    File f = LittleFS.open(path, "w");
    assert(f);
    uint8_t b = (uint8_t)i;
    assert(f.write(&b, 1) == 1);
    f.close();
  }
  for (int i = 0; i < 80; ++i) {
    char path[48];
    snprintf(path, sizeof(path), "/many/f_%03d.bin", i);
    File f = LittleFS.open(path, "r");
    assert(f && f.size() == 1 && f.read() == i);
  }

  // 6. Reboot remount persistence
  LittleFS.end();
  assert(LittleFS.begin());
  {
    File f = LittleFS.open("/w0/r_0_0.r55", "r");
    assert(f && f.size() == payload.size());
    std::vector<uint8_t> got(payload.size());
    assert(f.read(got.data(), got.size()) == got.size());
    assert(got == payload);
  }
  assert(LittleFS.exists("/many/f_079.bin"));

  printf("Upstream LittleFS v2.9.3 host tests PASSED (reads=%u, writes=%u, erases=%u, 80+ files OK)\n",
         g_reads, g_writes, g_erases);
  return 0;
}
