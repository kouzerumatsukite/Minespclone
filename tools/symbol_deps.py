#!/usr/bin/env python3
"""Symbol dependency explorer (engine experiment 2, first step).

Indexes the functions and variables of one real build configuration from Clang's AST and answers
"what does this symbol use?" (forward) and "what uses it?" (reverse). Symbols are identified by
Clang's USR plus their qualified name and source location, not by spelling alone, so overloads and
shadowed locals stay apart.

Edges recorded inside a function body:
  call        a direct call to a function, method, constructor or operator
  read        a variable read
  write       a variable assigned, incremented or decremented (compound assignment is read + write)
  address     a variable or function whose address is taken, or a variable bound to a non-const
              reference argument (it may be written through the pointer; not resolved further)
  macro       a macro expanded inside the function (its expansion is in the AST, its name is kept)
Unresolved, reported rather than guessed:
  indirect    a call through a function pointer, member pointer or other expression
  skipped     a preprocessor branch excluded in this configuration (#if / #ifdef not taken)

Only symbols declared in the repository are indexed; calls into system or SDK headers become
edges to an "external" node. Templates are indexed once, at their pattern.

Needs libclang's Python bindings: `pip install libclang` (bundles libclang), or the
distribution's python3-clang package. Usage:

  python3 tools/symbol_deps.py index --config wasm -o /tmp/deps.json
  python3 tools/symbol_deps.py query /tmp/deps.json worldGetVoxel --used-by --depth 3
  python3 tools/symbol_deps.py query /tmp/deps.json engineRenderViewport --uses --depth 2 --globals
  python3 tools/symbol_deps.py index --source FILE.cpp -o out.json -- <compiler args>

  python3 tools/symbol_deps.py tree            writes docs/MAP-TREE.md (device, wasm, nosdk8266), which
                                               docs/MAP.md (tools/gen_code_map.py) points into

Configurations (`--config`) mirror a real build: `device` is tools/ui_capture.sh (the whole device
app on the host Arduino mock), `wasm` is scripts/build-wasm.sh (Render Lab engine.wasm), `nosdk8266` the
bare-metal ESP8266 build read with the host target, `native` the desktop smoke build. `#if` branches
that a configuration doesn't take are reported as skipped, not indexed. Other
builds can be given as --source plus the arguments after `--`.
"""
import argparse
import ctypes
import json
import os
import sys
from collections import defaultdict, deque

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))

CONFIGS = {
    'wasm': {
        'source': 'engine/simulator.cpp',
        'args': ['--target=wasm32', '-std=c++11', '-O3', '-nostdlib', '-fno-exceptions', '-fno-rtti',
                 '-fno-builtin'],
        'note': 'scripts/build-wasm.sh: Render Lab engine.wasm (freestanding clang)',
    },
    'device': {
        'source': 'tools/ui_capture.cpp',
        'args': ['-std=gnu++17', '-Itests/ui/mock', '-I.'],
        'note': 'tools/ui_capture.sh: the whole device app (menus, UI, session, engine) on the host Arduino mock',
    },
    'nosdk8266': {
        'source': 'platforms/nosdk8266/main.cpp',
        # platforms/nosdk8266/build-nosdk.sh's defines and include paths. Clang has no Xtensa target here, so
        # the host target stands in: the ESP8266 #if branches are taken, but Xtensa register names in inline asm
        # and 32-bit pointer casts don't parse. Those statements are listed as known errors; the rest of each
        # function is indexed.
        'args': ['-std=gnu++17', '-fno-exceptions', '-fno-rtti', '-fno-builtin', '-DMAIN_MHZ=160', '-DFLASH_MHZ=80',
                 '-DMINESPCLONE_NOSDK=1', '-DMINESPCLONE_IRAM_TIER=3', '-Iplatforms/nosdk8266/shim',
                 '-Ifirmware/minespclone'],
        'known_errors': ["unknown register name 'a", 'cast from pointer to smaller type'],
        'note': 'platforms/nosdk8266/build-nosdk.sh: the bare-metal ESP8266 firmware, read with the host target',
    },
    'native': {
        'source': 'desktop/native_smoke.cpp',
        'args': ['-std=gnu++17', '-O1', '-I.', '-Idesktop', '-Ifirmware/minespclone'],
        'note': 'desktop/native_smoke.cpp with the host compiler, as the host tests build it',
    },
}


def _cindex():
    try:
        import clang.cindex as ci
    except ImportError:
        sys.exit('symbol_deps: libclang Python bindings not found; run `pip install libclang`')
    return ci


