# V59 Mixed Fast scene transport

Apply after V59 final and the RGB888 diagnostic patch. Only scene.js changes at runtime; no WASM, firmware or R55 changes. Both laboratories already call the same SceneCodec.encode/decode API. Save, Copy and compact conversion on import automatically use the new search. Archive export remains MES2 raw4/raw8.

## Search

Prepare the four representations once for each changed chunk. Try the four original uniform candidates, then grouped and columnar mixed candidates. Mixed assignment minimizes uncompressed representation length, breaking ties in raw4, raw8, xor4, sparse order. Consequently, the current raw-size heuristic selects only raw4 or sparse (raw8 is twice the length of raw4, and XOR ties raw4); the decoder supports all four groups and uniform XOR/raw8 remain candidates. Do not confuse this with per-chunk gzip selection. Choose the smallest gzip payload; ties retain the earlier candidate. Prefix lengths are identical, and the uniform serializer remains unchanged. Six gzip operations for ordinary compact scenes, fewer when a candidate exceeds the existing 32 MiB limit. No per-chunk gzip calls.

## Mixed wire format

Uniform winners remain ME2: and header format 2. Mixed winners use ME3: and header format 3. Both are unpadded Base64URL of a single gzip stream. The format 3 header uses the same fields as MES2, with encoding grouped or columnar and groups: [raw4Count, raw8Count, xor4Count, sparseCount]. Counts sum to count. Groups are in this fixed order, including empty groups, with records sorted Z/X/Y within each group. Grouped stores each existing 13-byte record header immediately followed by its payload. Columnar stores all 13-byte record headers within a group first, then each corresponding encoded payload in the same order. Record coordinates, hashes, material schema, generator and encoding payloads are unchanged from MES2. Decoder validates prefix/version agreement, group counts, coordinates, duplicate chunks, material IDs, bounds, reconstruction hashes and exact end of payload. Older software cannot decode ME3 mixed winners; updated software reads both versions, legacy JSON and MES2 archives. No automatic conversion of stored entries until explicitly saved/copied.

## Tests

Node.js 22.16.0, actual V59 RGB888 WASM, CompressionStream gzip. scene_test.js validates legacy conversion, forced uniform encodings, adaptive selection and archive coverage. mixed_fast_test.js tests forced mixed layouts, handcrafted all-four-group payloads, invalid counts, truncation, trailing bytes, prefix mismatch, exact reconstruction and non-regression versus uniform candidates for 0/3/48/192/1024 chunks. playground_test.js and map_ui_test.js explicitly load mixed scenes through simulated DOM and real WASM. Browser visual and physical ESP tests not run. Neoki's original scene not used in this test.
