#pragma once

// The firmware builds as one translation unit. Keep this order and set
// platform and streaming options in the entry point before including it.
#include "device_platform.h"
#include "engine.h"
#include "device_session.h"
#include "device_ui.h"
#include "device_app.h"
#ifndef MINESPCLONE_NO_SCHEDULER_HOOK
#include "device_scheduler_diagnostics.h"
#endif