def _in_repo(path):
    if not path:
        return False
    p = os.path.abspath(path)
    return p.startswith(ROOT + os.sep)


def _rel(path):
    return os.path.relpath(os.path.abspath(path), ROOT) if path else None


def _qualname(cur):
    parts = []
    c = cur
    ci = _cindex()
    K = ci.CursorKind
    while c is not None and c.kind != K.TRANSLATION_UNIT:
        if c.spelling:
            parts.append(c.spelling)
        elif c.kind in (K.NAMESPACE,):
            parts.append('(anonymous namespace)')
        c = c.semantic_parent
    return '::'.join(reversed(parts))


def _skipped_ranges(tu, ci):
    """Preprocessor ranges excluded in this configuration (#if branches not taken)."""
    lib = ci.conf.lib

    class SourceRangeList(ctypes.Structure):
        _fields_ = [('count', ctypes.c_uint), ('ranges', ctypes.POINTER(ci.SourceRange))]
    try:
        fn = lib.clang_getAllSkippedRanges
    except AttributeError:
        return []
    fn.argtypes = [ctypes.c_void_p]
    fn.restype = ctypes.POINTER(SourceRangeList)
    dispose = lib.clang_disposeSourceRangeList
    dispose.argtypes = [ctypes.POINTER(SourceRangeList)]
    lst = fn(tu.obj if hasattr(tu, 'obj') else tu._as_parameter_)
    out = []
    for i in range(lst.contents.count):
        r = lst.contents.ranges[i]
        f = r.start.file
        if f is None or not _in_repo(f.name):
            continue
        out.append({'file': _rel(f.name), 'line': r.start.line, 'end_line': r.end.line})
    dispose(lst)
    return out


