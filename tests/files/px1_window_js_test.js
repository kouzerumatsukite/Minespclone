// V63dg: the /files page's JS PX1 decoder reads a stream whose header announces any window (written by
// tests/cpp/px1_codec_test.cpp; V63do: both op layouts), and refuses an unsupported window and a version 2 stream.
//   node tests/files/px1_window_js_test.js px1 txt
const fs = require('fs'), vm = require('vm'), path = require('path');
const hdr = fs.readFileSync(path.join(__dirname, '../../firmware/minespclone/src/net/device_files.h'), 'utf8');
const html = /R"FILES\(([\s\S]*)\)FILES";/.exec(hdr)[1], script = /<script>([\s\S]*)<\/script>/.exec(html)[1];
const a = script.indexOf('const PX1_MAGIC'), b = script.indexOf('function px1Encode');
const ctx = {}; vm.createContext(ctx); vm.runInContext(script.slice(a, b) + ';this.D=px1Decode;this.C=PX1Dec', ctx);
const p = new Uint8Array(fs.readFileSync(process.argv[2])), t = new Uint8Array(fs.readFileSync(process.argv[3]));
let fails = 0;
const out = ctx.D(p);
const win = 1 << p[5];
if (out.length !== t.length || !out.every((v, i) => v === t[i])) { console.log(`FAIL: ${win} B window stream decodes differently`); ++fails; }
const bad = p.slice(); bad[5] = 12;
try { ctx.D(bad); console.log('FAIL: window 2^12 accepted'); ++fails; } catch (e) { /* refused, as it should be */ }
const old = p.slice(); old[4] = 2;
try { ctx.D(old); console.log('FAIL: version 2 stream accepted'); ++fails; } catch (e) { if (!/before V63do/.test(e.message)) { console.log('FAIL: version 2 message: ' + e.message); ++fails; } }
console.log(fails ? '[PX1-JS] FAIL' : `[PX1-JS] ok (${win} B window, ${p.length} B -> ${out.length} B)`);
process.exit(fails ? 1 : 0);
