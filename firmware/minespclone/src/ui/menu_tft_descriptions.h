#pragma once

// Flash-resident static descriptions for the TFT menu.
#include "../net/net_names.h"   // V63ci: AP name, host name and address in the Wi-Fi descriptions
#include "menu_database.h"

#define MENU_TFT_DESC(symbol, text) static const char symbol[] PROGMEM = text
MENU_TFT_DESC(menu_desc_main_play, "\033[36mOpen a saved world\033[0m or set up a world. Choose slot and mode before entering.");
MENU_TFT_DESC(menu_desc_main_engine, "\033[0mTune the sub-chunk and region cache. Controls memory use and streaming capacity.");
MENU_TFT_DESC(menu_desc_main_render, "\033[36mAdjust render and ray\033[0m traversal settings. Balance image detail against render speed.");
MENU_TFT_DESC(menu_desc_main_display, "\033[36mChoose how the world is drawn:\033[0m output mode, interlacing and, on the OLED, brightness and invert.");
MENU_TFT_DESC(menu_desc_main_wifi, "\033[36mConfigure Wi-Fi\033[0m mode and reconnect. Network status remains pinned below.");
MENU_TFT_DESC(menu_desc_main_logs, "\033[36mConfigure log\033[0m recording, browse saved sessions, or view the live console. Manage stored log files.");
MENU_TFT_DESC(menu_desc_main_others, "\033[36mAbout Minespclone\033[0m, experimental features, and restarting the board.");
MENU_TFT_DESC(menu_desc_log_convert, "\033[36mCompress, recompress or uncompress saved logs,\033[0m with a progress screen. The log being recorded is never touched.");
MENU_TFT_DESC(menu_desc_log_compress_all, "\033[36mCompress every plain .txt log\033[0m into PX1 with the best window that fits the heap now. Each file is checked before the original is removed. Select on the progress screen stops.");
MENU_TFT_DESC(menu_desc_log_compress_pick, "\033[36mPick one saved log:\033[0m a .txt is compressed, a .px1 is recompressed with the best window that fits now.");
MENU_TFT_DESC(menu_desc_log_recompress_all, "\033[36mRecompress every .px1 log\033[0m with the best window and table that fit the heap now. A file is replaced only when it gets smaller.");
MENU_TFT_DESC(menu_desc_log_uncompress_all, "\033[36mTurn every .px1 log back into plain .txt.\033[0m Needs more flash; stops before the 128 KB log reserve.");
MENU_TFT_DESC(menu_desc_others_memory, "\033[36mLive heap monitor:\033[0m free heap, largest free block and the lowest free heap, as bars against the most free heap seen. Left/Right reset; Select returns.");
MENU_TFT_DESC(menu_desc_others_about, "\033[36mVersion, credits\033[0m and the story so far. Scroll with up/down; Select returns.");
MENU_TFT_DESC(menu_desc_others_experimental, "\033[36mFeatures being tried out:\033[0m the PX1 benchmark, USB keyboard, demo mode, OLED 2-bit mode (OLED boards), settings and factory resets.");
MENU_TFT_DESC(menu_desc_exp_demo_mode, "\033[36mDemo camera in gameplay.\033[0m \033[97mAuto\033[0m: walks on its own after 12 s without input. \033[97mAlways\033[0m: always walks. \033[97mOff\033[0m: never.");
MENU_TFT_DESC(menu_desc_exp_usb_host, "\033[36mUSB keyboard / mouse (ESP8266).\033[0m D+ to \033[97mD8\033[0m, D- to \033[97mD3\033[0m, 5 V and GND. Low-speed devices only. WASD, arrows, Space, Shift, E/Q, M, 1-3; mouse looks.");
// V63dz/V63ea: OLED Special Mode
MENU_TFT_DESC(menu_desc_exp_oled_special, "\033[36mOLED grey levels:\033[0m 1 to 4 bit planes shown in turn at their own contrast. The menu stays 1-bit. Tune in the demo; gameplay uses the applied settings.");
MENU_TFT_DESC(menu_desc_oled2_gameplay, "\033[36mDraw the game in grey levels\033[0m with the settings applied in the tuning demo (bit depth, transport, timing). Each extra plane uses 1 KB of heap while playing.");
MENU_TFT_DESC(menu_desc_oled2_probe, "\033[36mFor a logic analyzer\033[0m on D5 (SCK), D7 (MOSI/SDA), D6 (MISO/SCL): known SPI bursts every 1 ms at 1 MHz, dual and single mode. The panel goes blank meanwhile. Any key stops.");
MENU_TFT_DESC(menu_desc_oled2_settings, "\033[36mThe tuning rows as a plain menu\033[0m, without starting grey mode: the same list as the demo HUD. Left/Right change a row; Apply settings saves them for the demo and grey gameplay.");   // V63ia
MENU_TFT_DESC(menu_desc_oled2_set_row, "\033[36mGrey mode setting\033[0m (the same row as in the Tuning Demo HUD). Left/Right change it. Nothing is sent to the panel here; Apply settings saves it.");
MENU_TFT_DESC(menu_desc_oled2_set_apply, "\033[36mSave these settings\033[0m to /oled2.cfg: the Tuning Demo starts from them and grey gameplay uses them.");
MENU_TFT_DESC(menu_desc_oled2_set_back, "\033[36mBack to OLED Special Mode.\033[0m Changes not applied are dropped.");
MENU_TFT_DESC(menu_desc_oled2_demo, "\033[36mTest pictures with live tuning.\033[0m Up/down pick a setting, left/right change it, Select asks to apply: Yes saves, No drops the changes, Cancel goes back to the demo.");
MENU_TFT_DESC(menu_desc_exp_reset_settings, "\033[36mAll settings to defaults\033[0m, including the saved Wi-Fi network (reach it again at \033[93m" MINESPCLONE_AP_IP_TEXT "\033[0m). Worlds and logs stay. Asks first, then restarts.");
MENU_TFT_DESC(menu_desc_exp_reset_settings_logs, "\033[36mSettings to defaults and every session log deleted.\033[0m Saved worlds stay. Asks first, then restarts.");
MENU_TFT_DESC(menu_desc_exp_factory_reset, "\033[91mErase everything:\033[0m settings and the whole flash file system (worlds, logs, files), like a fresh flash. Asks first, then restarts.");
MENU_TFT_DESC(menu_desc_erase_cancel, "\033[36mKeep everything\033[0m and go back.");
MENU_TFT_DESC(menu_desc_erase_confirm, "\033[91mCannot be undone.\033[0m Erases what the title says, then restarts the board.");
MENU_TFT_DESC(menu_desc_others_reset, "\033[93mRestart the board now.\033[0m Frees all memory, for example after a world failed to start. Settings and saved worlds stay; the log is flushed first.");
MENU_TFT_DESC(menu_desc_play_slot, "\033[36mWorld session\033[0m is saved in each slot. Slots 1-3 and Tall 1-3 are independent.");
MENU_TFT_DESC(menu_desc_play_mode, "\033[36mLCD Only, LCD+Srv, or Server rendering. Controls gameplay rendering and sync.");
MENU_TFT_DESC(menu_desc_play_continue, "\033[36mLoad saved world session \033[0m using current Engine Settings.");
MENU_TFT_DESC(menu_desc_play_new, "\033[36mCreate new world.\033[0m The selected slot will be replaced on start.");
MENU_TFT_DESC(menu_desc_new_preset, "\033[36mChoose the preset\033[0m of terrain generation. Changes terrain shape and features.");
MENU_TFT_DESC(menu_desc_new_seed, "\033[36mDeterministic seed.\033[0m Same seed and version reproduce the same generated terrain.");
MENU_TFT_DESC(menu_desc_view_distance, "\033[36mView Distance.\033[0m Choose a profile to set steps, world window and loading. Custom unlocks individual settings.");
MENU_TFT_DESC(menu_desc_new_size, "\033[36mWorld window in chunks.\033[0m Edit in Custom. Larger windows use more pool memory. Applies on the next Continue or New World.");
MENU_TFT_DESC(menu_desc_new_ground, "\033[36mSet the base terrain height\033[0m in blocks. Affects land height and sky room.");
MENU_TFT_DESC(menu_desc_new_water, "\033[36mSet water surface height\033[0m in blocks. Keep below the base ground height.");
MENU_TFT_DESC(menu_desc_new_height, "\033[36mWorld Height\033[0m at creation. 32 is legacy; 64/128 are experimental with separate Tall slots. Continue uses saved height.");
static const char menu_name_world_height[] PROGMEM = "World Height";
MENU_TFT_DESC(menu_desc_new_start, "\033[36mGenerate and save the new world.\033[0m The selected save slot will be replaced.");
MENU_TFT_DESC(menu_desc_engine_pool, "\033[0mMaximum resident 8x8x8 sub-chunk slots. Auto uses full free heap; manual cap wins.");
MENU_TFT_DESC(menu_desc_engine_steps, "\033[36mChunk loads per game tick.\033[0m Higher fills the world faster but each tick takes longer. Default 4.");
MENU_TFT_DESC(menu_desc_engine_budget, "\033[36mTime limit for chunk loads per game tick.\033[0m After the first load no more start once it is used up: fewer hitches, slower world fill. Off = old behaviour. Default 15 ms.");
MENU_TFT_DESC(menu_desc_engine_retry, "\033[36mRetries of failed chunks per tick.\033[0m Taken from the load steps. 0 turns retries off. Default 2.");
MENU_TFT_DESC(menu_desc_engine_order, "\033[36mWhich chunks load first.\033[0m \033[97mView\033[0m: around you, then what the screen is waiting for, then ahead. \033[97mNearest\033[0m: the old nearest-first order, to compare.");   // V64d
// V64i: Engine Settings > Chunk Loading
MENU_TFT_DESC(menu_desc_engine_chunk_loading, "\033[36mHow chunks load and leave memory.\033[0m Load order, unknown chunks, and an On / Off switch for each newer loading part, to compare.");
MENU_TFT_DESC(menu_desc_cl_demand, "\033[36mRay demand.\033[0m View order prioritizes the first unloaded chunk a screen ray meets. Available in Custom.");
MENU_TFT_DESC(menu_desc_cl_predict, "\033[36mPredict empty.\033[0m Chunks above anything the world can place load as empty air without the generator. \033[97mOff\033[0m: every chunk is generated.");
MENU_TFT_DESC(menu_desc_cl_evict, "\033[36mView eviction.\033[0m With View order, a full pool prefers unseen chunks outside the view. Available in Custom.");
MENU_TFT_DESC(menu_desc_cl_presave, "\033[36mEdge pre-save.\033[0m Edits near the window edge are saved in the background before moving drops them, so a move saves less at once.");
MENU_TFT_DESC(menu_desc_cl_cooldown, "\033[36mPrefetch pause.\033[0m The view cone does not load back for 1-2 s what a full pool just dropped; the chunks around you and the screen's requests skip the wait.");
MENU_TFT_DESC(menu_desc_cl_swap, "\033[36mSwap guard.\033[0m A full pool keeps a chunk it loaded a moment ago, and the screen does not ask in the same step for one it just dropped. Only the chunks around you skip it.");
MENU_TFT_DESC(menu_desc_cl_near, "\033[36mNear ring.\033[0m With View order, the ground all around you loads before the far view cone and is dropped last, so turning shows no holes nearby. Its size follows the pool.");
MENU_TFT_DESC(menu_desc_cl_buried, "\033[36mSkip buried.\033[0m With View order, chunks under the ground of their column and the ones around it take no slot until a ray reaches them, and a full pool drops them first.");
MENU_TFT_DESC(menu_desc_engine_cache, "\033[0mSet cached region entries.\033[0m More entries reduce disk reads but use RAM.");
MENU_TFT_DESC(menu_desc_render_fov, "\033[36mChanges camera projection.\033[0m Wider view shows more surroundings.");
MENU_TFT_DESC(menu_desc_render_steps, "\033[36mRay traversal steps.\033[0m Higher values allow more work per ray. Edit in Custom.");
MENU_TFT_DESC(menu_desc_render_unknown, "\033[36mChunks not loaded yet.\033[0m \033[97mAir\033[0m: see through them to what lies behind. \033[97mFog\033[0m: they stop the view in the sky color, so the world never looks hollow.");   // V64b
MENU_TFT_DESC(menu_desc_render_fog, "\033[0mBlend distant land into the sky color. A visual depth cue; geometry stays the same.");
MENU_TFT_DESC(menu_desc_sky_time, "Choose Day or Night sky and cloud colors.");
MENU_TFT_DESC(menu_desc_render_clouds, "\033[0mSky clouds: Off (plain sky), Fast (flat layer), or Fancy (3D blocky clouds).");
MENU_TFT_DESC(menu_desc_render_tex_cache, "\033[36mRAM kept for recently used texture pixels.\033[0m Off reads flash for every textured pixel. More RAM, fewer flash reads (host hits: 320 B 92%, 640 B 98%, 960 B 99.5%, 1280 B 99.9%) but less heap for the world. Same picture.");
MENU_TFT_DESC(menu_desc_render_crosshair, "\033[0mShow the aim marker at screen center. Useful for targeting and mining blocks.");
MENU_TFT_DESC(menu_desc_display_output, "\033[36mHow pixels are coloured.\033[0m Includes Voxel Bounds/Edges (HDDA renderer). OLED adds dither styles and mono views.");
MENU_TFT_DESC(menu_desc_display_interlace, "\033[0mAlternate display lines between passes. Less work per pass; may show artifacts.");
MENU_TFT_DESC(menu_desc_display_brightness, "\033[0mOLED only: shift image brightness before dithering. Use a higher value for dark worlds.");
MENU_TFT_DESC(menu_desc_display_invert, "\033[0mOLED only: swap lit and dark pixels after dithering.");
MENU_TFT_DESC(menu_desc_render_renderer, "\033[0mChoose HDDA, Y-Sweep, Plane SoA/AoS or H-Sweep.");
MENU_TFT_DESC(menu_desc_wifi_mode, "\033[36mHow the ESP uses Wi-Fi.\033[0m Opens a list of modes; nothing changes until you pick a different one there.");
// V63cg: Wi-Fi Mode page
MENU_TFT_DESC(menu_desc_wifi_mode_apsta, "\033[36mAP (Access Point) + STA (Station).\033[0m Its own network \033[97m" MINESPCLONE_AP_SSID "\033[0m (\033[93m" MINESPCLONE_AP_IP_TEXT "\033[0m) and your Wi-Fi at once. Safest choice.");
MENU_TFT_DESC(menu_desc_wifi_mode_ap, "\033[36mAP (Access Point) only.\033[0m Just its own network \033[97m" MINESPCLONE_AP_SSID "\033[0m, \033[93m" MINESPCLONE_AP_IP_TEXT "\033[0m. Leaves your Wi-Fi: devices joined to it have no internet.");
MENU_TFT_DESC(menu_desc_wifi_mode_sta, "\033[36mSTA (Station) only.\033[0m Joins your Wi-Fi; its own network turns off. Use its Wi-Fi address or \033[93m" MINESPCLONE_LOCAL_NAME "\033[0m. AP comes back if it cannot connect.");
MENU_TFT_DESC(menu_desc_wifi_portal, "\033[36mPortal + DNS.\033[0m Phones joining \033[97m" MINESPCLONE_AP_SSID "\033[0m get a sign-in page with the links; \033[93mhttp://" MINESPCLONE_LOCAL_NAME "\033[0m works on both networks. Off frees some RAM.");
MENU_TFT_DESC(menu_desc_wifi_scan, "\033[36mFind nearby\033[0m wireless networks and select one. Enter its password with the TFT keyboard.");
MENU_TFT_DESC(menu_desc_wifi_reconnect, "\033[0mRetry the saved station\033[0m connection now. STA/AP status stays visible below.");
MENU_TFT_DESC(menu_desc_logs_show, "\033[36mOpen the live rolling console history.\033[36m Arrow keys scroll; Select returns here.");
MENU_TFT_DESC(menu_desc_logs_record, "\033[36mRecord logs to flash\033[0m as a session file. The time is how often it is written: longer is faster in game, Instant keeps every line on a crash.");
MENU_TFT_DESC(menu_desc_logs_enabled, "\033[36mMaster log switch.\033[0m OFF silences serial, flash, WebSocket and the console; error/fail/crash lines still show.");
MENU_TFT_DESC(menu_desc_logs_categories, "\033[36mChoose which kinds of lines\033[0m are logged. Error/fail/crash lines always show.");
MENU_TFT_DESC(menu_desc_logcat_chunk, "\033[0m[chunk] [region] [STREAM]: chunk generate/load and region files.");
MENU_TFT_DESC(menu_desc_logcat_slot, "\033[0m[slot]: chunk slot take/release.");
MENU_TFT_DESC(menu_desc_logcat_pool, "\033[0m[pool] [POOL]: evictions and pool summary.");
MENU_TFT_DESC(menu_desc_logcat_fps, "\033[0m[FPS] [STALL] [RENDER-SPLIT] [LOG-TIME]: frame rate and timing.");
MENU_TFT_DESC(menu_desc_logcat_oled, "\033[0m[OLED] [OLED-TIME]: display init and flush timing.");
MENU_TFT_DESC(menu_desc_logcat_debug, "\033[0m[TRACE] [STACK-PROBE] [MEM] [HEAP]: stage trace and memory probes.");
MENU_TFT_DESC(menu_desc_logcat_other, "\033[0mEverything else: UI, Wi-Fi, world/save, commands, untagged lines.");
MENU_TFT_DESC(menu_desc_logs_ws, "\033[36mSend live log lines to web clients\033[0m over the WebSocket. Turn off to save heap and Wi-Fi time. Remembered across reboots.");
MENU_TFT_DESC(menu_desc_logs_browse, "\033[36mBrowse saved session log\033[0m files on LittleFS. Newest sessions appear first.");
MENU_TFT_DESC(menu_desc_logs_wipe, "\033[36mDelete all saved session log\033[0m files. A confirmation is required before wiping.");
MENU_TFT_DESC(menu_desc_log_empty, "\033[36mNo recorded sessions\033[0m were found in /logs.");
MENU_TFT_DESC(menu_desc_log_entry, "\033[36mOpen this saved log in full-screen.\033[0m Arrow to scroll, select to return.");
MENU_TFT_DESC(menu_desc_wipe_cancel, "\033[36mKeep all recorded\033[0m session logs.");
MENU_TFT_DESC(menu_desc_logs_storage, "\033[36mLog size limit, flash usage\033[0m and wiping saved logs.");
MENU_TFT_DESC(menu_desc_log_limit, "\033[36mMost flash all session logs may use.\033[0m Steps go up to the flash size minus 128 KB. Oldest sessions are deleted to stay under it. Lowering it below what is stored asks first.");
MENU_TFT_DESC(menu_desc_log_px1_window, "\033[36mHow far back the log compressor looks.\033[0m 256 / 512 / 1024 / 2048 B, Auto, or Off (plain .txt logs, no compressor heap). Bigger: smaller logs, more heap while recording. A change starts a new session.");
MENU_TFT_DESC(menu_desc_px1_bench, "\033[36mTimes every log option on this board.\033[0m Plain text and each PX1 window and table on 32 KB of your newest logs: size, heap, encode and flash write time. Results in /logs/px1bench.txt.");
MENU_TFT_DESC(menu_desc_log_px1_table, "\033[36mMemory the compressor uses to find repeats.\033[0m Scan (no table, more CPU), 256 / 512 / 1024 B or Auto. Bigger: smaller logs, more heap while recording. A change starts a new session.");
MENU_TFT_DESC(menu_desc_log_usage, "\033[36mFlash used by saved session logs\033[0m now. Select to recount.");
MENU_TFT_DESC(menu_desc_flash_free, "\033[36mFree LittleFS space.\033[0m Logs stop below 128 KB free and gameplay saves below 48 KB, so the world can always be saved.");
MENU_TFT_DESC(menu_desc_trim_cancel, "\033[36mKeep all saved logs\033[0m and the previous limit.");
MENU_TFT_DESC(menu_desc_trim_confirm, "\033[36mDelete the oldest session logs\033[0m until the total fits the new limit.");
MENU_TFT_DESC(menu_desc_wipe_confirm, "\033[36mPermanently delete all\033[0m saved session logs. The recording setting will remain unchanged.");
MENU_TFT_DESC(menu_desc_sweep_packet, "\033[0mRays per Y-Sweep packet. Both Plane layouts always use 16.");
#undef MENU_TFT_DESC