class Indexer:
    def __init__(self, ci):
        self.ci = ci
        K = ci.CursorKind
        self.K = K
        self.FUNC_KINDS = {K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR, K.FUNCTION_TEMPLATE,
                           K.CONVERSION_FUNCTION}
        self.VAR_KINDS = {K.VAR_DECL, K.PARM_DECL, K.FIELD_DECL}
        self.symbols = {}
        self.edges = []
        self.unresolved = []
        self._edge_seen = set()

    def symbol(self, cur):
        """Register cur (a declaration) and return its id, or None for symbols outside the repo."""
        cur = cur.canonical if cur.kind != self.K.PARM_DECL else cur
        if cur.kind in self.FUNC_KINDS:
            # A call to renderPlaneSweepAoS<true,1> names a specialization; index it at its template.
            tmpl = self.ci.conf.lib.clang_getSpecializedCursorTemplate(cur)
            if tmpl is not None and not tmpl.kind.is_invalid() and tmpl != cur:
                cur = tmpl.canonical
        usr = cur.get_usr()
        loc = cur.location
        path = loc.file.name if loc.file else None
        if not _in_repo(path):
            name = cur.spelling or '?'
            sid = 'external:' + (usr or name)
            if sid not in self.symbols:
                self.symbols[sid] = {'name': name, 'qualname': _qualname(cur), 'kind': 'external',
                                     'file': _rel(path) if path else None, 'line': loc.line}
            return sid
        K = self.K
        if cur.kind in self.FUNC_KINDS:
            kind = 'function'
        elif cur.kind == K.FIELD_DECL:
            kind = 'field'
        elif cur.kind == K.PARM_DECL:
            kind = 'parameter'
        elif cur.kind == K.VAR_DECL:
            parent = cur.semantic_parent
            local = parent is not None and parent.kind in self.FUNC_KINDS | {K.LAMBDA_EXPR}
            kind = 'local' if local else 'global'
            t = cur.type
            while t.kind in (self.ci.TypeKind.CONSTANTARRAY, self.ci.TypeKind.INCOMPLETEARRAY):
                t = t.element_type
            if kind == 'global' and t.is_const_qualified():
                kind = 'constant'   # constexpr / const tables: reads are not dependencies worth listing
        else:
            kind = cur.kind.name.lower()
        # Locals and parameters have empty or shared USRs in some cases: key them by location too.
        sid = usr or ''
        if kind in ('local', 'parameter') or not sid:
            sid = '%s@%s:%d:%d' % (usr or cur.spelling, _rel(path), loc.line, loc.column)
        if sid not in self.symbols:
            self.symbols[sid] = {'name': cur.spelling, 'qualname': _qualname(cur), 'kind': kind,
                                 'file': _rel(path), 'line': loc.line, 'definition': None}
        return sid

    def note_definition(self, cur, sid):
        loc = cur.location
        if loc.file and cur.is_definition():
            self.symbols[sid]['definition'] = '%s:%d' % (_rel(loc.file.name), loc.line)

    def edge(self, src, dst, kind, cur):
        loc = cur.location
        key = (src, dst, kind)
        if key in self._edge_seen:
            return
        self._edge_seen.add(key)
        self.edges.append({'from': src, 'to': dst, 'kind': kind,
                           'at': '%s:%d' % (_rel(loc.file.name), loc.line) if loc.file else None})

    def _is_lambda_call(self, ref):
        return ref is not None and ref.kind == self.K.CXX_METHOD and ref.semantic_parent is not None and \
            ref.semantic_parent.kind == self.K.CLASS_DECL and not ref.semantic_parent.spelling or \
            (ref is not None and ref.spelling == 'operator()' and 'lambda' in (ref.semantic_parent.type.spelling
                                                                               if ref.semantic_parent else ''))

    def _is_lambda_var(self, ref):
        return 'lambda' in ref.type.spelling or any(c.kind == self.K.LAMBDA_EXPR for c in ref.walk_preorder())

    def _is_callee(self, ch, parents):
        """True when ch names the function a CALL_EXPR calls (through implicit casts and parentheses)."""
        K = self.K
        node = ch
        for p in reversed(parents):
            if p.kind in (K.UNEXPOSED_EXPR, K.PAREN_EXPR):
                node = p
                continue
            if p.kind == K.CALL_EXPR:
                first = next(iter(p.get_children()), None)
                return first is not None and first.hash == node.hash
            return False
        return False

    def operator_token(self, cur, lhs):
        end = lhs.extent.end.offset
        for t in cur.get_tokens():
            if t.extent.start.offset >= end:
                return t.spelling
        return None

    def ref_kind(self, ref_cur, parents):
        """read / write / address for a DECL_REF_EXPR or MEMBER_REF_EXPR, from its nearest real parent."""
        K = self.K
        child = ref_cur
        for p in reversed(parents):
            if p.kind in (K.UNEXPOSED_EXPR, K.PAREN_EXPR, K.MEMBER_REF_EXPR, K.ARRAY_SUBSCRIPT_EXPR) and \
               not (p.kind == K.ARRAY_SUBSCRIPT_EXPR and list(p.get_children())[1:2] and
                    list(p.get_children())[1].hash == child.hash):
                child = p
                continue
            if p.kind == K.BINARY_OPERATOR:
                kids = list(p.get_children())
                if kids and kids[0].hash == child.hash:
                    if self.operator_token(p, kids[0]) == '=':
                        return ['write']
                return ['read']
            if p.kind == K.COMPOUND_ASSIGNMENT_OPERATOR:
                kids = list(p.get_children())
                if kids and kids[0].hash == child.hash:
                    return ['read', 'write']
                return ['read']
            if p.kind == K.UNARY_OPERATOR:
                toks = [t.spelling for t in p.get_tokens()]
                if toks and (toks[0] in ('++', '--') or toks[-1] in ('++', '--')):
                    return ['read', 'write']
                if toks and toks[0] == '&':
                    return ['address']
                return ['read']
            return ['read']
        return ['read']

    def walk_body(self, fn_sid, cur, parents):
        K = self.K
        for ch in cur.get_children():
            k = ch.kind
            if k == K.CALL_EXPR:
                ref = ch.referenced
                kids = list(ch.get_children())
                callee = kids[0] if kids else None
                while callee is not None and callee.kind in (K.UNEXPOSED_EXPR, K.PAREN_EXPR):
                    inner = next(iter(callee.get_children()), None)
                    if inner is None:
                        break
                    callee = inner
                at = '%s:%d' % (_rel(ch.location.file.name), ch.location.line) if ch.location.file else None
                if ref is not None and ref.kind in self.FUNC_KINDS and not self._is_lambda_call(ref):
                    self.edge(fn_sid, self.symbol(ref), 'call', ch)
                elif self._is_lambda_call(ref) or (callee is not None and callee.kind == K.LAMBDA_EXPR) or \
                        (ref is not None and ref.kind in self.VAR_KINDS and self._is_lambda_var(ref)):
                    pass   # a lambda's body is walked as part of the enclosing function
                elif ref is not None and ref.kind in self.VAR_KINDS:
                    vid = self.symbol(ref)
                    self.edge(fn_sid, vid, 'read', ch)
                    self.unresolved.append({'from': fn_sid, 'kind': 'indirect call',
                                            'via': self.symbols[vid]['qualname'], 'at': at})
                elif ref is None and callee is not None and callee.kind not in (K.TYPE_REF,) and kids:
                    via = ' '.join(t.spelling for t in callee.get_tokens())[:60]
                    # A member or overloaded name that Clang leaves unresolved is a template-dependent call
                    # (resolved per instantiation), not a function pointer.
                    dep = callee.kind in (K.MEMBER_REF_EXPR, K.OVERLOADED_DECL_REF, K.DECL_REF_EXPR)
                    if via:
                        self.unresolved.append({'from': fn_sid, 'kind': 'template call' if dep else 'indirect call',
                                                'via': via, 'at': at})
            elif k in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR):
                ref = ch.referenced
                if ref is not None and ref.kind in self.VAR_KINDS:
                    for kind in self.ref_kind(ch, parents):
                        self.edge(fn_sid, self.symbol(ref), kind, ch)
                elif ref is not None and ref.kind in self.FUNC_KINDS and not self._is_callee(ch, parents):
                    self.edge(fn_sid, self.symbol(ref), 'address', ch)
            elif k == K.VAR_DECL:
                sid = self.symbol(ch)
                self.note_definition(ch, sid)
                self.symbols[sid]['scope'] = fn_sid
            elif k == K.MACRO_INSTANTIATION:
                pass
            parents.append(ch)
            self.walk_body(fn_sid, ch, parents)
            parents.pop()

    def index_tu(self, tu):
        K = self.K
        bodies = 0
        # Macro expansions are top-level children of the TU (with a detailed preprocessing record);
        # attribute each to the function whose extent contains it.
        macro_uses = defaultdict(list)
        for cur in tu.cursor.get_children():
            if cur.kind == K.MACRO_INSTANTIATION and cur.location.file and _in_repo(cur.location.file.name):
                macro_uses[os.path.abspath(cur.location.file.name)].append(
                    (cur.extent.start.offset, cur.spelling, cur.location.line))
        for f in macro_uses:
            macro_uses[f].sort()

        def visit(cur):
            nonlocal bodies
            for ch in cur.get_children():
                k = ch.kind
                loc = ch.location
                if loc.file and not _in_repo(loc.file.name):
                    continue
                if k in (K.NAMESPACE, K.CLASS_DECL, K.STRUCT_DECL, K.UNION_DECL, K.CLASS_TEMPLATE,
                         K.LINKAGE_SPEC, K.UNEXPOSED_DECL):
                    visit(ch)
                elif k in self.FUNC_KINDS:
                    sid = self.symbol(ch)
                    if ch.is_definition():
                        self.note_definition(ch, sid)
                        bodies += 1
                        for p in ch.get_children():
                            if p.kind == K.PARM_DECL and p.spelling:
                                psid = self.symbol(p)
                                self.symbols[psid]['scope'] = sid
                        self.walk_body(sid, ch, [])
                        fpath = os.path.abspath(loc.file.name)
                        a, b = ch.extent.start.offset, ch.extent.end.offset
                        for off, name, line in macro_uses.get(fpath, ()):
                            if a <= off <= b:
                                mid = 'macro:' + name
                                self.symbols.setdefault(mid, {'name': name, 'qualname': name, 'kind': 'macro',
                                                              'file': None, 'line': None})
                                key = (sid, mid, 'macro')
                                if key not in self._edge_seen:
                                    self._edge_seen.add(key)
                                    self.edges.append({'from': sid, 'to': mid, 'kind': 'macro',
                                                       'at': '%s:%d' % (_rel(fpath), line)})
                elif k in (K.VAR_DECL, K.FIELD_DECL):
                    sid = self.symbol(ch)
                    self.note_definition(ch, sid)
                    # Initialisers of globals can call functions or read globals.
                    self.walk_body(sid, ch, [])
        visit(tu.cursor)
        return bodies


