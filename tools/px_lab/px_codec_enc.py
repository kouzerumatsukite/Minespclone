# Greedy PX1/PX2 test encoder: symbol_bits=8 is PX1, symbol_bits=16 is PX2 (input = little-endian 16-bit words;
# RAW/RLE values, LRU entries and deltas are 16-bit; LZ distance/length and stream counts are in symbols).
# Greedy PX1 test encoder. Opcodes used: RAW, single absolute/delta LRU, fixed absolute/delta LRU streams,
# adaptive absolute/delta LRU streams, absolute/delta RLE, absolute/delta LZ.
# At each position every candidate is scored by bits saved versus RAW (8 bits per byte) and the best is taken.
# The encoder keeps the same two 16-entry LRU caches as the decoder (both updated for every output byte).
class BW:
    def __init__(s): s.b=bytearray(); s.acc=0; s.n=0
    def put(s,v,n):
        for i in range(n-1,-1,-1):
            s.acc=(s.acc<<1)|((v>>i)&1); s.n+=1
            if s.n==8: s.b.append(s.acc); s.acc=0; s.n=0
    def done(s):
        if s.n: s.b.append(s.acc<<(8-s.n)); s.acc=0; s.n=0
        return bytes(s.b)

def count_groups(c):           # stored = c-1: 4-bit first group, then 6-bit groups (most significant first)
    v=c-1; rest=[]
    while v>=16: rest.insert(0,v&63); v>>=6
    return v,rest
def count_bits(c): return 5+7*len(count_groups(c)[1])
def put_count(w,c):
    first,rest=count_groups(c)
    w.put(1 if rest else 0,1); w.put(first,4)
    for i,g in enumerate(rest): w.put(1 if i<len(rest)-1 else 0,1); w.put(g,6)
def vlq_groups(v):
    v-=1; gs=[v&127]; v>>=7
    while v: gs.insert(0,v&127); v>>=7
    return gs
def vlq_bits(v): return 8*len(vlq_groups(v))
def put_vlq(w,v):
    gs=vlq_groups(v)
    for i,g in enumerate(gs): w.put(1 if i<len(gs)-1 else 0,1); w.put(g,7)

# Adaptive LRU groups: (prefix value, prefix bits, values, index width); every group is 8 bits.
ADAPTIVE=[(0b10,2,6,1),(0b110,3,5,1),(0b1110,4,4,1),(0b01,2,3,2),(0b00,2,2,3),(0b1111,4,1,4)]
def pack_adaptive(idx):
    groups=[]; t=0
    while t<len(idx):
        for pre,pb,c,wd in ADAPTIVE:
            if t+c<=len(idx) and all(x<(1<<wd) for x in idx[t:t+c]):
                groups.append((pre,pb,wd,idx[t:t+c])); t+=c; break
    return groups

class Caches:
    def __init__(s,prev,prefill=False,mask=255):
        s.a=list(range(16)) if prefill else []; s.d=list(range(16)) if prefill else []; s.prev=prev; s.mask=mask
    def copy(s): c=Caches(s.prev,False,s.mask); c.a=s.a[:]; c.d=s.d[:]; return c
    def step(s,v):
        dv=(v-s.prev)&s.mask
        for L,x in ((s.a,v),(s.d,dv)):
            if x in L: L.remove(x)
            L.insert(0,x); del L[16:]
        s.prev=v

def to_symbols(data,symbol_bits):
    if symbol_bits==8: return list(data)
    assert len(data)%2==0, "PX2 input must be a whole number of 16-bit words"
    return [data[i]|(data[i+1]<<8) for i in range(0,len(data),2)]
