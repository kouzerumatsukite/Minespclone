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

#include "engine_state.h"
#include "world.h"
#include "renderer.h"

#include "engine_config.h"
#include "physics.h"