def _libclang_major():
    """Major version of the libclang the bindings load (the pip wheel's version, else the library's own)."""
    try:
        import importlib.metadata
        return int(importlib.metadata.version('libclang').split('.')[0])
    except Exception:
        pass
    try:
        ci = _cindex()
        lib = ci.conf.lib
        fn = lib.clang_getClangVersion
        fn.restype = ci._CXString
        text = ci._CXString.from_result(fn())
        return int(text.split('version')[1].split('.')[0])
    except Exception:
        return None


def _resource_dir_args():
    """The pip libclang wheel has no compiler headers (stdint.h, stddef.h); borrow an installed clang's.

    The headers must come from the same major version as libclang: a newer clang's stdint.h uses builtin
    macros an older libclang doesn't define (V64df's merge run: libclang 18 with clang 21 headers failed)."""
    import glob
    import shutil
    import subprocess
    major = _libclang_major()
    found = []
    exes = (['clang-%d' % major, '/usr/lib/llvm-%d/bin/clang' % major] if major else []) + \
        ['clang', 'clang++'] + ['clang-%d' % v for v in range(30, 13, -1)]
    for exe in exes:
        if not (shutil.which(exe) or os.path.isfile(exe)):
            continue
        try:
            d = subprocess.run([exe, '-print-resource-dir'], capture_output=True, text=True, timeout=20).stdout.strip()
        except (OSError, subprocess.SubprocessError):
            continue
        if d and os.path.isdir(os.path.join(d, 'include')):
            found.append(d)
    if major:
        found += glob.glob('/usr/lib/llvm-%d/lib/clang/*' % major)
        for d in found:
            if os.path.basename(os.path.normpath(d)).split('.')[0] == str(major) and os.path.isdir(os.path.join(d, 'include')):
                return ['-resource-dir', d]
        if found:
            sys.stderr.write('symbol_deps: no clang %d headers found (libclang is %d); using %s, which may not parse. '
                             'Install clang-%d.\n' % (major, major, found[0], major))
    return ['-resource-dir', found[0]] if found else []


