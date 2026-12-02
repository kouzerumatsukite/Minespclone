// Offline WebGL 1 surface renderer. Build geometry once per volume/cut; orbit only updates uniforms.
function createVolumeGL(canvas, palette) {
    const gl = canvas.getContext('webgl', {
        alpha: false,
        antialias: true
    });
    if (!gl || typeof gl.createShader !== 'function')
        throw Error('WebGL context unavailable');
    const vs = `
		attribute vec3 pos;
		attribute vec3 color;
		attribute vec2 uv;
		uniform vec3 center;
		uniform vec4 rot;
		uniform vec3 scale;
		uniform vec2 pan;
		varying vec3 c;
		varying vec2 t;
		void main() {
		    vec3 p = pos - center;
		    float u = p.x * rot.x - p.z * rot.y;
		    float d = p.x * rot.y + p.z * rot.x;
		    gl_Position = vec4(-u * scale.x + pan.x, (p.y * rot.z + d * rot.w) * scale.y + pan.y, (d * rot.z - p.y * rot.w) * scale.z, 1.);
		    c = color;
		    t = uv;
		}
	`;
    const fs = `
		precision mediump float;
		varying vec3 c;
		varying vec2 t;
		uniform float grid;
		uniform float alpha;
		void main() {
			float e = min(min(t.x, 1.-t.x), min(t.y, 1.-t.y));
			gl_FragColor = vec4(c * (1.-grid * .22 * (1.-smoothstep(.015, .07, e))), alpha);
		}
	`;
    function shader(type, src) {
        const s = gl.createShader(type);
        gl.shaderSource(s, src);
        gl.compileShader(s);
        if (!gl.getShaderParameter(s, gl.COMPILE_STATUS))
            throw Error(gl.getShaderInfoLog(s));
        return s;
    }
    const program = gl.createProgram();
    gl.attachShader(program, shader(gl.VERTEX_SHADER, vs));
    gl.attachShader(program, shader(gl.FRAGMENT_SHADER, fs));
    gl.linkProgram(program);
    if (!gl.getProgramParameter(program, gl.LINK_STATUS))
        throw Error(gl.getProgramInfoLog(program));
    gl.useProgram(program);
    const attrs = ['pos', 'color', 'uv'].map(n => gl.getAttribLocation(program, n)),
    uni = Object.fromEntries(['center', 'rot', 'scale', 'pan', 'grid', 'alpha'].map(n => [n, gl.getUniformLocation(program, n)]));
    const mesh = gl.createBuffer(),
    plane = gl.createBuffer();
    let lastIds = null,
    lastCut = '',
    count = 0;
    const defs = [[[0, 1, 0], [[0, 1, 0], [1, 1, 0], [1, 1, 1], [0, 1, 1]], 1], [[0, -1, 0], [[0, 0, 0], [0, 0, 1], [1, 0, 1], [1, 0, 0]], .55], [[1, 0, 0], [[1, 0, 0], [1, 0, 1], [1, 1, 1], [1, 1, 0]], .78], [[-1, 0, 0], [[0, 0, 0], [0, 1, 0], [0, 1, 1], [0, 0, 1]], .78], [[0, 0, 1], [[0, 0, 1], [0, 1, 1], [1, 1, 1], [1, 0, 1]], .9], [[0, 0, -1], [[0, 0, 0], [1, 0, 0], [1, 1, 0], [0, 1, 0]], .9]];
    const rgb = palette.map(s => [1, 3, 5].map(i => parseInt(s.slice(i, i + 2), 16) / 255));
    function bind(buffer) {
        gl.bindBuffer(gl.ARRAY_BUFFER, buffer);
        for (let i = 0; i < 3; i++) {
            gl.enableVertexAttribArray(attrs[i]);
            gl.vertexAttribPointer(attrs[i], i === 2 ? 2 : 3, gl.FLOAT, false, 32, [0, 12, 24][i]);
        }
    }
    const order = [0, 1, 2, 0, 2, 3],
    uvs = [[0, 0], [1, 0], [1, 1], [0, 1]];
    function quad(out, p, c) {
        for (const j of order)
            out.push(...p[j], ...c, ...uvs[j]);
    }
    const shaded = rgb.map(c => defs.map(d => c.map(v => v * d[2])));
    function builder() {
        let a = new Float32Array(65536),
        n = 0;
        return {
            face(x, y, z, p, c) {
                if (n + 48 > a.length) {
                    const b = new Float32Array(a.length * 2);
                    b.set(a);
                    a = b;
                }
                for (const j of order) {
                    const q = p[j],
                    t = uvs[j];
                    a[n++] = x + q[0];
                    a[n++] = y + q[1];
                    a[n++] = z + q[2];
                    a[n++] = c[0];
                    a[n++] = c[1];
                    a[n++] = c[2];
                    a[n++] = t[0];
                    a[n++] = t[1];
                }
            },
            data() {
                return a.subarray(0, n);
            }
        };
    }
    function build(v, cut) {
        const { ids, W, H, D, axis, k } = v;
        function at(x, y, z) {
            if (x < 0 || x >= W || y < 0 || y >= H || z < 0 || z >= D)
                return 0;
            const t = axis === 'X' ? x : axis === 'Y' ? y : z;
            if (cut === 'low' && t > k || cut === 'high' && t < k || cut === 'plane' && t !== k)
                return 0;
            return ids[(y * D + z) * W + x];
        }
        const out = builder();
        for (let y = 0; y < H; y++)
            for (let z = 0; z < D; z++)
                for (let x = 0; x < W; x++) {
                    const id = at(x, y, z);
                    if (!id)
                        continue;
                    for (let i = 0; i < 6; i++) {
                        const [n, p] = defs[i];
                        if (!at(x + n[0], y + n[1], z + n[2]))
                            out.face(x, y, z, p, shaded[id][i]);
                    }
                }
        const data = out.data();
        count = data.length / 8;
        gl.bindBuffer(gl.ARRAY_BUFFER, mesh);
        gl.bufferData(gl.ARRAY_BUFFER, data, gl.STATIC_DRAW);
    }
    return {
        get faceCount() {
            return count / 6
        },
        render(v, o) {
            const { W, H, D, axis, k } = v,
            key = o.cut === 'none' ? 'none' : `${o.cut}:${axis}:${k}`;
            if (lastIds !== v.ids || lastCut !== key) {
                build(v, o.cut);
                lastIds = v.ids;
                lastCut = key;
            }
            const w = Math.max(1, Math.round(canvas.clientWidth * (window.devicePixelRatio || 1))),
            h = Math.max(1, Math.round(canvas.clientHeight * (window.devicePixelRatio || 1)));
            if (canvas.width !== w || canvas.height !== h) {
                canvas.width = w;
                canvas.height = h;
            }
            gl.viewport(0, 0, w, h);
            gl.clearColor(.063, .106, .149, 1);
            gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
            gl.enable(gl.DEPTH_TEST);
            gl.disable(gl.BLEND);
            gl.uniform3f(uni.center, W / 2, H / 2, D / 2);
            gl.uniform4f(uni.rot, Math.cos(o.yaw), Math.sin(o.yaw), Math.cos(o.pitch), Math.sin(o.pitch));
            const s = Math.min(20, 205 / (Math.max(W, H, D) + Math.min(W, D) * .55)) * o.zoom * Math.min(w, h) / 300;
            gl.uniform3f(uni.scale, 2 * s / w, 2 * s / h, 1 / (W + H + D));
			const cw = canvas.clientWidth || 1, ch = canvas.clientHeight || 1;
			gl.uniform3f(uni.scale, 2 * s / w, 2 * s / h, 1 / (W + H + D));
			gl.uniform2f(uni.pan, 2 * (o.panX || 0) / cw, -2 * (o.panY || 0) / ch);
			gl.uniform1f(uni.grid, o.grid ? 1 : 0);
			gl.uniform1f(uni.alpha, 1);
			bind(mesh);
			gl.drawArrays(gl.TRIANGLES, 0, count);
            if (o.highlight) {
                const n = k + .5,
                p = axis === 'Y' ? [[0, n, 0], [W, n, 0], [W, n, D], [0, n, D]] : axis === 'X' ? [[n, 0, 0], [n, H, 0], [n, H, D], [n, 0, D]] : [[0, 0, n], [W, 0, n], [W, H, n], [0, H, n]],
                a = [];
                quad(a, p, [.22, .74, .97]);
                gl.bindBuffer(gl.ARRAY_BUFFER, plane);
                gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(a), gl.DYNAMIC_DRAW);
                bind(plane);
                gl.disable(gl.DEPTH_TEST);
                gl.enable(gl.BLEND);
                gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
                gl.uniform1f(uni.grid, 0);
                gl.uniform1f(uni.alpha, .25);
                gl.drawArrays(gl.TRIANGLES, 0, 6);
                gl.disable(gl.BLEND);
            }
        }
    };
}