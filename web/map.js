(() => {
    'use strict';
    const workingWorldPrefix = 'minespclone:v59:';
    const prefsStorageKey = 'minespclone:lab-preferences:v1';
    const workingWorldValue = '__working__';

    function hasWorkingWorld() {
        for (let i = 0; i < localStorage.length; i++) {
            const k = localStorage.key(i);
            if (k && k.startsWith(workingWorldPrefix))
                return true;
        }
        return false;
    }

    function readWorkingWorldLegacy() {
        const files = {};
        for (let i = 0; i < localStorage.length; i++) {
            const k = localStorage.key(i);
            if (k && k.startsWith(workingWorldPrefix)) {
                files[k.slice(workingWorldPrefix.length)] = localStorage.getItem(k);
            }
        }
        if (!Object.keys(files).length)
            return null;
        let prefs = null;
        try {
            prefs = JSON.parse(localStorage.getItem(prefsStorageKey) || 'null');
        } catch (_) {}
        return {
            version: 1,
            files,
            worldHeight: prefs?.worldHeight,
            limits: Array.isArray(prefs?.limits) ? prefs.limits.slice(0, 3) : [255, 2048, 31],
            render: Array.isArray(prefs?.render) ? prefs.render : [72, 1, 1, 1],
            ray: prefs?.ray || {
                axis: 'Y',
                index: 56,
                chosen: 127,
                rayLocked: false
            },
            block: prefs?.block || 9,
            ui: prefs?.ui || {}
        };
    }

    function writeWorkingWorldLegacy(data) {
        const existing = [];
        for (let i = 0; i < localStorage.length; i++) {
            const k = localStorage.key(i);
            if (k && k.startsWith(workingWorldPrefix) && !k.startsWith(workingWorldPrefix+(data.worldHeight>32?'/w0/':'/t0/')))
                existing.push(k);
        }
        for (const k of existing)
            localStorage.removeItem(k);
        for (const [name, val] of Object.entries(data.files || {})) {
            localStorage.setItem(workingWorldPrefix + name, val);
        }
        let prefs = {};
        try {
            prefs = JSON.parse(localStorage.getItem(prefsStorageKey) || '{}') || {};
        } catch (_) {}
        if (data.worldHeight) prefs.worldHeight = data.worldHeight;
        if (Array.isArray(data.limits))
            prefs.limits = data.limits.slice(0, 3);
        if (Array.isArray(data.render))
            prefs.render = data.render;
        if (data.ray)
            prefs.ray = data.ray;
        if (data.block)
            prefs.block = data.block;
        localStorage.setItem(prefsStorageKey, JSON.stringify(prefs));
    }
    const $ = id => document.getElementById(id),
    canvas = $('map');
    let ctx = canvas.getContext('2d');
    const screenCtx = ctx;
    const colors = ['#172b45', '#43474e', '#81868b', '#976c45', '#71a54d', '#d7c38c', '#438cc2', '#966431', '#4e8b43', '#a2a2a2', '#bd9564', '#eeeef0', '#eef7ff', '#a3d8ee', '#c4e6e8', '#346e46'];
    const names = ['Air', 'Bedrock', 'Stone', 'Dirt', 'Grass', 'Sand', 'Water', 'Wood', 'Leaves', 'Cobblestone', 'Planks', 'Cloud', 'Snow', 'Ice', 'Glass', 'Cactus'];
    let voxelHover = null;
    let wasmBytes,
    imported = null,
    sceneRevision = 0,
    modifiedColumns = new Map(),
    savedColumns = new Set(),
    sceneBusy = false;
    let lab,
    cache = new Map(),
    surfaces = new Map(),
    cx = 4,
    cz = -11,
    cell = 25,
    hover = null,
    locked = null,
    filter = -1,
    drag = null,
    scheduled = false;
    const bins = [0, 1, 2, 4, 8, 16, Infinity],
    labels = ['<1×', '1–2×', '2–4×', '4–8×', '8–16×', '16×+'];
    function bin(r) {
        return bins.findIndex((v, i) => i > 0 && r < v) - 1 < 0 ? 5 : bins.findIndex((v, i) => i > 0 && r < v) - 1;
    }
    const worldHeight = () => +$('worldHeight').value || 32;
    function syncHeightControls(h) {
        $('worldHeight').value=String(h);
        const layer=$('layer'),old=+layer.value||0;
        layer.replaceChildren();for(let y=0;y<h/8;y++)layer.add(new Option(String(y),String(y)));
        layer.value=String(Math.min(old,h/8-1));
        for(const id of ['mapY','mapYRange','mapYEnd','mapYEndRange']) {const el=$(id);el.max=String(h-1);el.value=String(Math.min(+el.value||0,h-1));}
    }
    function get(x, z, y = +$('layer').value) {
        const k = `${x},${y},${z}`;
        if (!cache.has(k)) {
            if (cache.size >= 32768)
                cache.delete(cache.keys().next().value);
            const raw = imported && $('showModified').checked ? imported.chunks.get(SceneCodec.key(x, y, z)) : null;
            const a = raw ? lab.analyzeRaw(raw) : lab.chunk(x, y, z);
            a.saved = !!raw;
            a.x = x;
            a.y = y;
            a.z = z;
            a.ratio = 256 / a.bytes;
            a.occupancy = 1 - a.materials[0] / 512;
            a.diversity = a.materials.filter(Boolean).length;
            cache.set(k, a);
        }
        return cache.get(k);
    }
    function dims() {
        return [canvas.clientWidth, canvas.clientHeight];
    }
    function loc(px, py) {
        const [w, h] = dims();
        return [Math.floor(cx + (px - w / 2) / cell), Math.floor(cz + (py - h / 2) / cell)];
    }
    function ramp(v) {
        return `hsl(${240 * (1 - Math.max(0, Math.min(1, v)))},90%,48%)`;
    }
    function topMaterial(a) {
        for (let y = 7; y >= 0; y--) {
            let c = 0;
            for (let z = 0; z < 8; z++)
                for (let x = 0; x < 8; x++) {
                    let i = y * 64 + z * 8 + x;
                    let v = (a.raw[i >> 1] >> ((i & 1) * 4)) & 15;
                    if (v)
                        c = v;
                }
            if (c)
                return c;
        }
        return 0;
    }
    function paint(a) {
        switch ($('mode').value) {
        case 'terrain':
            return colors[topMaterial(a)];
        case 'bytes':
            return ramp(a.bytes / 260);
        case 'occupancy':
            return ramp(a.occupancy);
        case 'diversity':
            return ramp((a.diversity - 1) / 15);
        case 'genUs':
            return ramp(Math.log1p(a.genUs) / Math.log1p(500));
        case 'encodeUs':
            return ramp(Math.log1p(a.encodeUs) / Math.log1p(500));
        case 'codec':
            return ['#3b82f6', '#e7a044', '#29ac75'][a.counts.indexOf(Math.max(...a.counts))];
        default:
            return ramp(Math.log2(Math.max(1, a.ratio)) / 4);
        }
    }
    // Decode only opcode statistics from the actual compressed WASM stream.
    function encodingStats(a) {
        const indices = Array(16).fill(0),
        ops = Array(6).fill(0),
        runs = Array(65).fill(0),
        bytes = [0, 0, 0];
        let raw = 0,
        rle = 0;
        const v = a.encoded;
        for (let j = 0; j < v.length; ) {
            const h = v[j++],
            mode = h >> 6,
            len = (h & 63) + 1;
            if (mode === 3) {
                j++;
                runs[len]++;
                rle += len;
                bytes[2] += 2;
                continue;
            }
            if (mode === 2) {
                j += len;
                raw += len * 2;
                bytes[1] += 1 + len;
                continue;
            }
            if (mode !== 1)
                throw Error('Invalid codec stream');
            bytes[0] += 1 + len;
            for (let t = 0; t < len; t++) {
                const b = v[j++];
                let k = b < 64 ? 2 : b < 128 ? 3 : b < 144 ? 1 : b < 160 ? 4 : b < 192 ? 5 : 6,
                bits = k === 1 ? 4 : k === 2 ? 3 : k === 3 ? 2 : 1;
                ops[k - 1]++;
                for (let i = 0; i < k; i++)
                    indices[(b >> (bits * (k - 1 - i))) & ((1 << bits) - 1)]++;
            }
        }
        return {
            indices,
            ops,
            runs,
            raw,
            rle,
            bytes
        };
    }
    function surface(x, z) {
        const key = `${x},${z}`;
        if (surfaces.has(key))
            return surfaces.get(key);
        if (surfaces.size >= 8192)
            surfaces.delete(surfaces.keys().next().value);
        const heights = new Int16Array(64).fill(-1),
        materials = new Uint8Array(64);
        for (let y = worldHeight()/8-1; y >= 0; y--) {
            const a = get(x, z, y);
            for (let i = 0; i < 64; i++) {
                if (heights[i] >= 0)
                    continue;
                for (let ly = 7; ly >= 0; ly--) {
                    const n = ly * 64 + i,
                    v = (a.raw[n >> 1] >> ((n & 1) * 4)) & 15;
                    if (v) {
                        heights[i] = y * 8 + ly;
                        materials[i] = v;
                        break;
                    }
                }
            }
        }
        const out = {
            heights,
            materials
        };
        surfaces.set(key, out);
        return out;
    }
    function heightAt(x, z) {
        const a = surface(Math.floor(x / 8), Math.floor(z / 8));
        return a.heights[((z & 7) * 8) + (x & 7)];
    }
    function drawSurface(x, z, px, py) {
        const a = surface(x, z),
        shade = +$('shade').value / 100,
        mode = $('mode').value,
        key = `${mode === 'height' || mode === 'river' ? mode : 'terrain'}:${shade}`;
        if (a.tileKey !== key) {
            const tile = document.createElement('canvas');
            tile.width = tile.height = 8;
            const tc = tile.getContext('2d'),
            im = tc.createImageData(8, 8);
            for (let i = 0; i < 64; i++) {
                const lx = i & 7,
                lz = i >> 3,
                gx = x * 8 + lx,
                gz = z * 8 + lz,
                h = a.heights[i];
                const dx = heightAt(gx + 1, gz) - heightAt(gx - 1, gz),
                dz = heightAt(gx, gz + 1) - heightAt(gx, gz - 1);
                const rd = mode === 'river' ? lab.riverDistance(gx, gz) : 0;
                const regional = +$('generator').value >= 6 && [4, 8].includes(+$('preset').value),
                av = mode === 'river' && regional ? lab.field(6, gx, gz) + 128 : 256,
                core = (7 * av + 128) >> 8,
                outer = (24 * av + 128) >> 8;
                const c = mode === 'river' ? (av && rd < outer ? (rd <= core ? '#328fc8' : '#d8bd80') : '#425e43') : colors[a.materials[i]],
                f = Math.max(.45, Math.min(1.5, 1 - (dx * .07 + dz * .045) * shade));
                for (let k = 0; k < 3; k++)
                    im.data[i * 4 + k] = mode === 'height' ? Math.max(0, Math.min(255, (h + 1) * 256/worldHeight())) : Math.min(255, Math.round(parseInt(c.slice(1 + k * 2, 3 + k * 2), 16) * (mode === 'river' ? 1 : f)));
                im.data[i * 4 + 3] = 255;
            }
            tc.putImageData(im, 0, 0);
            a.tile = tile;
            a.tileKey = key;
        }
        ctx.imageSmoothingEnabled = false;
        ctx.drawImage(a.tile, px, py, cell, cell);
    }
    function distribution(a) {
        const st = encodingStats(a),
        vals = [...st.indices, st.raw, st.rle],
        peak = Math.max(1, ...vals),
        el = $('lruDist');
        el.replaceChildren();
        vals.forEach((n, i) => {
            const col = document.createElement('div'),
            bar = document.createElement('div'),
            label = document.createElement('small');
            col.className = 'distcol';
            bar.className = 'distbar';
            bar.style.height = (n / peak * 100) + '%';
            bar.title = `${n} voxels (${(n / 512 * 100).toFixed(1)}%)`;
            label.textContent = i === 16 ? 'RAW' : i === 17 ? 'RLE' : i;
            col.append(bar, label);
            el.append(col);
        });
        $('lruPeak').textContent = `Peak: ${Math.max(...vals)} voxels (${(Math.max(...vals) / 512 * 100).toFixed(1)}%) · LRU ranks before update`;
        const detail = $('opcodeStats');
        detail.replaceChildren();
        st.ops.forEach((n, i) => row(detail, `LRU ${i + 1} voxel opcode`, n));
        st.bytes.forEach((n, i) => row(detail, ['LRU bytes', 'RAW bytes', 'RLE bytes'][i], n));
        st.runs.forEach((n, i) => {
            if (n)
                row(detail, `RLE length ${i}`, n)
        });
    }
    function row(parent, label, value, frac, color) {
        const div = document.createElement('div');
        div.className = 'stat';
        const a = document.createElement('span'),
        b = document.createElement('span');
        a.textContent = label;
        b.textContent = value;
        div.append(a, b);
        parent.append(div);
        if (frac !== undefined) {
            const bar = document.createElement('div');
            bar.className = 'bar';
            bar.style.width = 100 * frac + '%';
            bar.style.background = color || '#5fadd7';
            parent.append(bar);
        }
    }
    function inspect() {
        const q = locked || hover || [Math.floor(cx), Math.floor(cz)];
        const a = get(...q),
        el = $('inspect');
        el.replaceChildren();
        row(el, selection ? 'Anchor chunk (stats)' : locked ? 'Locked chunk' : 'Chunk', `(${a.x}, ${a.y}, ${a.z})`);
        if (imported) {
            const edits = modifiedColumns.get(`${a.x},${a.z}`);
            row(el, 'Voxel source', a.saved ? 'Saved scene' : 'Procedural generator');
            row(el, 'Changed voxels (this subchunk)', edits ? edits[a.y] : 0);
        }
        row(el, 'Raw / compressed', `256 / ${a.bytes} B`);
        row(el, 'Compression ratio', a.ratio.toFixed(2) + '×');
        row(el, 'Solid voxels', 512 - a.materials[0]);
        row(el, 'Generation / encode', `${a.genUs} / ${a.encodeUs} µs`);
        row(el, 'Decode', a.decodeUs + ' µs');
        $('materials').replaceChildren();
        a.materials.forEach((n, i) => {
            if (n)
                row($('materials'), names[i], n, n / 512, colors[i]);
        });
        $('codec').replaceChildren();
        a.counts.forEach((n, i) => row($('codec'), ['LRU', 'RAW', 'RLE'][i], n + ' voxels', n / 512, ['#3b82f6', '#e7a044', '#29ac75'][i]));
        distribution(a);
        const sf = surface(a.x, a.z);
        row(el, 'Surface elevation range', `${Math.min(...sf.heights)} to ${Math.max(...sf.heights)}`);
        inspectVolume(a);
    }
    let raster = null,
    selection = null,
    selectionDraft = null,
    inspectKey = '',
    settleTimer = null;
    function bounds(a, b) {
        return {
            x0: Math.min(a[0], b[0]),
            x1: Math.max(a[0], b[0]),
            z0: Math.min(a[1], b[1]),
            z1: Math.max(a[1], b[1])
        };
    }
    function selectionBounds(a, b) {
        return bounds(a, [Math.max(a[0] - 15, Math.min(a[0] + 15, b[0])), Math.max(a[1] - 15, Math.min(a[1] + 15, b[1]))]);
    }
    function centerSelection(size = 5) {
        const half = Math.floor(size / 2),
        x0 = Math.floor(cx) - half,
        z0 = Math.floor(cz) - half;
        selection = {
            x0,
            z0,
            x1: x0 + size - 1,
            z1: z0 + size - 1
        };
        selectionDraft = null;
        locked = [selection.x0, selection.z0];
        inspectKey = '';
        showSelection();
    }
    function previewBounds(q) {
        return selection || bounds(q, q);
    }
    function viewKey() {
        return [worldHeight(),$('preset').value, $('seed').value, $('generator').value, $('layer').value, $('mode').value, $('shade').value, $('overlay').value, $('mapY').value, $('mapYEnd').value, $('mapNoise').value, filter, sceneRevision, +$('showGenerated').checked, +$('showModified').checked].join('|');
    }
    function buildAtlasRaster(x0, z0, x1, z1, key) {
        const tile = document.createElement('canvas'),
        nx = x1 - x0 + 1,
        nz = z1 - z0 + 1,
        step = Math.max(1, Math.ceil(Math.max(nx, nz) * 8 / 256));
        tile.width = Math.ceil(nx * 8 / step);
        tile.height = Math.ceil(nz * 8 / step);
        const c = tile.getContext('2d'),
        im = c.createImageData(tile.width, tile.height),
        mode = $('mode').value,
        f = $('mapNoise').value,
        y = Math.max(0, Math.min(worldHeight()-1, +$('mapY').value | 0));
        const field = mode === 'height' ? 11 : mode === 'river' ? 12 : 5;
        for (let z = 0; z < tile.height; z++)
            for (let x = 0; x < tile.width; x++) {
                const gx = x0 * 8 + Math.floor((x + .5) * nx * 8 / tile.width),
                gz = z0 * 8 + Math.floor((z + .5) * nz * 8 / tile.height);
                let rgb;
                if (mode === 'noiseSlice') {
                    const v = fieldAt(f, gx, y, gz);
                    if (f === 'c2')
                        rgb = v ? [41, 215, 209] : [39, 54, 69];
                    else
                        rgb = atlasColor(f === 'f11' ? 11 : f === 'f12' ? 12 : 3, v);
                } else
                    rgb = atlasColor(field, lab.field(field, gx, gz));
                const i = (z * tile.width + x) * 4;
                im.data.set([...rgb, 255], i);
            }
        c.putImageData(im, 0, 0);
        raster = {
            tile,
            x0,
            z0,
            x1,
            z1,
            key,
            coarse: true
        };
        $('hist').replaceChildren();
        $('summary').textContent = 'Atlas LOD (saved chunks represented by markers at distant zoom): ' + (['terrain', 'height', 'river', 'noiseSlice'].includes(mode) ? 'sampled generator fields. ' : 'Selected view requires voxel detail; showing climate / water instead. ') + 'Compression histogram unavailable; zoom in for exact voxel statistics.';
        $('lo').textContent = mode === 'height' ? 'Low elevation' : mode === 'river' ? 'River contour distance' : mode === 'noiseSlice' ? 'Sampled generator field' : 'Regional climate / water';
        $('hi').textContent = 'Approximate atlas · zoom in for exact voxels';
    }
    function buildRaster(x0, z0, x1, z1, key) {
        if (cell < 12)
            return buildAtlasRaster(x0, z0, x1, z1, key);
        const tile = document.createElement('canvas');
        tile.width = (x1 - x0 + 1) * 8;
        tile.height = (z1 - z0 + 1) * 8;
        const hist = Array(6).fill(0);
        let bytes = 0,
        n = 0;
        const previousCell = cell;
        ctx = tile.getContext('2d');
        cell = 8;
        try {
            const mode = $('mode').value;
            for (let z = z0; z <= z1; z++)
                for (let x = x0; x <= x1; x++) {
                    if (!$('showGenerated').checked && (!imported || (!$('showModified').checked && mode !== 'changes') || !savedColumns.has(`${x},${z}`)))
                        continue;
                    const a = get(x, z),
                    b = bin(a.ratio),
                    px = (x - x0) * 8,
                    py = (z - z0) * 8;
                    hist[b]++;
                    bytes += a.bytes;
                    n++;
                    ctx.globalAlpha = filter < 0 || b === filter ? 1 : .15;
                    if (mode === 'terrain' || mode === 'height' || mode === 'river' || isUnderground(mode) || +$('overlay').value < 100) {
                        if (isUnderground(mode))
                            drawUnderground(x, z, px, py, mode);
                        else
                            drawSurface(x, z, px, py);
                    }
                    if (mode !== 'terrain' && mode !== 'height' && mode !== 'river' && !isUnderground(mode)) {
                        ctx.globalAlpha *= +$('overlay').value / 100;
                        ctx.fillStyle = paint(a);
                        ctx.fillRect(px, py, 8, 8);
                    }
                    ctx.globalAlpha = 1;
                }
        } finally {
            cell = previousCell;
            ctx = screenCtx;
        }
        raster = {
            tile,
            x0,
            z0,
            x1,
            z1,
            key,
            hist,
            bytes,
            n
        };
        $('summary').textContent = `${n} chunks · ${bytes.toLocaleString()} compressed bytes · ${bytes ? (n * 256 / bytes).toFixed(2) : '0'}× aggregate ratio`;
        $('hist').replaceChildren();
        hist.forEach((v, i) => {
            const r = document.createElement('div');
            r.className = 'histrow' + (filter === i ? ' selected' : '');
            const l = document.createElement('span'),
            b = document.createElement('div'),
            c = document.createElement('span');
            l.textContent = labels[i];
            b.className = 'bar';
            b.style.width = (v / Math.max(1, ...hist) * 100) + '%';
            b.style.background = ramp(i / 5);
            c.textContent = v;
            r.append(l, b, c);
            r.onclick = () => {
                filter = filter === i ? -1 : i;
                requestDraw()
            };
            $('hist').append(r)
        });
        const mode = $('mode').value;
        const legend = {
            changes: ['Purple: placed · orange: removed', 'Cyan: replaced · dim: unchanged'],
            caveSlice: ['Dark: underground air', 'Gray: solid · blue-gray: outside ground'],
            caveProjection: ['Dark: no cavities', 'Cyan: many cave voxels'],
            noiseSlice: ['Low / negative', 'High / positive'],
            river: ['Blue: potential channel', 'Sand: potential bank · green: outside'],
            ratio: ['0.98× · low', '16× · high'],
            bytes: ['0 B', '260 B'],
            occupancy: ['0%', '100%'],
            diversity: ['1 material', '16 materials'],
            genUs: ['0 µs', '500+ µs'],
            encodeUs: ['0 µs', '500+ µs'],
            height: ['Black: low elevation', 'White: high elevation'],
            terrain: ['Material colors', 'Shaded surface'],
            codec: ['Blue LRU · orange RAW', 'Green RLE']
        }
        [mode];
        $('lo').textContent = legend[0];
        $('hi').textContent = legend[1];
    }
    function draw() {
        scheduled = false;
        if (!lab)
            return;
        try {
            const [w, h] = dims(),
            d = devicePixelRatio || 1;
            if (canvas.width !== Math.round(w * d) || canvas.height !== Math.round(h * d)) {
                canvas.width = Math.round(w * d);
                canvas.height = Math.round(h * d);
            }
            ctx.setTransform(d, 0, 0, d, 0, 0);
            const [x0, z0] = loc(0, 0),
            [x1, z1] = loc(w, h),
            key = viewKey() + '|' + (cell < 12 ? 'atlas' : 'detail');
            const same = raster && raster.key === key;
            const covered = same && raster.x0 === x0 && raster.z0 === z0 && raster.x1 === x1 && raster.z1 === z1;
            if (!covered && (!raster || (!drag && !settleTimer)))
                buildRaster(x0, z0, x1, z1, key);
            ctx.fillStyle = '#0e1821';
            ctx.fillRect(0, 0, w, h);
            ctx.imageSmoothingEnabled = false;
            if (raster && ($('showGenerated').checked || !raster.coarse))
                ctx.drawImage(raster.tile, w / 2 + (raster.x0 - cx) * cell, h / 2 + (raster.z0 - cz) * cell, (raster.x1 - raster.x0 + 1) * cell, (raster.z1 - raster.z0 + 1) * cell);
            drawSceneOverlay(w, h, x0, z0, x1, z1);
            const q = locked || hover,
            r = selectionDraft || selection || (q && bounds(q, q));
            if (r) {
                const px = w / 2 + (r.x0 - cx) * cell,
                py = h / 2 + (r.z0 - cz) * cell,
                ww = (r.x1 - r.x0 + 1) * cell,
                hh = (r.z1 - r.z0 + 1) * cell;
                ctx.strokeStyle = '#fff';
                ctx.lineWidth = 2;
                if (selectionDraft || selection) {
                    ctx.fillStyle = '#38bdf826';
                    ctx.fillRect(px, py, ww, hh);
                }
                ctx.strokeRect(px + 1, py + 1, Math.max(1, ww - 2), Math.max(1, hh - 2));
            }
            $('status').textContent = `Center: (${cx.toFixed(1)}, ${cz.toFixed(1)}) · seed ${$('seed').value} / gen ${$('generator').value} · ${cache.size} cached chunks · ${cell.toFixed(3)}px per chunk · ${(w * 8 / cell).toFixed(0)} × ${(h * 8 / cell).toFixed(0)} blocks${cell < 12 ? " · atlas LOD" : " · voxel detail"}${covered ? '' : drag || settleTimer ? ' · preview while moving' : ''}`;
            if (voxelHover && !drag && !settleTimer) {
                const [vx, vz] = voxelHover,
                sf = surfaces.get(`${Math.floor(vx / 8)},${Math.floor(vz / 8)}`),
                i = (vz & 7) * 8 + (vx & 7);
                $('hoverInfo').textContent = `Pointer: X ${vx}, Z ${vz}${sf ? ` · Y ${sf.heights[i]} · ${names[sf.materials[i]]}` : ''}`;
            }
            const target = q || [Math.floor(cx), Math.floor(cz)],
            ik = [...target, $('layer').value, $('seed').value, $('preset').value, $('generator').value, selection && JSON.stringify(selection), sceneRevision, +$('showModified').checked].join('|');
            if (!drag && !settleTimer && (cell >= 12 || locked) && ik !== inspectKey) {
                inspectKey = ik;
                inspect();
            }
        } catch (e) {
            $('status').textContent = String(e);
        }
    }

    let atlasOrigin = null;
    function drawAtlas() {
        if (!lab)
            return;
        if (!validPresetVersion(+$('preset').value, +$('generator').value))
            return;
        const ac = $('atlas'),
        at = ac.getContext('2d'),
        im = at.createImageData(128, 128),
        span = +$('span').value,
        field = +$('field').value;
        atlasOrigin = {
            x: Math.floor(cx * 8 - span / 2),
            z: Math.floor(cz * 8 - span / 2),
            span
        };
        for (let z = 0; z < 128; z++)
            for (let x = 0; x < 128; x++) {
                const gx = atlasOrigin.x + Math.floor(x * span / 128),
                gz = atlasOrigin.z + Math.floor(z * span / 128),
                v = lab.field(field, gx, gz),
                rgb = atlasColor(field, v),
                i = (z * 128 + x) * 4;
                im.data[i] = rgb[0];
                im.data[i + 1] = rgb[1];
                im.data[i + 2] = rgb[2];
                im.data[i + 3] = 255;
            }
        at.putImageData(im, 0, 0);
        $('atlasLabel').textContent = `${span} × ${span} blocks · center (${Math.round(cx * 8)}, ${Math.round(cz * 8)}) · click to jump · field preview, not voxel surface · ${['brown → green: sparse → dense candidates', 'blue → red: cold → hot', 'ochre → blue: dry → wet', 'dark → light: smooth → rugged', 'blue → green: low → high continentalness', 'green: temperate; tan: desert; white: cold; blue: below water level', 'brown → blue: scarce → abundant potential rivers', 'dark → sand: low → high beach suitability', 'green: default; sand: sandy; gray: rocky', 'green: lower; ochre: higher aridity', 'low → high ocean influence', 'ground elevation', 'distance from river contour', 'cave regional mask', 'broad terrain noise'][field]}`;
    }
    function atlasColor(field, v) {
        const t = Math.max(0, Math.min(1, (v + 128) / 255));
        if (field === 11)
            return Array(3).fill(Math.max(0, Math.min(255, Math.round(v * 256/worldHeight()))));
        if (field === 12)
            return [Math.min(255, v * 3), Math.max(0, 200 - v * 2), Math.max(0, 255 - v * 3)];
        if (field === 9) {
            const q = Math.max(0, Math.min(1, (v + 24) / 48));
            return [Math.round(100 + 125 * q), Math.round(160 + 35 * q), Math.round(77 + 49 * q)];
        }
        if (field === 8)
            return [[100, 160, 77], [225, 195, 126], [130, 130, 130]][v] || [0, 0, 0];
        if (field === 6)
            return [Math.round(170 - 125 * t), Math.round(125 + 45 * t), Math.round(65 + 170 * t)];
        if (field === 7)
            return [Math.round(80 + 150 * t), Math.round(110 + 85 * t), Math.round(100 + 25 * t)];
        if (field === 5)
            return [[100, 160, 77], [225, 195, 126], [235, 245, 255], [53, 131, 182]][v] || [0, 0, 0];
        if (field === 1)
            return [Math.round(35 + 220 * t), Math.round(100 + 55 * (1 - Math.abs(t - .5) * 2)), Math.round(235 - 205 * t)];
        if (field === 2)
            return [Math.round(220 - 180 * t), Math.round(155 - 30 * t), Math.round(60 + 180 * t)];
        if (field === 4)
            return v < -24 ? [25, 76, 135] : v < 0 ? [61, 133, 176] : v < 12 ? [215, 195, 140] : [75, 145, 72];
        if (field === 3)
            return Array(3).fill(Math.round(255 * t));
        return [Math.round(190 - 160 * t), Math.round(125 + 40 * t), Math.round(65 - 30 * t)];
    }
    $('atlasRefresh').onclick = $('field').onchange = $('span').onchange = drawAtlas;
    $('atlas').onclick = e => {
        if (!atlasOrigin)
            return;
        const r = e.currentTarget.getBoundingClientRect();
        cx = (atlasOrigin.x + (e.clientX - r.left) / r.width * atlasOrigin.span) / 8;
        cz = (atlasOrigin.z + (e.clientY - r.top) / r.height * atlasOrigin.span) / 8;
        clearSelection();
        requestDraw();
    };
    function requestDraw() {
        if (!scheduled) {
            scheduled = true;
            requestAnimationFrame(draw);
        }
    }
    function zoom(f, px, py) {
        const [w, h] = dims(),
        old = cell;
        cell = Math.max(0.125, Math.min(100, cell * f));
        cx += (px - w / 2) * (1 / old - 1 / cell);
        cz += (py - h / 2) * (1 / old - 1 / cell);
        requestDraw();
    }
    function settle() {
        if (settleTimer)
            clearTimeout(settleTimer);
        settleTimer = setTimeout(() => {
            settleTimer = null;
            requestDraw()
        }, 120);
    }
    function localPoint(e) {
        const r = canvas.getBoundingClientRect();
        return loc(e.clientX - r.left, e.clientY - r.top);
    }
    function showSelection() {
        const r = selectionDraft || selection;
        $('selectionInfo').textContent = r ? `${r.x1 - r.x0 + 1} × ${r.z1 - r.z0 + 1} chunks selected` : locked ? '1 chunk selected' : 'No locked selection';
    }
    function clearSelection() {
        selection = selectionDraft = null;
        locked = null;
        inspectKey = '';
        showSelection();
        requestDraw();
    }
    $('unselect').onclick = clearSelection;
    const interactionGroup = $('interaction');
	if (interactionGroup && !interactionGroup.tagName.match(/^SELECT$/i)) {
	  Object.defineProperty(interactionGroup, 'value', {
		get: () => interactionGroup.dataset.value || 'pan',
		set: v => {
		  interactionGroup.dataset.value = v;
		  for (const btn of interactionGroup.querySelectorAll('.segBtn')) {
			const on = btn.dataset.mode === v;
			btn.classList.toggle('active', on);
			btn.setAttribute('aria-pressed', String(on));
		  }
		  if (typeof interactionGroup.onchange === 'function') {
			interactionGroup.onchange(new Event('change'));
		  }
		}
	  });
	  for (const btn of interactionGroup.querySelectorAll('.segBtn')) {
		btn.addEventListener('click', () => {
		  interactionGroup.value = btn.dataset.mode;
		});
	  }
	}
    canvas.addEventListener('wheel', e => {
        e.preventDefault();
        settle();
        zoom(e.deltaY < 0 ? 1.18 : 1 / 1.18, e.offsetX, e.offsetY)
    }, {
        passive: false
    });
    canvas.addEventListener('auxclick', e => {
        if (e.button === 1)
            e.preventDefault()
    });
    canvas.addEventListener('contextmenu', e => e.preventDefault());
    canvas.addEventListener('pointerdown', e => {
        if (e.button !== 0 && e.button !== 1 && e.button !== 2)
            return;
        e.preventDefault();
        drag = {
            x: e.clientX,
            y: e.clientY,
            cx,
            cz,
            moved: false,
            button: e.button,
            mode: e.button === 1 ? 'pan' : e.button === 2 ? 'select' : $('interaction').value,
            start: localPoint(e),
            id: e.pointerId
        };
        canvas.setPointerCapture(e.pointerId)
    });
    canvas.addEventListener('pointermove', e => {
        if (drag && drag.id === e.pointerId) {
            const dx = e.clientX - drag.x,
            dy = e.clientY - drag.y;
            if (Math.abs(dx) + Math.abs(dy) > 3)
                drag.moved = true;
            if (drag.moved) {
                if (drag.mode === 'pan') {
                    cx = drag.cx - dx / cell;
                    cz = drag.cz - dy / cell;
                } else {
                    selectionDraft = selectionBounds(drag.start, localPoint(e));
                    showSelection();
                }
            }
        }
        hover = localPoint(e);
        const r = canvas.getBoundingClientRect(),
        [w, h] = dims();
        voxelHover = [Math.floor((cx + (e.clientX - r.left - w / 2) / cell) * 8), Math.floor((cz + (e.clientY - r.top - h / 2) / cell) * 8)];
        requestDraw()
    });
    canvas.addEventListener('pointerup', e => {
        if (!drag || drag.id !== e.pointerId)
            return;
        if (drag.button === 0 || drag.button === 2) {
            if (drag.moved && drag.mode === 'select') {
                selection = selectionBounds(drag.start, localPoint(e));
                locked = [selection.x0, selection.z0];
            } else if (!drag.moved) {
                hover = localPoint(e);
                const same = locked && !selection && locked[0] === hover[0] && locked[1] === hover[1];
                selection = null;
                locked = drag.button === 2 ? hover : same ? null : hover;
            }
        }
        selectionDraft = null;
        drag = null;
        showSelection();
        requestDraw()
    });
    canvas.addEventListener('pointercancel', () => {
        drag = null;
        selectionDraft = null;
        showSelection();
        requestDraw()
    });
    $('plus').onclick = () => zoom(1.3, ...dims().map(v => v / 2));
    $('minus').onclick = () => zoom(1 / 1.3, ...dims().map(v => v / 2));
    $('home').onclick = () => {
        cx = 4;
        cz = -11;
        cell = 25;
        centerSelection(5);
        requestDraw()
    };
    function validPresetVersion(p, v) {
        return (p < 5 || (v >= 3 && p < 7) || (v >= 4 && p < 8) || (v >= 5 && p < 9));
    }
    function applySeed() {
        const s = Number($('seed').value);
        if ($('seed').value === '' || !Number.isInteger(s) || s < 0 || s > 4294967295) {
            $('status').textContent = 'Seed must be an unsigned 32-bit integer';
            return false;
        }
        const v = +$('generator').value,
        p = +$('preset').value;
        if (!validPresetVersion(p, v)) {
            $('status').textContent = 'Preset requires a newer generator';
            return false;
        }
        if (v === 0)
            $('seed').value = 0;
        return lab.mapHeight(worldHeight()) && lab.mapSeed(s, v);
    }
    $('randomSeed').onclick = () => {
        if (imported)
            return;
        $('seed').value = crypto.getRandomValues(new Uint32Array(1))[0];
        $('generator').value=worldHeight()>32?'9':'8';
        $('preset').onchange()
    };
    $('worldHeight').onchange = () => {if(imported)return;const h=worldHeight();syncHeightControls(h);$('generator').value=h>32?'9':'8';$('preset').onchange();};
    $('seed').onchange = $('generator').onchange = () => $('preset').onchange();
    $('preset').onchange = () => {
        if (imported || !lab || !applySeed())
            return;
        lab.mapPreset(+$('preset').value);
        cache.clear();
        surfaces.clear();
        raster = null;
        clearSelection();
        drawAtlas();
        requestDraw()
    };
    $('clear').onclick = () => {
        cache.clear();
        surfaces.clear();
        raster = null;
        inspectKey = "";
        requestDraw()
    };
    $('layer').onchange = $('mode').onchange = requestDraw;
    $('sliceY').oninput = () => {
        const q = locked || hover || [Math.floor(cx), Math.floor(cz)];
        inspectVolume(get(...q));
    };
    $('shade').oninput = $('overlay').oninput = requestDraw;
    window.addEventListener('resize', requestDraw);
    // Actual packed voxels and exported C++ fields, no duplicate JS terrain generator.
    const fields = [['c0', 'Cave noise A'], ['c1', 'Cave noise B'], ['c2', 'Cave carve decision'], ['f13', 'Cave regional mask'], ['f4', 'Ocean / continentalness'], ['f1', 'Temperature'], ['f2', 'Moisture'], ['f3', 'Ruggedness'], ['f14', 'Broad elevation noise'], ['f11', 'Ground height'], ['f12', 'River distance'], ['f6', 'River availability'], ['f7', 'Beach suitability'], ['f9', 'Desert suitability'], ['f10', 'Coast influence'], ['f0', 'Tree density']];
    for (const id of['mapNoise', 'sliceField'])
        for (const [v, n] of fields)
            $(id).add(new Option(n, v));
    function voxelAt(x, y, z) {
        if (y < 0 || y >= worldHeight())
            return 0;
        const a = get(Math.floor(x / 8), Math.floor(z / 8), y >> 3),
        i = (y & 7) * 64 + (z & 7) * 8 + (x & 7);
        return (a.raw[i >> 1] >> ((i & 1) * 4)) & 15;
    }
    function fieldAt(f, x, y, z) {
        return f[0] === 'c' ? lab.volumeField(+f.slice(1), x, y, z) : lab.field(+f.slice(1), x, z);
    }
    function fieldColor(f, v) {
        if (f === 'c2')
            return v ? '#29d7d1' : '#273645';
        const t = f === 'f11' ? v / (worldHeight()-1) : f === 'f12' ? v / 128 : (v + 128) / 256;
        return ramp(t);
    }
    function isUnderground(m) {
        return ['caveSlice', 'caveProjection', 'noiseSlice', 'changes'].includes(m);
    }
    function drawVoxelChanges(x, z, px, py) {
        const y = Math.max(0, Math.min(worldHeight()-1, +$('mapY').value | 0)),
        sy = y >> 3,
        raw = imported?.chunks.get(SceneCodec.key(x, sy, z)),
        base = raw ? lab.chunk(x, sy, z).raw : null;
        for (let i = 0; i < 64; i++) {
            let c = '#18232c';
            if (raw) {
                const n = (y & 7) * 64 + i,
                sh = (n & 1) * 4,
                a = (base[n >> 1] >> sh) & 15,
                b = (raw[n >> 1] >> sh) & 15;
                if (a !== b)
                    c = !a ? '#c1a9ee' : !b ? '#e0a856' : '#68b8b2';
            }
            ctx.fillStyle = c;
            ctx.fillRect(px + (i & 7) * cell / 8, py + (i >> 3) * cell / 8, cell / 8, cell / 8);
        }
    }
    function drawUnderground(x, z, px, py, mode) {
        if (mode === 'changes') {
            drawVoxelChanges(x, z, px, py);
            return;
        }
        const y = Math.max(0, Math.min(worldHeight()-1, +$('mapY').value | 0)),
        end = Math.max(0, Math.min(worldHeight()-1, +$('mapYEnd').value | 0)),
        f = $('mapNoise').value;
        for (let dz = 0; dz < 8; dz++)
            for (let dx = 0; dx < 8; dx++) {
                const gx = x * 8 + dx,
                gz = z * 8 + dz,
                h = mode === 'noiseSlice' ? 0 : lab.field(11, gx, gz);
                let c;
                if (mode === 'noiseSlice')
                    c = fieldColor(f, fieldAt(f, gx, y, gz));
                else if (mode === 'caveSlice')
                    c = y > h ? '#42576b' : voxelAt(gx, y, gz) === 0 ? '#10151d' : '#a5a19a';
                else {
                    let n = 0;
                    for (let yy = Math.min(y, end); yy <= Math.min(h, Math.max(y, end)); yy++)
                        if (voxelAt(gx, yy, gz) === 0)
                            n++;
                    c = n ? `hsl(185,80%,${Math.min(85, 20 + n * 5)}%)` : '#18232c';
                }
                ctx.fillStyle = c;
                ctx.fillRect(px + dx * cell / 8, py + dz * cell / 8, cell / 8, cell / 8);
            }
    }
    let volData = null,
    yaw = .7 + Math.PI,
    pitch = .5,
    volDrag = null,
    volPan = [0, 0],
    volumeZoom = 100;
    function inspectVolume(a) {
        const r = previewBounds([a.x, a.z]),
        W = (r.x1 - r.x0 + 1) * 8,
        D = (r.z1 - r.z0 + 1) * 8,
        H = $('volume').value === 'column' ? worldHeight() : 8,
        Y = $('volume').value === 'column' ? 0 : a.y * 8,
        axis = $('axis').value,
        sl = $('sliceY');
        sl.max = (axis === 'Y' ? H : axis === 'X' ? W : D) - 1;
        const k = Math.min(+sl.value, +sl.max);
        sl.value = k;
        $('sliceIndex').textContent = k;
        const f = $('sliceField').value,
        sc = $('slice'),
        w = axis === 'X' ? D : W,
        h = axis === 'Y' ? D : H;
        sc.width = w;
        sc.height = h;
        const c = sc.getContext('2d'),
        key = [r.x0, r.z0, W, D, H, Y, $('seed').value, $('preset').value, $('generator').value, sceneRevision, +$('showModified').checked].join('|'),
        reuse = volData && volData.key === key,
        ids = reuse ? volData.ids : new Uint8Array(W * D * H);
        if (!reuse)
            for (let cy = 0; cy < H / 8; cy++)
                for (let cz = 0; cz < D / 8; cz++)
                    for (let cx = 0; cx < W / 8; cx++) {
                        const raw = get(r.x0 + cx, r.z0 + cz, (Y >> 3) + cy).raw;
                        for (let ly = 0; ly < 8; ly++)
                            for (let lz = 0; lz < 8; lz++)
                                for (let lx = 0; lx < 8; lx++) {
                                    const i = ly * 64 + lz * 8 + lx;
                                    ids[((cy * 8 + ly) * D + cz * 8 + lz) * W + cx * 8 + lx] = (raw[i >> 1] >> ((i & 1) * 4)) & 15;
                                }
                    }
        const at = (x, y, z) => ids[(y * D + z) * W + x];
        for (let j = 0; j < h; j++)
            for (let i = 0; i < w; i++) {
                const x = axis === 'X' ? k : i,
                y = axis === 'Y' ? k : H - 1 - j,
                z = axis === 'Y' ? j : axis === 'Z' ? k : i;
                c.fillStyle = f === 'voxels' ? colors[at(x, y, z)] : fieldColor(f, fieldAt(f, r.x0 * 8 + x, Y + y, r.z0 * 8 + z));
                c.fillRect(i, j, 1, 1);
            }
        volData = {
            ids,
            H,
            W,
            D,
            axis,
            k,
            key
        };
        $('sliceInfo').textContent = `${axis} = ${k + (axis === 'X' ? r.x0 * 8 : axis === 'Y' ? Y : r.z0 * 8)} world · ${w}×${h} slice · ${W}×${H}×${D} preview`;
        renderVolume();
    }
    let gpu = null,
    gpuFailed = false;
    function renderVolume() {
        if (!volData)
            return;
        const show = $('highlight').checked;
        $('slice').hidden = !show;
        $('previewViews').className = show ? '' : 'noSlice';
        const useGPU = $('volRenderer').value === 'gpu' && !gpuFailed;
        if (useGPU) {
            try {
                if (!gpu)
                    gpu = createVolumeGL($('volumeGL'), colors);
                $('volume3d').hidden = true;
                $('volumeGL').hidden = false;
                gpu.render(volData, {
                    yaw,
                    pitch,
                    panX: volPan[0],
                    panY: volPan[1],
                    zoom: volumeZoom / 100,
                    cut: $('cutaway').value,
                    grid: $('grids').checked,
                    highlight: show
                });
                $('renderStatus').textContent = 'WebGL · cached surface mesh · ' + gpu.faceCount + ' faces';
                return;
            } catch (e) {
                gpuFailed = true;
                $('volRenderer').value = 'cpu';
                $('renderStatus').textContent = 'WebGL unavailable: ' + e.message + '; Canvas fallback';
            }
        }
        $('volumeGL').hidden = true;
        $('volume3d').hidden = false;
        if (!gpuFailed)
            $('renderStatus').textContent = 'Canvas compatibility renderer';
        renderCanvasVolume();
    }
    function renderCanvasVolume() {
        if (!volData)
            return;
        const cv0 = $('volume3d');
        const dpr = window.devicePixelRatio || 1;
        const cw = cv0.clientWidth || 300;
        const ch = cv0.clientHeight || 300;
        const sz = document.fullscreenElement
             ? Math.max(300, Math.min(1200, cw, ch))
             : Math.max(1, Math.min(1200, Math.round(Math.min(cw, ch) * dpr)));
        if (cv0.width !== sz || cv0.height !== sz) {
            cv0.width = cv0.height = sz;
        }
        const { ids, H, W: VX, D: VZ, axis, k } = volData,
        cv = $('volume3d'),
        c = cv.getContext('2d'),
        W = cv.width,
        T = cv.height,
        co = Math.cos(yaw),
        si = Math.sin(yaw),
        cp = Math.cos(pitch),
        sp = Math.sin(pitch),
        scale = Math.min(20, 205 / (Math.max(H, VX, VZ) + Math.min(VX, VZ) * .55)) * volumeZoom / 100 * W / 300;
        const dprScale = W / (cv.clientWidth || W);
        const ox = W / 2 + volPan[0] * dprScale;
        const oy = T / 2 + volPan[1] * dprScale;
        function P(x, y, z) {
            x -= VX / 2;
            y -= H / 2;
            z -= VZ / 2;
            let u = x * co - z * si,
            d = x * si + z * co;
            return [ox - u * scale, oy - (y * cp + d * sp) * scale, d * cp - y * sp];
        }
        const cut = $('cutaway').value;
        function visible(x, y, z) {
            if (x < 0 || x >= VX || z < 0 || z >= VZ || y < 0 || y >= H)
                return 0;
            const v = axis === 'X' ? x : axis === 'Y' ? y : z;
            if (cut === 'low' && v > k || cut === 'high' && v < k || cut === 'plane' && v !== k)
                return 0;
            return ids[(y * VZ + z) * VX + x];
        }
        const faces = [],
        defs = [[[0, 1, 0], [0, 1, 0], [1, 1, 0], [1, 1, 1], [0, 1, 1], 1], [[0, -1, 0], [0, 0, 0], [0, 0, 1], [1, 0, 1], [1, 0, 0], .55], [[1, 0, 0], [1, 0, 0], [1, 0, 1], [1, 1, 1], [1, 1, 0], .78], [[-1, 0, 0], [0, 0, 0], [0, 1, 0], [0, 1, 1], [0, 0, 1], .78], [[0, 0, 1], [0, 0, 1], [0, 1, 1], [1, 1, 1], [1, 0, 1], .9], [[0, 0, -1], [0, 0, 0], [1, 0, 0], [1, 1, 0], [0, 1, 0], .9]];
        for (let y = 0; y < H; y++)
            for (let z = 0; z < VZ; z++)
                for (let x = 0; x < VX; x++) {
                    const id = visible(x, y, z);
                    if (!id)
                        continue;
                    for (const [n, ...rest] of defs) {
                        if (visible(x + n[0], y + n[1], z + n[2]))
                            continue;
                        if (n[0] * si * cp - n[1] * sp + n[2] * co * cp >= 0)
                            continue;
                        const pts = rest.slice(0, 4).map(v => P(x + v[0], y + v[1], z + v[2]));
                        faces.push({
                            pts,
                            d: pts.reduce((s, p) => s + p[2], 0) / 4,
                            id,
                            shade: rest[4]
                        });
                    }
                }
        c.clearRect(0, 0, W, T);
        c.lineJoin = 'round';
        c.lineCap = 'round';
        function poly(pts, fill, grid) {
            c.beginPath();
            pts.forEach((p, i) => i ? c.lineTo(p[0], p[1]) : c.moveTo(p[0], p[1]));
            c.closePath();
            c.fillStyle = fill;
            c.fill();
            c.strokeStyle = fill;
            c.lineWidth = 0.75;
            c.stroke();
            if (grid) {
                c.strokeStyle = 'rgba(0, 0, 0, 0.24)';
                c.lineWidth = 0.75;
                c.stroke();
            }
        }
        faces.sort((a, b) => b.d - a.d);
        for (const f of faces) {
            const rgb = parseInt(colors[f.id].slice(1), 16);
            poly(f.pts, `rgb(${[16, 8, 0].map(s => Math.round(((rgb >> s) & 255) * f.shade)).join(',')})`, $('grids').checked ? '#0002' : null);
        }
        if ($('highlight').checked) {
            const n = k + .5,
            pts = (axis === 'Y' ? [[0, n, 0], [VX, n, 0], [VX, n, VZ], [0, n, VZ]] : axis === 'X' ? [[n, 0, 0], [n, H, 0], [n, H, VZ], [n, 0, VZ]] : [[0, 0, n], [VX, 0, n], [VX, H, n], [0, H, n]]).map(v => P(...v));
            poly(pts, '#38bdf844', '#38bdf8');
        }
    }
    $('volumeGL').addEventListener('webglcontextlost', e => {
        e.preventDefault();
        gpuFailed = true;
        gpu = null;
        $('volRenderer').value = 'cpu';
        renderVolume();
        $('renderStatus').textContent = 'WebGL context lost; Canvas fallback';
    });
    $('volumeGL').addEventListener('webglcontextrestored', () => {
        gpuFailed = false;
    });

    for (const id of['volume', 'axis', 'sliceField'])
        $(id).onchange = inspect;
    for (const id of['highlight', 'cutaway', 'grids', 'volRenderer'])
        $(id).oninput = renderVolume;
    $('volZoom').oninput = () => {
        volumeZoom = +$('volZoom').value;
        renderVolume();
    };
    $('fullscreen').onclick = async() => {
        try {
            if (document.fullscreenElement)
                await document.exitFullscreen();
            else
                await $('previewPanel').requestFullscreen();
        } catch (e) {
            $('renderStatus').textContent = 'Fullscreen unavailable: ' + e.message;
        }
    };
    document.addEventListener('fullscreenchange', () => {
        $('fullscreen').textContent = document.fullscreenElement ? 'Exit fullscreen' : 'Fullscreen';
        renderVolume();
    });
    for (const id of['mapY', 'mapYEnd', 'mapNoise'])
        $(id).onchange = requestDraw;
    // Shared portable scene library. Map uses a separate WASM/storage instance;
    // never write working-world keys from this page.
    const sceneIds = ['loadScene', 'saveScene', 'copyScene', 'importScene', 'importFile', 'exportArchive', 'deleteScene', 'clearScene', 'jumpCamera'];
    let activeWorkingWorld = false;
    function refreshSceneList(selected = $('sceneList').value) {
        const list = $('sceneList');
        list.replaceChildren();
        list.add(new Option('Procedural world', ''));
        if (hasWorkingWorld())
            list.add(new Option('Working world', workingWorldValue));
        for (const k of SceneCodec.namedKeys(localStorage)) {
            list.add(new Option(k.slice(SceneCodec.KEY.length), k));
        }
        list.value = selected;
        syncSceneButtons();
    }
    function syncSceneButtons() {
        for (const id of sceneIds)
            $(id).disabled = !lab || sceneBusy;
        const sel = $('sceneList').value;
        $('deleteScene').disabled = !lab || sceneBusy || !sel || sel === workingWorldValue;
        $('loadScene').disabled = !lab || sceneBusy || !sel;
        for (const id of['clearScene', 'jumpCamera', 'showGenerated', 'showModified', 'highlightModified', 'showCamera']) {
            $(id).disabled = !lab || sceneBusy || !imported;
        }
        for (const id of['preset', 'generator', 'seed', 'randomSeed','worldHeight']) {
            $(id).disabled = !!imported || sceneBusy;
        }
    }
    function invalidateSceneView() {
        sceneRevision++;
        cache.clear();
        surfaces.clear();
        raster = null;
        inspectKey = '';
        volData = null;
        requestDraw();
    }
    function compareChunks(scene) {
        const cols = new Map();
        for (const [k, raw] of scene.chunks) {
            const [x, y, z] = k.split(',').map(Number),
            base = lab.chunk(x, y, z).raw;
            let count = 0;
            for (let i = 0; i < 256; i++) {
                if ((raw[i] & 15) !== (base[i] & 15))
                    count++;
                if ((raw[i] >> 4) !== (base[i] >> 4))
                    count++;
            }
            if (count) {
                const ck = `${x},${z}`,
                c = cols.get(ck) || Array(scene.world.height/8).fill(0);
                c[y] = count;
                cols.set(ck, c);
            }
        }
        return cols;
    }
    function jumpToCamera() {
        if (!imported)
            return;
        const c = SceneCodec.camera(imported.world);
        cx = c.x / 8;
        cz = c.z / 8;
        cell = 25;
        centerSelection(5);
        requestDraw();
        drawAtlas();
    }
    function attachScene(scene, name) {
        const old = imported;
        try {
            SceneCodec.configure(lab, scene.world);
            const cols = compareChunks(scene);
            imported = scene;
            modifiedColumns = cols;
            savedColumns = new Set([...scene.chunks.keys()].map(k => {
                        const [x, , z] = k.split(',');
                        return `${x},${z}`;
                    }));
            const w = scene.world;
            $('seed').value = w.seed;
            $('preset').value = w.preset;
            $('generator').value = w.generator;
            syncHeightControls(w.height);
            $('showGenerated').checked = true;
            $('showModified').checked = true;
            $('sceneInfo').textContent = `${name} · ${scene.kind} · ${scene.chunks.size} stored subchunks · ${[...cols.values()].reduce((n, a) => n + a.reduce((x, y) => x + (y > 0), 0), 0)} modified subchunks · ${[...cols.values()].reduce((n, a) => n + a.reduce((x, y) => x + y, 0), 0)} changed voxels`;
            invalidateSceneView();
            jumpToCamera();
            syncSceneButtons();
        } catch (e) {
            if (old)
                SceneCodec.configure(lab, old.world);
            else {
                applySeed();
                lab.mapPreset(+$('preset').value);
            }
            throw e;
        }
    }
    function detachScene() {
        imported = null;
        modifiedColumns.clear();
        savedColumns.clear();
        $('showGenerated').checked = true;
        $('showModified').checked = true;
        $('sceneInfo').textContent = 'Procedural world · no imported scene';
        $('sceneList').value = '';
        applySeed();
        lab.mapPreset(+$('preset').value);
        invalidateSceneView();
        drawAtlas();
        syncSceneButtons();
    }
    function drawSceneOverlay(w, h, x0, z0, x1, z1) {
        if (!imported)
            return;
        const changed = $('showModified').checked,
        generated = $('showGenerated').checked,
        highlight = $('highlightModified').checked;
        for (const k of savedColumns) {
            const counts = modifiedColumns.get(k);
            const [x, z] = k.split(',').map(Number);
            if (x < x0 || x > x1 || z < z0 || z > z1)
                continue;
            const px = w / 2 + (x - cx) * cell,
            py = h / 2 + (z - cz) * cell;
            if (cell < 12 && changed && (!generated || counts)) {
                if (cell >= 8 && savedColumns.size <= 1024 && ['terrain', 'height'].includes($('mode').value))
                    drawSurface(x, z, px, py);
                else {
                    ctx.fillStyle = '#c1a9ee';
                    ctx.fillRect(px, py, Math.max(1, cell), Math.max(1, cell));
                }
            }
            if (highlight && counts) {
                ctx.strokeStyle = '#c1a9ee';
                ctx.lineWidth = Math.min(2, Math.max(1, cell / 8));
                if (cell < 2) {
                    ctx.fillStyle = '#c1a9ee';
                    ctx.fillRect(px, py, Math.max(1, cell), Math.max(1, cell));
                } else
                    ctx.strokeRect(px + .5, py + .5, Math.max(1, cell - 1), Math.max(1, cell - 1));
            }
        }
        if (imported.kind === 'archive' && imported.bounds) {
            const b = imported.bounds;
            ctx.strokeStyle = '#68b8b2';
            ctx.lineWidth = 2;
            ctx.strokeRect(w / 2 + (b.x0 - cx) * cell, h / 2 + (b.z0 - cz) * cell, (b.x1 - b.x0 + 1) * cell, (b.z1 - b.z0 + 1) * cell);
        }
        if ($('showCamera').checked) {
            const c = SceneCodec.camera(imported.world),
            px = w / 2 + (c.x / 8 - cx) * cell,
            py = h / 2 + (c.z / 8 - cz) * cell;
            if (px >= -20 && py >= -20 && px <= w + 20 && py <= h + 20) {
                ctx.strokeStyle = '#ffe08a';
                ctx.fillStyle = '#ffe08a';
                ctx.lineWidth = 2;
                ctx.beginPath();
                ctx.arc(px, py, 4, 0, Math.PI * 2);
                ctx.fill();
                ctx.beginPath();
                ctx.moveTo(px, py);
                ctx.lineTo(px + Math.cos(c.yaw) * 18, py + Math.sin(c.yaw) * 18);
                ctx.stroke();
            }
        }
    }
    async function sceneTask(fn) {
        if (sceneBusy || !lab)
            return;
        sceneBusy = true;
        syncSceneButtons();
        try {
            await fn();
        } catch (e) {
            $('sceneInfo').textContent = 'Scene operation failed: ' + e.message;
        } finally {
            sceneBusy = false;
            syncSceneButtons();
        }
    }
    async function transportLab() {
        return createLab(wasmBytes, SceneCodec.memoryStorage());
    }
    async function currentScene() {
        if (imported)
            return imported;
        const p = +$('preset').value,
        v = +$('generator').value,
        s = +$('seed').value;
        if (!applySeed() || !validPresetVersion(p, v))
            throw Error('Invalid generator configuration');
        // Use the same preset defaults as the current generator and make the map centre the camera location.
        const ground = [8, 12, 15, 5, 13, 9, 12, 5, 11],
        water = [5, 7, 7, 0, 7, 0, 7, 12, 8],
        columns = 31,
        wx = Math.floor(cx * 8),
        wz = Math.floor(cz * 8),
        ox = (Math.floor(wx / 8) - 15) * 8,
        oz = (Math.floor(wz / 8) - 15) * 8;
        const h=worldHeight(), scale=v===9?h/32:1;
        const y = Math.min(h-3, Math.max(2, lab.field(11, wx, wz) + 1, water[p]*scale + 1));
        return {
            kind: 'compact',
            world: {
                seed: v ? s : 0,
                generator: v,
                preset: p,
                height: h,
                columns,
                baseGround: ground[p],
                waterLevel: water[p],
                origin: [ox, oz],
                player: [wx - ox + .5, y, wz - oz + .5, 0, 0]
            },
            settings: SceneCodec.defaults(),
            chunks: new Map()
        };
    }
    async function compactCurrent() {
        return SceneCodec.encode(await currentScene(), await transportLab());
    }
    async function loadSceneValue(input, name) {
        const s = await SceneCodec.decode(input, wasmBytes, createLab);
        attachScene(s, name);
    }
    $('sceneList').onchange = syncSceneButtons;
    $('loadScene').onclick = () => sceneTask(async() => {
        const k = $('sceneList').value;
        if (!k)
            return;
        if (k === workingWorldValue) {
            const legacy = readWorkingWorldLegacy();
            if (!legacy)
                throw Error('No saved Working world in storage');
            const s = await SceneCodec.fromLegacy(legacy, wasmBytes, createLab);
            activeWorkingWorld = true;
            attachScene(s, 'Working world');
            return;
        }
        activeWorkingWorld = false;
        await loadSceneValue(localStorage.getItem(k), k.slice(SceneCodec.KEY.length));
    });
    $('saveScene').onclick = () => sceneTask(async() => {
        if (activeWorkingWorld && !$('sceneList').value) {
            if (!confirm('Overwrite Working world (minespclone:v59:*) with current scene state?'))
                return;
            const sc = await currentScene();
            const legacy = SceneCodec.toLegacy(sc, await transportLab());
            writeWorkingWorldLegacy(legacy);
            sceneRevision++;
            refreshSceneList(workingWorldValue);
            $('sceneInfo').textContent = `Working world synced · ${sc.chunks.size} stored subchunks`;
            return;
        }
        const n = prompt('Scene name:', $('sceneList').value.slice(SceneCodec.KEY.length) || '');
        if (!n || !n.trim())
            return;
        const k = SceneCodec.KEY + n.trim();
        if (localStorage.getItem(k) !== null && !confirm('Overwrite this scene?'))
            return;
        const r = await compactCurrent();
        localStorage.setItem(k, r.code);
        refreshSceneList(k);
        $('sceneInfo').textContent = `Saved ${n.trim()} · ${r.encoding} · ${r.code.length} characters`;
    });
    $('copyScene').onclick = () => sceneTask(async() => {
        const r = await compactCurrent();
        try {
            await navigator.clipboard.writeText(r.code);
            $('sceneInfo').textContent = `Copied ${r.code.length} characters · ${r.encoding}`;
        } catch (e) {
            const d = document.createElement('dialog'),
            a = document.createElement('textarea'),
            b = document.createElement('button');
            a.value = r.code;
            a.style.cssText = 'width:min(75vw,700px);height:45vh';
            b.textContent = 'Close';
            b.onclick = () => d.close();
            d.onclose = () => d.remove();
            d.append(a, b);
            document.body.append(d);
            d.showModal();
            a.select();
        }
    });
    $('importScene').onclick = () => {
        const t = prompt('Paste compact scene code or legacy JSON:');
        if (t !== null)
            sceneTask(() => loadSceneValue(t, 'Imported scene'));
    };
    $('importFile').onclick = () => $('sceneFile').click();
    $('sceneFile').onchange = () => {
        const f = $('sceneFile').files[0];
        $('sceneFile').value = '';
        if (f)
            sceneTask(async() => {
                if (f.size > 32 * 1024 * 1024)
                    throw Error('Scene file is too large');
                await loadSceneValue(await f.arrayBuffer(), f.name);
            });
    };
    $('exportArchive').onclick = () => sceneTask(async() => {
        const b = selection || (locked && bounds(locked, locked));
        if (!b)
            throw Error('Select a rectangular region first');
        const n = SceneCodec.validateBounds(b,worldHeight());
        if (!confirm(`Export ${n} full subchunks (all ${worldHeight()} Y blocks)?`))
            return;
        const r = await SceneCodec.encode(await currentScene(), await transportLab(), {
            archive: b
        });
        SceneCodec.downloadArchive(r, 'minespclone-map');
        $('sceneInfo').textContent = `Exported ${r.count} subchunks · ${r.bytes.length + 4} bytes`;
    });
    $('deleteScene').onclick = () => {
        const k = $('sceneList').value;
        if (k && confirm('Delete ' + k.slice(SceneCodec.KEY.length) + '?')) {
            localStorage.removeItem(k);
            refreshSceneList('');
        }
    };
    $('clearScene').onclick = detachScene;
    $('jumpCamera').onclick = jumpToCamera;
    for (const id of['showGenerated', 'showModified'])
        $(id).onchange = invalidateSceneView;
    for (const id of['highlightModified', 'showCamera'])
        $(id).onchange = requestDraw;
    window.addEventListener('storage', e => {
        if (e.key === null || e.key.startsWith(SceneCodec.KEY) || e.key.startsWith(workingWorldPrefix) || e.key === prefsStorageKey) {
            refreshSceneList();
        }
    });
    function clampVolPan(cv) {
        if (!volData)
            return;
        const { H, W: VX, D: VZ } = volData;
        const W = cv.width || 300;
        const T = cv.height || 300;
        const dprScale = W / (cv.clientWidth || W);
        const scale = Math.min(20, 205 / (Math.max(H, VX, VZ) + Math.min(VX, VZ) * .55)) * volumeZoom / 100 * W / 300;
        const maxPx = (VX / 2) * scale / dprScale;
        const maxPy = (H / 2 + (VZ / 2) * Math.abs(Math.sin(pitch))) * scale / dprScale;
        volPan[0] = Math.max(-maxPx, Math.min(maxPx, volPan[0]));
        volPan[1] = Math.max(-maxPy, Math.min(maxPy, volPan[1]));
    }
	const volDragMode = $('volDragMode');
	if (volDragMode) {
	  Object.defineProperty(volDragMode, 'value', {
		get: () => volDragMode.dataset.value || 'orbit',
		set: v => {
		  volDragMode.dataset.value = v;
		  for (const btn of volDragMode.querySelectorAll('.segBtn')) {
			const on = btn.dataset.mode === v;
			btn.classList.toggle('active', on);
			btn.setAttribute('aria-pressed', String(on));
		  }
		}
	  });
	  for (const btn of volDragMode.querySelectorAll('.segBtn')) {
		btn.addEventListener('click', () => {
		  volDragMode.value = btn.dataset.mode;
		});
	  }
	}
    for (const vc of[$('volume3d'), $('volumeGL')]) {
        vc.onpointerdown = e => {
            if (e.button !== 0 && e.button !== 1 && e.button !== 2)
                return;
            e.preventDefault();
            const mode = ( e.button === 0 ) ? 
				( volDragMode?.value ) : (
				( e.button === 2 ) ? 'orbit' : 'pan' )
            volDrag = {
                x: e.clientX,
                y: e.clientY,
                mode,
                id: e.pointerId
            };
            vc.setPointerCapture(e.pointerId);
        };
        vc.onpointermove = e => {
            if (!volDrag || volDrag.id !== e.pointerId)
                return;
            const dx = e.clientX - volDrag.x,
            dy = e.clientY - volDrag.y;
            volDrag.x = e.clientX;
            volDrag.y = e.clientY;
            if (volDrag.mode === 'pan') {
                volPan[0] += dx;
                volPan[1] += dy;
                clampVolPan(vc);
            } else {
                yaw -= dx * .012;
                pitch = Math.max(-1.45, Math.min(1.45, pitch + dy * .012));
            }
            renderVolume();
        };
        vc.onpointerup = vc.onpointercancel = e => {
            if (volDrag && volDrag.id === e.pointerId)
                volDrag = null;
        };
        vc.addEventListener('wheel', e => {
            e.preventDefault();
            if (!e.deltaY)
                return;
            const z = $('volZoom');
            const oldZoom = volumeZoom;
            const nextZoom = Math.max(25, Math.min(10000, Math.round(oldZoom * (e.deltaY < 0 ? 1.2 : 1 / 1.2))));
            if (nextZoom === oldZoom)
                return;

            const rect = vc.getBoundingClientRect();
            const px = e.clientX - rect.left;
            const py = e.clientY - rect.top;
            const ratio = nextZoom / oldZoom;

            volPan[0] = (rect.width / 2 + volPan[0] - px) * ratio + px - rect.width / 2;
            volPan[1] = (rect.height / 2 + volPan[1] - py) * ratio + py - rect.height / 2;
            volumeZoom = nextZoom;
            z.value = Math.min(180, volumeZoom);
            clampVolPan(vc);
            renderVolume();
        }, {
            passive: false
        });
        vc.addEventListener('contextmenu', e => e.preventDefault());
    }
	function resetVolView() {
	  volPan[0] = 0;
	  volPan[1] = 0;
	  volumeZoom = 100;
	  yaw = .7 + Math.PI;
	  pitch = .5;
	  const z = $('volZoom');
	  if (z) z.value = Math.min(180, volumeZoom);
	  renderVolume();
	}

	$('resetVolPan').onclick = resetVolView;
	for (const vc of [$('volume3d'), $('volumeGL')]) {
	  vc.addEventListener('dblclick', resetVolView);
	}
	const sliceTarget = $('slice').closest('.slicePanel, .sliceBox') || $('slice');
	sliceTarget.addEventListener('wheel', e => {
		e.preventDefault();
		const delta = Math.abs(e.deltaY) >= Math.abs(e.deltaX) ? e.deltaY : e.deltaX;
		if (!delta) return;
		const sl = $('sliceY');
		const step = e.shiftKey ? 4 : 1;
		const dir = delta < 0 ? step : -step;
		const k = Math.max(0, Math.min(+sl.max, +sl.value + dir));
		if (k !== +sl.value) {
			sl.value = k;
			$('sliceIndex').textContent = k;
			sl.oninput();
		}
	}, { passive: false });
    (async() => {
        try {
            wasmBytes = await(await fetch('engine.wasm')).arrayBuffer();
            lab = await createLab(wasmBytes, SceneCodec.memoryStorage());
            syncHeightControls(worldHeight());
            applySeed();
            lab.mapPreset(+$('preset').value);
            refreshSceneList('');
            centerSelection(5);
            drawAtlas();
            requestDraw();
        } catch (e) {
            $('status').textContent = String(e)
        }
    })();
})();