def build_index(source, args, config_note):
    ci = _cindex()
    if '-resource-dir' not in args:
        args = args + _resource_dir_args()
    index = ci.Index.create()
    src = os.path.join(ROOT, source) if not os.path.isabs(source) else source
    opts = (ci.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD |
            ci.TranslationUnit.PARSE_SKIP_FUNCTION_BODIES * 0)
    # Relative -I paths make Clang report relative file names; resolve them all against the repo root.
    cwd = os.getcwd()
    os.chdir(ROOT)
    try:
        return _index_parsed(ci, index.parse(src, args=args, options=opts), src, args, config_note)
    finally:
        os.chdir(cwd)


def _index_parsed(ci, tu, src, args, config_note):
    diags = [{'severity': d.severity, 'text': d.spelling,
              'at': '%s:%d' % (_rel(d.location.file.name), d.location.line) if d.location.file else None}
             for d in tu.diagnostics if d.severity >= 3]
    ix = Indexer(ci)
    bodies = ix.index_tu(tu)
    skipped = _skipped_ranges(tu, ci)
    return {
        'format': 1,
        'config': {'source': _rel(src), 'args': args, 'note': config_note},
        'counts': {'functions_with_bodies': bodies, 'symbols': len(ix.symbols), 'edges': len(ix.edges),
                   'unresolved': sum(1 for u in ix.unresolved if u['kind'] == 'indirect call'),
                   'template_calls': sum(1 for u in ix.unresolved if u['kind'] == 'template call'), 'skipped_ranges': len(skipped), 'errors': len(diags)},
        'errors': diags[:50],
        'symbols': ix.symbols,
        'edges': ix.edges,
        'unresolved': ix.unresolved,
        'skipped_ranges': skipped,
    }


# ---- queries ------------------------------------------------------------------------------------
def load(path):
    with open(path) as f:
        return json.load(f)


def find(data, name):
    syms = data['symbols']
    exact = [s for s, v in syms.items() if v['qualname'] == name]
    if exact:
        return exact
    return [s for s, v in syms.items() if v['name'] == name and v['kind'] not in ('external',)]


def describe(data, sid):
    v = data['symbols'][sid]
    where = v.get('definition') or ('%s:%s' % (v['file'], v['line']) if v.get('file') else '')
    return '%s [%s] %s' % (v['qualname'], v['kind'], where)


def walk(data, start, forward, depth, kinds):
    adj = defaultdict(list)
    for e in data['edges']:
        if kinds and e['kind'] not in kinds:
            continue
        if forward:
            adj[e['from']].append((e['to'], e['kind'], e['at']))
        else:
            adj[e['to']].append((e['from'], e['kind'], e['at']))
    seen = {start: 0}
    order = []
    q = deque([(start, 0)])
    while q:
        node, d = q.popleft()
        if d >= depth:
            continue
        for nxt, kind, at in sorted(adj[node]):
            order.append((d + 1, node, nxt, kind, at))
            if nxt not in seen:
                seen[nxt] = d + 1
                # Only follow functions onwards; variables are leaves.
                if data['symbols'].get(nxt, {}).get('kind') == 'function':
                    q.append((nxt, d + 1))
    return seen, order


