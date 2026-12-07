# V63q - /files read-only LittleFS browser (Stage 1)

Independent of V63p's streaming changes; touches only `server.h` (3 lines) and adds `device_files.h`.
Renderer and engine untouched. Stage 1 never writes, renames or deletes anything on the device.

## What it does
Open `http://<esp>/files` (same admin login as /admin; a "Files" link was added to the /admin header).
* Browse folders, storage bar (used/total LittleFS), free heap.
* Properties: size, first 16 bytes, and for `.r55` files a record-by-record integrity report
  (checksum OK / MISMATCH / torn tail, for both indexed snapshots and `_dirty` overlays); `meta.bin` is decoded
  (columns, base ground, water, origin, player position, preset, seed, generator).
* Hex viewer: 256 B pages, offset jump (decimal or 0x hex), prev/next.
* Download any file.
* Selecting a folder and one of its children (or the same file twice) exports each file once.
* The folder view is capped at exactly 600 displayed entries (and says so); exports are never capped: they collect every file, or fail with an error (more than 4000 entries in one folder, or a stalled listing) instead of silently producing an incomplete ZIP/JSON.
* Export ZIP of the selection, or of the current folder recursively (built in the browser, store method,
  no external libraries, works offline on the ESP's own AP).
* Export map JSON: from a world folder `/wN`, builds the `{version:1, files:{...}}` bundle that
  `web/map.js` already imports, remapping `/wN/` to `/w0/` and keeping only `meta.bin` and `r_X_Z[_dirty|bak|temp].r55`.

## Safety limits (device side)
* Admin auth on every route; every handler returns 503 when free heap < 9000 B (so browsing cannot starve
  the engine; if you see 503 while a world runs, stop the world in /admin).
* Listings are paged at 32 entries per response; reads are at most 1024 B per request; no whole-file buffers.
* Paths: `/` + letters, digits, `. _ - space`, max 63 chars, no `..`, no `//`.
* A banner is shown while a world is running: reads may catch a file mid-write.

## Tests (all host-side; no ESP toolchain was available)
* `tests/files/handlers_test.cpp`: compiles `device_files.h` against small mocks of Arduino/ESPAsyncWebServer in both
  the ESP8266 (`Dir`) and ESP32 (`File.openNextFile`) paths, `-Wall -Wextra` clean, and runs the real handlers over a
  real directory: listing, 32-entry pagination, path rejection (8 hostile paths), 401, 503 low-heap gate, stat,
  range reads that reassemble a file byte-exact, download. Build: `g++ -std=c++17 [-DESP32] tests/files/handlers_test.cpp`,
  run with a scratch copy of a saves tree as argument (it creates `/big` inside it).
* `tests/files/page_test.js` (Node 22+): extracts the page script from the header and checks the R55 inspector
  on real region files (clean files clean; a flipped byte reports CHECKSUM MISMATCH; a truncated tail reports torn),
  checks export completeness against a fake firmware list API (700 files across 22 pages all collected; display cap verified at every boundary count 0..1000 incl. 600/601/607/608/609/640; display cap flagged; >4000 entries and stalled listings throw),
  builds a ZIP and writes it for `python3 -m zipfile -t`, and, with the project's `web/` folder, feeds the exported
  map JSON to the real `SceneCodec.fromLegacy` importer (accepted, 25 stored subchunks for the 25 saved columns).

## Fixtures
`tests/files/fixtures/w0` holds real files from the native build: `meta.bin`, four genuinely compacted indexed snapshots
(`regionstore::compact`), and a dirty overlay. `page_test.js` uses it by default (corruption and torn-tail detection
now verified on indexed snapshots too, and the mixed snapshot+overlay bundle is accepted by the real map importer:
41 stored subchunks).

## Not verified
* Not compiled against the real ESPAsyncWebServer / Arduino core. Points to watch on first build:
  `File::isDirectory()` and `Dir::isDirectory()` availability in your ESP8266 core version, and
  `beginResponse(FS&, path, type, download)`.
* Not run on hardware: real heap use of `AsyncResponseStream`, behavior with several simultaneous connections,
  and how LittleFS directory iteration behaves while the engine is saving.
* Hex view and properties of very large files: properties refuses `.r55` over 96 KB.

## Planned stages
2. Writes, only while no world is running: mkdir, rename, move, copy (streamed, small buffer), delete (with confirm),
   upload (chunked, to a temp name then rename), disk-space precheck.
3. Format LittleFS (typed confirmation), ZIP/JSON import with validation (reject unknown paths, check R55
   checksums before writing), one-click backup/restore of a world slot.
Ideas: whole-world integrity scan (every record's checksum, listing damaged chunk coordinates), compare two
world folders, per-slot clone, a "damage test" action that swaps a region file for a directory (and restores it) to exercise failure handling.