def encode(data,window=1024,minm=3,maxraw=256,maxlen=1024,chain=32,delta_initial=0,
           use_delta=True,use_lru_streams=True,stop_bits=12,prefill=False,stats=None,symbol_bits=8,
           rep=0,rep_shared=False,short_len=False):
    # short_len (experimental, changes the bitstream): LZ length coded like a stream count (stored len-1,
    # 1+4 bits, then 1+6 bits per group): 5 bits up to 16 instead of the 8-bit VLQ.
    # rep>0 (experimental, changes the bitstream): repeat-distance cache of `rep` entries (a power of two).
    # Every LZ escape gains a flag bit: 0 = new distance (VLQ), 1 = repeat, followed by log2(rep) index bits.
    # Lists are move-to-front, one for absolute and one for delta LZ (or one shared list with rep_shared).
    SB=symbol_bits; MASK=(1<<SB)-1
    LB=(lambda l: count_bits(l)) if short_len else vlq_bits
    RB=(rep-1).bit_length() if rep else 0
    LZX=1 if rep else 0              # extra flag bit on every LZ token
    d=to_symbols(data,SB)
    n=len(d)
    dl=[((d[i]-(d[i-1] if i else delta_initial))&MASK) for i in range(n)]
    st=stats if stats is not None else {}
    def bump(k,cov,bits): a=st.setdefault(k,[0,0,0]); a[0]+=1; a[1]+=cov; a[2]+=bits

    # Best RLE/LZ candidate per position. History is every earlier position whatever the encoding path,
    # so this can be computed once up front.
    hab={}; hdl={}; best=[None]*n
    def lz(seq,h,i):
        b=0;bd=0
        for p in reversed(h.get(tuple(seq[i:i+3]),[])[-chain:]):
            if i-p>window: break
            l=0
            while i+l<n and seq[p+l]==seq[i+l] and l<maxlen: l+=1
            if l>b: b,bd=l,i-p
        return b,bd
    for i in range(n):
        c=[]
        r=1
        while i+r<n and d[i+r]==d[i] and r<maxlen: r+=1
        if r>=2: c.append(('rle_abs',r,3+count_bits(r)+SB,d[i]))
        if use_delta:
            r=1
            while i+r<n and dl[i+r]==dl[i] and r<maxlen: r+=1
            if r>=2: c.append(('rle_del',r,3+count_bits(r)+SB,dl[i]))
        l,dist=lz(d,hab,i)
        if l>=minm: c.append(('lz_abs',l,8+LZX+vlq_bits(dist)+LB(l),dist))
        if use_delta and i>=1:
            l,dist=lz(dl,hdl,i)
            if l>=minm: c.append(('lz_del',l,8+LZX+vlq_bits(dist)+LB(l),dist))
        best[i]=max(c,key=lambda x:SB*x[1]-x[2],default=None)
        hab.setdefault(tuple(d[i:i+3]),[]).append(i)
        if i>=1: hdl.setdefault(tuple(dl[i:i+3]),[]).append(i)
    def gain(c): return SB*c[1]-c[2] if c else 0

    def lru_run(cache,i,delta):
        """Indices for the longest run of cache hits from i, stopping where RLE/LZ would save stop_bits or more."""
        sim=cache.copy(); idx=[]; j=i
        while j<n and len(idx)<maxlen:
            if j>i and gain(best[j])>=stop_bits: break
            L=sim.d if delta else sim.a
            x=((d[j]-sim.prev)&MASK) if delta else d[j]
            if x not in L: break
            idx.append(L.index(x)); sim.step(d[j]); j+=1
        return idx

    reps={'abs':[], 'del':[]}
    if rep_shared: reps['del']=reps['abs']
    def rep_cands(i):
        out=[]
        for tag,seq,lo in (('abs',d,0),) + ((('del',dl,1),) if use_delta else ()):
            for k,dist in enumerate(reps[tag]):
                if i-dist<lo: continue
                l=0
                while i+l<n and seq[i+l]==seq[i-dist+l] and l<maxlen: l+=1
                if l>=2: out.append(('lz_'+tag,l,8+1+RB+LB(l),dist))
        return out
    def lz_bits(tag,dist,l):          # cost of an LZ token with the current lists
        if rep and dist in reps[tag]: return 8+1+RB+LB(l)
        return 8+LZX+vlq_bits(dist)+LB(l)
    w=BW(); cache=Caches(delta_initial&MASK,prefill,MASK); lit=[]; i=0
    def flush():
        nonlocal lit
        for k in range(0,len(lit),maxraw):
            ch=lit[k:k+maxraw]; w.put(0b001,3); put_count(w,len(ch))
            for b in ch: w.put(b,SB)
            bump('raw',len(ch),3+count_bits(len(ch))+SB*len(ch))
        lit=[]
    while i<n:
        cands=[]
        if best[i]:
            b=best[i]
            if b[0] in ('lz_abs','lz_del'): b=(b[0],b[1],lz_bits(b[0][3:],b[3],b[1]),b[3])
            cands.append(b)
        if rep: cands+=rep_cands(i)
        for delta in ((False,True) if use_delta else (False,)):
            idx=lru_run(cache,i,delta)
            if not idx: continue
            tag='del' if delta else 'abs'
            cands.append(('lru1_'+tag,1,8,idx[:1]))
            if use_lru_streams and len(idx)>=2:
                cands.append(('lrufix_'+tag,len(idx),3+count_bits(len(idx))+4*len(idx),idx))
                g=pack_adaptive(idx)
                cands.append(('lruada_'+tag,len(idx),3+count_bits(len(g))+8*len(g),g))
        c=max(cands,key=gain,default=None)
        if c and gain(c)>0:
            kind,cov,bits,arg=c
            flush()
            if kind=='rle_abs': w.put(0b110,3); put_count(w,cov); w.put(arg,SB)
            elif kind=='rle_del': w.put(0b111,3); put_count(w,cov); w.put(arg,SB)
            elif kind in ('lz_abs','lz_del'):
                w.put(0b110 if kind=='lz_abs' else 0b111,3); w.put(0,1); w.put(0,4)
                tag=kind[3:]
                if rep:
                    L=reps[tag]
                    if arg in L:
                        w.put(1,1); w.put(L.index(arg),RB); L.remove(arg); bump('rep_hit',1,0)
                    else:
                        w.put(0,1); put_vlq(w,arg); bump('rep_new',1,0)
                    L.insert(0,arg); del L[rep:]
                else: put_vlq(w,arg)
                (put_count if short_len else put_vlq)(w,cov)
            elif kind.startswith('lru1_'):
                w.put(0b0001 if kind.endswith('del') else 0b0000,4); w.put(arg[0],4)
            elif kind.startswith('lrufix_'):
                w.put(0b011 if kind.endswith('del') else 0b010,3); put_count(w,cov)
                for x in arg: w.put(x,4)
            else:  # adaptive
                w.put(0b101 if kind.endswith('del') else 0b100,3); put_count(w,len(arg))
                for pre,pb,wd,xs in arg:
                    w.put(pre,pb)
                    for x in xs: w.put(x,wd)
            bump(kind,cov,bits)
            for j in range(i,i+cov): cache.step(d[j])
            i+=cov; continue
        lit.append(d[i]); cache.step(d[i]); i+=1
    flush(); return w.done()
