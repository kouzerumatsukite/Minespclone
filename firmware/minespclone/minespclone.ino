// ---- Streaming diagnostics switch (must stay ABOVE the #includes) -------------------------------
// Uncomment to print [STREAM] counters (failures, retries, evictions, heap/stack probes) once per second
// after the [FPS] line and on "set chunks status". Costs ~100 B RAM and a few Serial lines; leave it
// commented for normal builds. See docs/version_history/V63p_Streaming_Scale_And_Diagnostics.md
// #define MINESPCLONE_STREAM_STATS
#include "src/minespclone_app.h"

void setup() { appSetup(); }
void loop() { appLoop(); }
