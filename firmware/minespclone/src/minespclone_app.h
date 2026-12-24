#pragma once

// The firmware builds as one translation unit. Keep this order and set
// platform and streaming options in the entry point before including it.
#include "app/device_platform.h"
#include "core/engine.h"
#include "app/device_session.h"
#include "ui/device_ui.h"
#include "app/device_app.h"
#ifndef MINESPCLONE_NO_SCHEDULER_HOOK
#include "app/device_scheduler_diagnostics.h"
#endif
