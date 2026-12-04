// V62e: LittleFS operation diagnostics + existing ESP8266 scheduler diagnostics. Include order is intentional.
#include "device_platform.h"
#include "engine.h"
#include "device_session.h"
#include "device_ui.h"
#include "device_app.h"
#include "device_scheduler_diagnostics.h"

void setup() { appSetup(); }
void loop() { appLoop(); }
