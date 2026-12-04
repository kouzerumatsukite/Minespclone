#pragma once

// ESP8266 Arduino Core 3.1.2 provides loop_end() as a weak alias to
// __loop_end(). This sketch-level strong override adds RTC breadcrumbs while
// preserving the core's normal scheduler callback order.
#if defined(ESP8266)
#include <Schedule.h>
#include "device_diagnostics.h"

extern "C" void loop_end(void) {
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_APP_LOOP_RETURNED);
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_STACK_PROBE_LOOP_END);

  const uint32_t priorFreeBytes = ESP.getFreeContStack();
  ESP.resetFreeContStack();
  const uint32_t baselineFreeBytes = ESP.getFreeContStack();

  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_END_SCHEDULED);
  run_scheduled_functions();
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_END_SCHEDULED_DONE);

  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_END_RECURRENT);
  run_scheduled_recurrent_functions();
  const uint32_t afterFreeBytes = ESP.getFreeContStack();
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_END_DONE);
  MinespcloneDiag::recordContStackProbe(MinespcloneDiag::STAGE_STACK_PROBE_LOOP_END,
                                         priorFreeBytes, baselineFreeBytes, afterFreeBytes);
}
#endif