// Menu names (flash). Items with a name also carry their action; see menu_pages.h for the page lists.
static const char menu_name_play_game[] PROGMEM = "Play Game";
static const char menu_name_engine_settings[] PROGMEM = "Engine Settings";
static const char menu_name_render_settings[] PROGMEM = "Render Settings";
static const char menu_name_display_settings[] PROGMEM = "Display Settings";
static const char menu_name_wi_fi_settings[] PROGMEM = "Wi-Fi Settings";
static const char menu_name_log_settings[] PROGMEM = "Log Settings";
static const char menu_name_output_mode[] PROGMEM = "Output Mode";
static const char menu_name_interlace[] PROGMEM = "Interlace";
static const char menu_name_brightness[] PROGMEM = "Brightness";
static const char menu_name_invert[] PROGMEM = "Invert";
static const char menu_name_back[] PROGMEM = "Back";
static const char menu_name_others[] PROGMEM = "Others";             // V63ct
static const char menu_name_about[] PROGMEM = "About";
static const char menu_name_memory[] PROGMEM = "Memory diagnostics";
static const char menu_name_compress_all[] PROGMEM = "Compress all";       // V63gf
static const char menu_name_convert_logs[] PROGMEM = "Convert logs";
static const char menu_name_compress_pick[] PROGMEM = "Compress selected";
static const char menu_name_recompress_all[] PROGMEM = "Recompress all";
static const char menu_name_uncompress_all[] PROGMEM = "Uncompress all";
static const char menu_name_experimental[] PROGMEM = "Experimental";
static const char menu_name_restart[] PROGMEM = "Restart";   // V63dr: was "Reset" (the resets are in Experimental)
static const char menu_name_px1_window[] PROGMEM = "PX1 window";          // V63dg
static const char menu_name_px1_table[] PROGMEM = "PX1 table";            // V63dh
static const char menu_name_px1_bench[] PROGMEM = "Benchmark PX1-K";      // V63dk
static const char menu_name_usb_host[] PROGMEM = "USB keyboard";          // V63gm
static const char menu_name_demo_mode[] PROGMEM = "Demo mode";            // V63gr
static const char menu_name_oled_special[] PROGMEM = "OLED Special Mode";  // V63dz
static const char menu_name_oled2_gameplay[] PROGMEM = "Grey Gameplay";
static const char menu_name_oled2_demo[] PROGMEM = "Tuning Demo";
static const char menu_name_oled2_probe[] PROGMEM = "SPI Probe";             // V63ee
static const char menu_name_oled2_settings[] PROGMEM = "Grey Settings";      // V63ia
static const char menu_name_oled2_set_row[] PROGMEM = "Setting";             // V63ia: the row's own label is shown
static const char menu_name_oled2_set_apply[] PROGMEM = "Apply settings";
static const char menu_name_reset_settings[] PROGMEM = "Reset settings";          // V63cu
static const char menu_name_reset_settings_logs[] PROGMEM = "Reset settings+logs";
static const char menu_name_factory_reset[] PROGMEM = "Factory reset";
static const char menu_name_erase[] PROGMEM = "Erase";
static const char menu_name_save_slot[] PROGMEM = "Save Slot";
static const char menu_name_run_mode[] PROGMEM = "Run Mode";
static const char menu_name_continue_world[] PROGMEM = "Continue World";
static const char menu_name_new_world[] PROGMEM = "New World";
static const char menu_name_preset[] PROGMEM = "Preset";
static const char menu_name_seed[] PROGMEM = "Seed";
static const char menu_name_view_distance[] PROGMEM = "View Distance";
static const char menu_name_horiz_size[] PROGMEM = "Horiz Size";
static const char menu_name_ground_hgt[] PROGMEM = "Ground Hgt";
static const char menu_name_water_level[] PROGMEM = "Water Level";
static const char menu_name_start_new_world[] PROGMEM = "Start New World";
static const char menu_name_slab_pool[] PROGMEM = "Slab Pool";
static const char menu_name_region_cache[] PROGMEM = "Region Cache";
static const char menu_name_chunk_steps[] PROGMEM = "Chunk Steps";
static const char menu_name_stream_budget[] PROGMEM = "Stream Budget";
static const char menu_name_retry_steps[] PROGMEM = "Retry Steps";
static const char menu_name_fov[] PROGMEM = "FOV";
static const char menu_name_ray_steps[] PROGMEM = "Ray Steps";
static const char menu_name_fog[] PROGMEM = "Fog";
static const char menu_name_sky_time[] PROGMEM = "Sky Time";
static const char menu_name_clouds[] PROGMEM = "Clouds";
static const char menu_name_unknown[] PROGMEM = "Unknown chunks";   // V64b
static const char menu_name_load_order[] PROGMEM = "Load Order";    // V64d
static const char menu_name_chunk_loading[] PROGMEM = "Chunk Loading";   // V64i
static const char menu_name_cl_demand[] PROGMEM = "Ray Demand";
static const char menu_name_cl_predict[] PROGMEM = "Predict Empty";
static const char menu_name_cl_evict[] PROGMEM = "View Evict";
static const char menu_name_cl_presave[] PROGMEM = "Edge Pre-save";
static const char menu_name_cl_cooldown[] PROGMEM = "Prefetch Pause";
static const char menu_name_cl_swap[] PROGMEM = "Swap Guard";
static const char menu_name_cl_near[] PROGMEM = "Near Ring";
static const char menu_name_cl_buried[] PROGMEM = "Skip Buried";
static const char menu_name_crosshair[] PROGMEM = "Crosshair";
static const char menu_name_tex_cache[] PROGMEM = "Texture Cache";
static const char menu_name_renderer[] PROGMEM = "Renderer";
static const char menu_name_packet_rays[] PROGMEM = "Y-Sweep Packet";
static const char menu_name_wi_fi_mode[] PROGMEM = "Wi-Fi Mode";
static const char menu_name_mode_apsta[] PROGMEM = "AP+STA";
static const char menu_name_mode_ap[] PROGMEM = "AP only";
static const char menu_name_mode_sta[] PROGMEM = "STA only";
static const char menu_name_portal[] PROGMEM = "Portal + DNS";
static const char menu_name_scan_wi_fi[] PROGMEM = "Scan Wi-Fi";
static const char menu_name_reconnect_wi_fi[] PROGMEM = "Reconnect Wi-Fi";
static const char menu_name_show_session_log[] PROGMEM = "Show Session Log";
static const char menu_name_record_logs[] PROGMEM = "Log to Flash";
static const char menu_name_logging[] PROGMEM = "Logging";
static const char menu_name_log_categories[] PROGMEM = "Log Categories";
static const char menu_name_logcat_chunk[] PROGMEM = "Chunk";
static const char menu_name_logcat_slot[] PROGMEM = "Slot";
static const char menu_name_logcat_pool[] PROGMEM = "Pool";
static const char menu_name_logcat_fps[] PROGMEM = "FPS / Timing";
static const char menu_name_logcat_oled[] PROGMEM = "OLED";
static const char menu_name_logcat_debug[] PROGMEM = "Debug Trace";
static const char menu_name_logcat_other[] PROGMEM = "Other";
static const char menu_name_log_to_websocket[] PROGMEM = "Log to WebSocket";
static const char menu_name_see_logs[] PROGMEM = "See Logs";
static const char menu_name_wipe_logs[] PROGMEM = "Wipe Logs";
static const char menu_name_session[] PROGMEM = "Session";
static const char menu_name_cancel[] PROGMEM = "Cancel";
static const char menu_name_wipe_all_logs[] PROGMEM = "Wipe All Logs";
static const char menu_name_log_storage[] PROGMEM = "Log Storage";
static const char menu_name_log_limit[] PROGMEM = "Log Limit";
static const char menu_name_log_usage[] PROGMEM = "Logs Use";
static const char menu_name_flash_free[] PROGMEM = "Flash Free";
static const char menu_name_keep_old_logs[] PROGMEM = "Keep Old Logs";
static const char menu_name_delete_oldest[] PROGMEM = "Delete Oldest";

