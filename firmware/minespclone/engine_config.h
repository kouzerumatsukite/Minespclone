#pragma once
#include "view_distance.h"
// Block naming and default engine configuration.
static const char* getBlockName(uint8_t id) {
  switch (id) {
    case BLOCK_BEDROCK:     return "BEDROCK";
    case BLOCK_STONE:       return "STONE";
    case BLOCK_DIRT:        return "DIRT";
    case BLOCK_GRASS:       return "GRASS";
    case BLOCK_SAND:        return "SAND";
    case BLOCK_WATER:       return "WATER";
    case BLOCK_WOOD:        return "WOOD";
    case BLOCK_LEAVES:      return "LEAVES";
    case BLOCK_COBBLESTONE: return "COBBLE";
    case BLOCK_PLANKS:      return "PLANKS";
    case BLOCK_CLOUD:       return "CLOUD";
    case BLOCK_SNOW: return "SNOW";
    case BLOCK_ICE: return "ICE";
    case BLOCK_GLASS: return "GLASS";
    case BLOCK_CACTUS: return "CACTUS";
    default:                return "SKY";
  }
}

static void setDefaultConfig() {
  worldSeed=0;generatorVersion=CURRENT_GENERATOR;
  cfg.magic          = CFG_MAGIC;
#if defined(ESP8266) || defined(ESP32)
  cfg.max_pool_slots = 0;
#else
  cfg.max_pool_slots = 40; // keep reference lab stable
#endif
  cfg.play_mode      = 0;
  cfg.world_slot     = 0;
  cfg.cols_xz = 5;
  applyWorldPreset(4);
#if defined(ESP32)
  cfg.cols_xz = 12; // larger default for new configurations
#endif
  cfg.fov_pct        = 72;
  cfg.max_ray_steps  = 44;
  cfg.fog_enabled    = true;
  cfg.show_crosshair = true;
  cfg.interlaced_lcd = true;
  cfg.wifi_mode      = 0;
  strncpy(cfg.sta_ssid, "", sizeof(cfg.sta_ssid) - 1);
  strncpy(cfg.sta_pass, "", sizeof(cfg.sta_pass) - 1);
}