def cmd_query(a):
    data = load(a.index)
    hits = find(data, a.name)
    if not hits:
        sys.exit('no symbol named %r' % a.name)
    if len(hits) > 1 and not a.all:
        print('%d symbols match %r; use a qualified name or --all:' % (len(hits), a.name))
        for h in hits:
            print('  ' + describe(data, h))
        return
    kinds = set(a.kind.split(',')) if a.kind else None
    for h in hits:
        print(describe(data, h))
        seen, order = walk(data, h, forward=not a.used_by, depth=a.depth, kinds=kinds)
        arrow = '->' if not a.used_by else '<-'
        for d, src, dst, kind, at in order:
            if a.globals and data['symbols'].get(dst, {}).get('kind') not in ('global',):
                continue
            ind = '  ' * d
            print('%s%s %s %s   (%s at %s)' % (ind, arrow, kind, describe(data, dst), describe(data, src).split(' [')[0], at))
        if a.globals:
            gl = sorted({s for s in seen if data['symbols'].get(s, {}).get('kind') == 'global'})
            print('  globals reached: %d' % len(gl))
        if not a.used_by:
            reached = set(seen)
            for label, kind in (('indirect calls through pointers', 'indirect call'),
                                ('template-dependent calls', 'template call')):
                ind = [u for u in data['unresolved'] if u['from'] in reached and u['kind'] == kind]
                if ind:
                    print('  %s on these paths, not followed: %d' % (label, len(ind)))
                    for u in ind[:a.max_unresolved]:
                        print('    %s via %s at %s' % (data['symbols'][u['from']]['qualname'], u['via'], u['at']))
            mac = sorted({e['to'][6:] for e in data['edges'] if e['kind'] == 'macro' and e['from'] in reached})
            if mac:
                print('  macros expanded on these paths: %d (%s%s)' % (len(mac), ', '.join(mac[:12]),
                                                                       ', ...' if len(mac) > 12 else ''))


def cmd_index(a):
    if a.config:
        c = CONFIGS[a.config]
        source, args, note = c['source'], list(c['args']), c['note']
    else:
        if not a.source:
            sys.exit('give --config or --source')
        source, args, note = a.source, list(a.compiler_args), 'custom'
    data = build_index(source, args, note)
    with open(a.output, 'w') as f:
        json.dump(data, f, indent=0)
    c = data['counts']
    bad = unexpected_errors(a.config, data) if a.config else data['errors']
    if len(bad) != len(data['errors']):
        print('  %d known errors for this configuration (see CONFIGS)' % (len(data['errors']) - len(bad)))
    print('indexed %s: %d function bodies, %d symbols, %d edges, %d indirect and %d template-dependent calls, '
          '%d skipped #if ranges, %d errors -> %s' % (data['config']['source'], c['functions_with_bodies'], c['symbols'],
                                                      c['edges'], c['unresolved'], c['template_calls'],
                                                      c['skipped_ranges'], c['errors'], a.output))
    for d in data['errors'][:5]:
        print('  error: %s (%s)' % (d['text'], d['at']))


# ---- map tree ------------------------------------------------------------------------------------
TREE_CONFIGS = ('device', 'wasm', 'nosdk8266')
TREE_TAGS = {'device': 'device', 'wasm': 'lab', 'native': 'desktop', 'nosdk8266': 'esp8266'}


def unexpected_errors(config, data):
    known = CONFIGS.get(config, {}).get('known_errors', [])
    return [d for d in data['errors'] if not any(k in d['text'] for k in known)]


def merge(indexes):
    """Combine several configurations; every symbol and edge keeps the configurations it came from."""
    symbols, edges, unresolved, skipped = {}, {}, [], []
    for name, d in indexes:
        for sid, v in d['symbols'].items():
            cur = symbols.setdefault(sid, dict(v, configs=[]))
            if not cur.get('definition') and v.get('definition'):
                cur['definition'] = v['definition']
            cur['configs'].append(name)
        for e in d['edges']:
            cur = edges.setdefault((e['from'], e['to'], e['kind']), dict(e, configs=[]))
            cur['configs'].append(name)
        for u in d['unresolved']:
            unresolved.append(dict(u, config=name))
        for r in d['skipped_ranges']:
            skipped.append(dict(r, config=name))
    return {'symbols': symbols, 'edges': list(edges.values()), 'unresolved': unresolved, 'skipped_ranges': skipped}