static const MenuDescriptor menu_tft_descriptions[] PROGMEM = {
  { MENU_ITEM_MAIN_PLAY_GAME, menu_name_play_game, menu_desc_main_play, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_PLAY_GAME) },
  { MENU_ITEM_MAIN_ENGINE_SETTINGS, menu_name_engine_settings, menu_desc_main_engine, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_ENGINE_SETTINGS) },
  { MENU_ITEM_MAIN_RENDER_SETTINGS, menu_name_render_settings, menu_desc_main_render, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_RENDER_SETTINGS) },
  { MENU_ITEM_MAIN_DISPLAY_SETTINGS, menu_name_display_settings, menu_desc_main_display, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_DISPLAY_SETTINGS) },
  { MENU_ITEM_MAIN_WIFI_SETTINGS, menu_name_wi_fi_settings, menu_desc_main_wifi, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_WIFI_SETTINGS) },
  { MENU_ITEM_MAIN_LOG_SETTINGS, menu_name_log_settings, menu_desc_main_logs, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_LOG_SETTINGS) },
  { MENU_ITEM_PLAY_SAVE_SLOT, menu_name_save_slot, menu_desc_play_slot, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_PLAY_RUN_MODE, menu_name_run_mode, menu_desc_play_mode, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_PLAY_CONTINUE_WORLD, menu_name_continue_world, menu_desc_play_continue, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_PLAY_NEW_WORLD, menu_name_new_world, menu_desc_play_new, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_NEW_WORLD) },
  { MENU_ITEM_VIEW_DISTANCE, menu_name_view_distance, menu_desc_view_distance, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_NEW_WORLD_PRESET, menu_name_preset, menu_desc_new_preset, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_NEW_WORLD_SEED, menu_name_seed, menu_desc_new_seed, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_NEW_WORLD_HORIZ_SIZE, menu_name_horiz_size, menu_desc_new_size, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_NEW_WORLD_GROUND_HEIGHT, menu_name_ground_hgt, menu_desc_new_ground, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_NEW_WORLD_WATER_LEVEL, menu_name_water_level, menu_desc_new_water, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_NEW_WORLD_HEIGHT, menu_name_world_height, menu_desc_new_height, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_NEW_WORLD_START, menu_name_start_new_world, menu_desc_new_start, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_ENGINE_SLAB_POOL, menu_name_slab_pool, menu_desc_engine_pool, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_ENGINE_REGION_CACHE, menu_name_region_cache, menu_desc_engine_cache, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_ENGINE_CHUNK_STEPS, menu_name_chunk_steps, menu_desc_engine_steps, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_ENGINE_STREAM_BUDGET, menu_name_stream_budget, menu_desc_engine_budget, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_ENGINE_RETRY_STEPS, menu_name_retry_steps, menu_desc_engine_retry, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_ENGINE_LOAD_ORDER, menu_name_load_order, menu_desc_engine_order, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_ENGINE_CHUNK_LOADING, menu_name_chunk_loading, menu_desc_engine_chunk_loading, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_CHUNK_LOADING) },   // V64i
  { MENU_ITEM_CL_DEMAND, menu_name_cl_demand, menu_desc_cl_demand, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_CL_PREDICT, menu_name_cl_predict, menu_desc_cl_predict, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_CL_EVICT, menu_name_cl_evict, menu_desc_cl_evict, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_CL_PRESAVE, menu_name_cl_presave, menu_desc_cl_presave, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_CL_COOLDOWN, menu_name_cl_cooldown, menu_desc_cl_cooldown, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_CL_SWAP, menu_name_cl_swap, menu_desc_cl_swap, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_CL_NEAR, menu_name_cl_near, menu_desc_cl_near, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_CL_BURIED, menu_name_cl_buried, menu_desc_cl_buried, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_CL_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_ENGINE_SETTINGS) },
  { MENU_ITEM_RENDER_FOV, menu_name_fov, menu_desc_render_fov, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_RAY_STEPS, menu_name_ray_steps, menu_desc_render_steps, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_FOG, menu_name_fog, menu_desc_render_fog, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_CLOUDS, menu_name_clouds, menu_desc_render_clouds, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_UNKNOWN, menu_name_unknown, menu_desc_render_unknown, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_TEX_CACHE, menu_name_tex_cache, menu_desc_render_tex_cache, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_CROSSHAIR, menu_name_crosshair, menu_desc_render_crosshair, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_RENDERER, menu_name_renderer, menu_desc_render_renderer, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_PACKET_RAYS, menu_name_packet_rays, menu_desc_sweep_packet, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_DISPLAY_OUTPUT_MODE, menu_name_output_mode, menu_desc_display_output, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_DISPLAY_SKY_TIME, menu_name_sky_time, menu_desc_sky_time, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_DISPLAY_INTERLACE, menu_name_interlace, menu_desc_display_interlace, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_DISPLAY_BRIGHTNESS, menu_name_brightness, menu_desc_display_brightness, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_DISPLAY_INVERT, menu_name_invert, menu_desc_display_invert, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_DISPLAY_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_MAIN) },
  { MENU_ITEM_WIFI_MODE, menu_name_wi_fi_mode, menu_desc_wifi_mode, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_WIFI_MODE) },
  { MENU_ITEM_WIFI_SCAN, menu_name_scan_wi_fi, menu_desc_wifi_scan, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_WIFI_RECONNECT, menu_name_reconnect_wi_fi, menu_desc_wifi_reconnect, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_SHOW_SESSION, menu_name_show_session_log, menu_desc_logs_show, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_RECORD, menu_name_record_logs, menu_desc_logs_record, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_WS, menu_name_log_to_websocket, menu_desc_logs_ws, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_BROWSE, menu_name_see_logs, menu_desc_logs_browse, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_LOG_FILES) },
  { MENU_ITEM_LOG_CONVERT, menu_name_convert_logs, menu_desc_log_convert, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_LOG_CONVERT) },
  { MENU_ITEM_LOG_CONVERT_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_LOG_STORAGE) },
  { MENU_ITEM_LOG_COMPRESS_ALL, menu_name_compress_all, menu_desc_log_compress_all, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_COMPRESS_PICK, menu_name_compress_pick, menu_desc_log_compress_pick, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_RECOMPRESS_ALL, menu_name_recompress_all, menu_desc_log_recompress_all, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_UNCOMPRESS_ALL, menu_name_uncompress_all, menu_desc_log_uncompress_all, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_WIPE, menu_name_wipe_logs, menu_desc_logs_wipe, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_LOG_WIPE_CONFIRM) },
  { MENU_ITEM_LOG_FILE_ENTRY, menu_name_session, menu_desc_log_entry, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_WIPE_CANCEL, menu_name_cancel, menu_desc_wipe_cancel, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_LOG_STORAGE) },
  { MENU_ITEM_LOG_WIPE_CONFIRM, menu_name_wipe_all_logs, menu_desc_wipe_confirm, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_PLAY_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_MAIN) },
  { MENU_ITEM_NEW_WORLD_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_PLAY_GAME) },
  { MENU_ITEM_ENGINE_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_MAIN) },
  { MENU_ITEM_RENDER_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_MAIN) },
  { MENU_ITEM_WIFI_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_MAIN) },
  { MENU_ITEM_LOG_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_MAIN) },
  { MENU_ITEM_LOG_FILES_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_LOG_SETTINGS) },
  { MENU_ITEM_LOG_ENABLED, menu_name_logging, menu_desc_logs_enabled, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_CATEGORIES, menu_name_log_categories, menu_desc_logs_categories, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_LOG_CATEGORIES) },
  { MENU_ITEM_LOGCAT_CHUNK, menu_name_logcat_chunk, menu_desc_logcat_chunk, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOGCAT_SLOT, menu_name_logcat_slot, menu_desc_logcat_slot, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOGCAT_POOL, menu_name_logcat_pool, menu_desc_logcat_pool, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOGCAT_FPS, menu_name_logcat_fps, menu_desc_logcat_fps, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOGCAT_OLED, menu_name_logcat_oled, menu_desc_logcat_oled, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOGCAT_DEBUG, menu_name_logcat_debug, menu_desc_logcat_debug, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOGCAT_OTHER, menu_name_logcat_other, menu_desc_logcat_other, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOGCAT_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_LOG_SETTINGS) },
  { MENU_ITEM_LOG_STORAGE, menu_name_log_storage, menu_desc_logs_storage, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_LOG_STORAGE) },
  { MENU_ITEM_LOG_LIMIT, menu_name_log_limit, menu_desc_log_limit, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_USAGE, menu_name_log_usage, menu_desc_log_usage, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_FLASH_FREE, menu_name_flash_free, menu_desc_flash_free, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_STORAGE_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_LOG_SETTINGS) },
  { MENU_ITEM_LOG_TRIM_CANCEL, menu_name_keep_old_logs, menu_desc_trim_cancel, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_TRIM_CONFIRM, menu_name_delete_oldest, menu_desc_trim_confirm, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_WIFI_MODE_APSTA, menu_name_mode_apsta, menu_desc_wifi_mode_apsta, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_WIFI_MODE_AP, menu_name_mode_ap, menu_desc_wifi_mode_ap, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_WIFI_MODE_STA, menu_name_mode_sta, menu_desc_wifi_mode_sta, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_WIFI_PORTAL, menu_name_portal, menu_desc_wifi_portal, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_MAIN_OTHERS, menu_name_others, menu_desc_main_others, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_OTHERS) },
  { MENU_ITEM_OTHERS_ABOUT, menu_name_about, menu_desc_others_about, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_OTHERS_MEMORY, menu_name_memory, menu_desc_others_memory, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_OTHERS_EXPERIMENTAL, menu_name_experimental, menu_desc_others_experimental, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_EXPERIMENTAL) },
  { MENU_ITEM_OTHERS_RESET, menu_name_restart, menu_desc_others_reset, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_OTHERS_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_MAIN) },
  { MENU_ITEM_EXPERIMENTAL_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_OTHERS) },
  { MENU_ITEM_EXP_RESET_SETTINGS, menu_name_reset_settings, menu_desc_exp_reset_settings, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_EXP_RESET_SETTINGS_LOGS, menu_name_reset_settings_logs, menu_desc_exp_reset_settings_logs, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_EXP_FACTORY_RESET, menu_name_factory_reset, menu_desc_exp_factory_reset, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_ERASE_CANCEL, menu_name_cancel, menu_desc_erase_cancel, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_ERASE_CONFIRM, menu_name_erase, menu_desc_erase_confirm, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_PX1_WINDOW, menu_name_px1_window, menu_desc_log_px1_window, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_PX1_TABLE, menu_name_px1_table, menu_desc_log_px1_table, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_EXP_PX1_BENCH, menu_name_px1_bench, menu_desc_px1_bench, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_EXP_USB_HOST, menu_name_usb_host, menu_desc_exp_usb_host, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_EXP_DEMO_MODE, menu_name_demo_mode, menu_desc_exp_demo_mode, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_EXP_OLED_SPECIAL, menu_name_oled_special, menu_desc_exp_oled_special, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_OLED_SPECIAL) },
  { MENU_ITEM_OLED2_GAMEPLAY, menu_name_oled2_gameplay, menu_desc_oled2_gameplay, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_OLED2_DEMO, menu_name_oled2_demo, menu_desc_oled2_demo, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_OLED2_BACK, menu_name_back, nullptr, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_EXPERIMENTAL) },
  { MENU_ITEM_OLED2_PROBE, menu_name_oled2_probe, menu_desc_oled2_probe, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_OLED2_SETTINGS, menu_name_oled2_settings, menu_desc_oled2_settings, MENU_ACTION_ENTER_MENU, MENU_PAGE_PARAM(MENU_PAGE_OLED2_SETTINGS) },   // V63ia
  { MENU_ITEM_OLED2_SET_ROW, menu_name_oled2_set_row, menu_desc_oled2_set_row, MENU_ACTION_ADJUST, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_OLED2_SET_APPLY, menu_name_oled2_set_apply, menu_desc_oled2_set_apply, MENU_ACTION_EXECUTE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_OLED2_SET_BACK, menu_name_back, menu_desc_oled2_set_back, MENU_ACTION_BACK, MENU_PAGE_PARAM(MENU_PAGE_OLED_SPECIAL) }
};

