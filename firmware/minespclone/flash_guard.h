#pragma once
// V63be: one view of LittleFS free space, shared by saves, session logs and quit-time compaction.
// Thresholds (free bytes):
//   FLASH_LOG_RESERVE  (128 KB) - session logs stop writing below this, so logs can never eat the space saves need.
//   FLASH_SAVE_FLOOR   ( 48 KB) - gameplay saves stop below this ("flash full" mode). The rest is left for the quit
//                                  path, whose per-region compaction needs room for one new snapshot.
// Reading the usage walks LittleFS metadata, so it is cached and refreshed only after FLASH_PROBE_EVERY_BYTES of
// writes, after a failed write, at world start, or every FLASH_FULL_PROBE_MS while flash is full.
#include <stdint.h>

#ifndef MINESPCLONE_FLASH_LOG_RESERVE
#define MINESPCLONE_FLASH_LOG_RESERVE (128UL * 1024UL)
#endif
#ifndef MINESPCLONE_FLASH_SAVE_FLOOR
#define MINESPCLONE_FLASH_SAVE_FLOOR (48UL * 1024UL)
#endif
#ifndef MINESPCLONE_FLASH_PROBE_EVERY_BYTES
#define MINESPCLONE_FLASH_PROBE_EVERY_BYTES (16UL * 1024UL)
#endif
#ifndef MINESPCLONE_FLASH_FULL_PROBE_MS
#define MINESPCLONE_FLASH_FULL_PROBE_MS 10000UL
#endif
// Margin added to a compaction's new snapshot size before it is allowed to start: LittleFS rounds files up to
// 4 KB blocks and writes metadata copy-on-write.
#ifndef MINESPCLONE_COMPACT_MARGIN
#define MINESPCLONE_COMPACT_MARGIN (12UL * 1024UL)
#endif

namespace flashguard {
struct State {
  bool known;          // usage could be read (false on host builds without a probe)
  uint32_t total, used;
  uint32_t writtenSinceProbe;
  uint32_t lastProbeUs;   // duration of the last probe
};
static State state = {};
// Host tests install this; on ESP it is unused.
static bool (*testUsage)(uint32_t& total, uint32_t& used) = nullptr;

static bool readUsage(uint32_t& total, uint32_t& used) {
  total = 0; used = 0;
#if defined(ESP32)
  total = (uint32_t)LittleFS.totalBytes(); used = (uint32_t)LittleFS.usedBytes();
  return total != 0;
#elif defined(ESP8266)
  FSInfo fi;
  if (!LittleFS.info(fi)) return false;
  total = (uint32_t)fi.totalBytes; used = (uint32_t)fi.usedBytes;
  return total != 0;
#else
  return testUsage ? testUsage(total, used) : false;
#endif
}
// Re-read usage now. Returns whether it is known.
static bool probe() {
  const uint32_t t0 = platformMicros();
  uint32_t t = 0, u = 0;
  state.known = readUsage(t, u);
  if (state.known) { state.total = t; state.used = u > t ? t : u; }
  state.writtenSinceProbe = 0;
  state.lastProbeUs = platformMicros() - t0;
  return state.known;
}
// Free bytes from the cache; UINT32_MAX when unknown (host without probe: never limits anything).
static uint32_t freeBytes() {
  if (!state.known) return UINT32_MAX;
  const uint32_t est = state.used + state.writtenSinceProbe;
  return est >= state.total ? 0 : state.total - est;
}
// Account for bytes just written; re-probes after FLASH_PROBE_EVERY_BYTES so the estimate never drifts far.
static void noteWritten(uint32_t bytes) {
  state.writtenSinceProbe += bytes;
  if (state.writtenSinceProbe >= MINESPCLONE_FLASH_PROBE_EVERY_BYTES) probe();
}
static bool logsAllowed() { return freeBytes() >= MINESPCLONE_FLASH_LOG_RESERVE; }
static bool savesAllowed() { return freeBytes() >= MINESPCLONE_FLASH_SAVE_FLOOR; }
}  // namespace flashguard