def _home(v):
    """(file, line) where a symbol is defined, else declared."""
    if v.get('definition'):
        f, l = v['definition'].rsplit(':', 1)
        return f, int(l)
    return v.get('file'), v.get('line') or 0


def write_tree(configs, output):
    import datetime
    import hashlib
    indexes = []
    for c in configs:
        cfg = CONFIGS[c]
        indexes.append((c, build_index(cfg['source'], list(cfg['args']), cfg['note'])))
    for c, d in indexes:
        bad = unexpected_errors(c, d)
        if bad:
            sys.exit('symbol_deps: %s configuration has %d errors, e.g. %s' % (c, len(bad), bad[0]))
    m = merge(indexes)
    S = m['symbols']
    out_e = defaultdict(lambda: defaultdict(set))   # sid -> kind -> {target}
    in_e = defaultdict(lambda: defaultdict(set))    # sid -> kind -> {source}
    for e in m['edges']:
        out_e[e['from']][e['kind']].add(e['to'])
        in_e[e['to']][e['kind']].add(e['from'])
    indirect = defaultdict(set)
    templ = defaultdict(int)
    for u in m['unresolved']:
        if u['kind'] == 'indirect call':
            indirect[u['from']].add(u['via'])
        else:
            templ[u['from']] += 1
    # A branch counts as not taken only when every configuration that reads the file skipped it.
    reads = defaultdict(set)
    for c, d in indexes:
        for v in d['symbols'].values():
            if v.get('file'):
                reads[v['file']].add(c)
    skipped_cfgs = defaultdict(set)
    for r in m['skipped_ranges']:
        skipped_cfgs[(r['file'], r['line'], r['end_line'])].add(r['config'])
    skipped_by_file = defaultdict(int)
    for (f, _, _), cs in skipped_cfgs.items():
        if cs >= reads.get(f, cs):
            skipped_by_file[f] += 1

    def names(ids, want, cap=24):
        got = sorted({S[i]['qualname'] for i in ids if S.get(i, {}).get('kind') in want})
        if len(got) > cap:
            return '%d: %s, ... (query for all)' % (len(got), ', '.join(got[:cap]))
        return ', '.join(got)

    by_file = defaultdict(list)
    for sid, v in S.items():
        if v['kind'] not in ('function', 'global'):
            continue
        f, line = _home(v)
        if not f or f.startswith(('tests/', 'tools/')):   # host harness and mocks: callers only
            continue
        if v['kind'] == 'function' and not v.get('definition'):
            continue
        by_file[f].append((line, v['qualname'], sid))
    files = sorted(by_file)
    h = hashlib.sha256()
    for f in sorted({_home(v)[0] for v in S.values() if v.get('file')} - {None}):
        p = os.path.join(ROOT, f)
        if os.path.isfile(p):
            h.update(f.encode())
            h.update(open(p, 'rb').read())
    wita = datetime.timezone(datetime.timedelta(hours=8))
    now = datetime.datetime.now(wita).strftime('%Y-%m-%d %H:%M:%S')
    o = ['# Code map tree', '',
         'Generated %s WITA (UTC+08:00) by `tools/symbol_deps.py tree`. Source fingerprint: `%s` (hash of the '
         'indexed files). [MAP.md](MAP.md) points into this file: `(T812)` after a symbol there means line 812 here.'
         % (now, h.hexdigest()[:12]), '',
         'One line per function and global variable, grouped by the file that defines it, in source order. '
         'Built from Clang\'s AST, so overloads, statics and shadowed locals are told apart. Configurations:', '']
    for c, d in indexes:
        k = d['counts']
        known = len(d['errors'])
        o.append('- `%s` [%s]: %s; %d function bodies, %d edges, %d indirect and %d template-dependent calls '
                 'left unresolved, %d `#if` ranges not taken%s.'
                 % (c, TREE_TAGS.get(c, c), CONFIGS[c]['note'], k['functions_with_bodies'], k['edges'],
                    k['unresolved'], k['template_calls'], k['skipped_ranges'],
                    '; %d statements the host target cannot parse (%s)' % (known, ', '.join(sorted({e['at'] for e in d['errors']})))
                    if known else ''))
    o += ['',
          'Line format: `name` :line, then **calls** (direct), **reads** / **writes** (globals), **takes address** '
          '(function pointers or globals passed by pointer), **indirect** (calls through a pointer, not followed), '
          '**template calls** (member calls inside a template that Clang resolves only per instantiation) '
          'and **called by**. For a global: **read by**, **written by**, **address taken by**. A tag such as [lab] '
          'lists the configurations a symbol exists in, when not all of them; code behind `#if` branches that no '
          'configuration takes (ESP32, the Arduino cores) is not here, and the file heading counts those branches. Locals, parameters, struct fields and macros are left out; '
          '`python3 tools/symbol_deps.py query` shows them. Lists longer than 24 names are cut; the query '
          'command gives the rest. Test harness and mock files (tests/, tools/) appear only as callers.', '']
    allc = set(configs)
    for f in files:
        extra = ' · %d `#if` ranges not taken' % skipped_by_file[f] if skipped_by_file.get(f) else ''
        o.append('## `%s`%s' % (f, extra))
        o.append('')
        for line, qn, sid in sorted(by_file[f]):
            v = S[sid]
            tag = '' if set(v['configs']) >= allc else ' [%s]' % ','.join(TREE_TAGS.get(c, c) for c in sorted(set(v['configs'])))
            parts = []
            if v['kind'] == 'function':
                oe, ie = out_e.get(sid, {}), in_e.get(sid, {})
                for label, kind, want in (('calls', 'call', ('function',)), ('reads', 'read', ('global',)),
                                          ('writes', 'write', ('global',)),
                                          ('takes address', 'address', ('function', 'global'))):
                    n = names(oe.get(kind, ()), want)
                    if n:
                        parts.append('**%s** %s' % (label, n))
                if indirect.get(sid):
                    parts.append('**indirect** via %s' % ', '.join(sorted(indirect[sid])))
                if templ.get(sid):
                    parts.append('**template calls** %d unresolved' % templ[sid])
                n = names(ie.get('call', ()), ('function',))
                if n:
                    parts.append('**called by** %s' % n)
                o.append('- `%s` :%d%s — %s' % (qn, line, tag, ' · '.join(parts) if parts else 'no calls or globals'))
            else:
                ie = in_e.get(sid, {})
                for label, kind in (('read by', 'read'), ('written by', 'write'), ('address taken by', 'address')):
                    n = names(ie.get(kind, ()), ('function', 'global'))
                    if n:
                        parts.append('**%s** %s' % (label, n))
                o.append('- `%s` :%d (global)%s — %s' % (qn, line, tag, ' · '.join(parts) if parts else 'unused here'))
        o.append('')
    with open(output, 'w', encoding='utf-8') as fh:
        fh.write('\n'.join(o))
    print('wrote %s: %d files, %d lines' % (output, len(files), len(o)))


