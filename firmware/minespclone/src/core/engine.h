#pragma once
// Single-translation-unit engine. Include after the platform adapter.
// See README for the adapter contract.
#include <stdint.h>
#include <stddef.h>
#include "types.h"
#include "noise.h"
#include "codec.h"
#ifndef ENGINE_FREESTANDING
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <new>
#endif

#include "float_bits.h"
#include "iram_tiers.h"   // IRAM_TIER2 / IRAM_TIER3 (needs IRAM_ATTR from the platform header)
#include "engine_state.h"
#include "../world/world.h"
#include "../render/renderer.h"

#include "engine_config.h"
#include "../world/physics.h"
