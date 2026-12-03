// V61y: Arduino entry point. Include order is intentional.
#include "device_platform.h"
#include "engine.h"
#include "device_session.h"
#include "device_ui.h"
#include "device_diagnostics.h"
#include "device_app.h"

void setup() { appSetup(); }
void loop() { appLoop(); }