static const char* menuTftDescriptionForId(MenuItemId id) {
  for (unsigned i = 0; i < sizeof(menu_tft_descriptions) / sizeof(menu_tft_descriptions[0]); ++i) {
    MenuDescriptor entry = {};
    menuDatabaseRead(&menu_tft_descriptions[i], entry);
    if (entry.id == id) return entry.description;
  }
  return nullptr;
}

// Whole descriptor for an item id; false when the id has none.
static bool menuDescriptorForId(MenuItemId id, MenuDescriptor& out) {
  for (unsigned i = 0; i < sizeof(menu_tft_descriptions) / sizeof(menu_tft_descriptions[0]); ++i) {
    menuDatabaseRead(&menu_tft_descriptions[i], out);
    if (out.id == id) return true;
  }
  return false;
}
// Copies a descriptor name out of flash into a RAM buffer; returns buf, or nullptr when the item has no name.
static const char* menuNameForId(MenuItemId id, char* buf, size_t cap) {
  MenuDescriptor d = {};
  if (!cap || !menuDescriptorForId(id, d) || !d.name) return nullptr;
  size_t n = 0;
  for (; n + 1 < cap; ++n) { const char c = menuDatabaseReadChar(d.name, n); if (!c) break; buf[n] = c; }
  buf[n] = '\0';
  return buf;
}