def cmd_tree(a):
    write_tree(a.config.split(','), a.output)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('index', help='parse one build configuration and write the index as JSON')
    p.add_argument('--config', choices=sorted(CONFIGS))
    p.add_argument('--source')
    p.add_argument('-o', '--output', required=True)
    p.add_argument('compiler_args', nargs='*')
    p.set_defaults(func=cmd_index)
    t = sub.add_parser('tree', help='write docs/MAP-TREE.md (one line per function and global)')
    t.add_argument('--config', default=','.join(TREE_CONFIGS), help='comma separated configurations')
    t.add_argument('-o', '--output', default=os.path.join(ROOT, 'docs', 'MAP-TREE.md'))
    t.set_defaults(func=cmd_tree)
    q = sub.add_parser('query', help='forward (--uses, default) or reverse (--used-by) dependencies')
    q.add_argument('index')
    q.add_argument('name', help='plain or qualified name (Class::method)')
    g = q.add_mutually_exclusive_group()
    g.add_argument('--uses', action='store_true')
    g.add_argument('--used-by', action='store_true')
    q.add_argument('--depth', type=int, default=1)
    q.add_argument('--kind', help='edge kinds to follow, comma separated (call,read,write,address,macro)')
    q.add_argument('--globals', action='store_true', help='list only global variables reached')
    q.add_argument('--all', action='store_true', help='query every symbol that matches the name')
    q.add_argument('--max-unresolved', type=int, default=10)
    q.set_defaults(func=cmd_query)
    a = ap.parse_args()
    a.func(a)


if __name__ == '__main__':
    main()
