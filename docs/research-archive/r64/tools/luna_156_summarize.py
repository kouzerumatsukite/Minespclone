import csv,sys
rows=list(csv.DictReader(open(sys.argv[1])))
phases=[];lay=[]
for r in rows:
    if r['phase'] not in phases:phases.append(r['phase'])
    if r['layout'] not in lay:lay.append(r['layout'])
print('| phase | '+' | '.join(lay)+' |');print('|---|'+'---:|'*len(lay))
for p in phases:
    out=[]
    for l in lay:
        r=next((r for r in rows if r['layout']==l and r['phase']==p),None)
        out.append('%.2f / %.2f / %.2f'%tuple(int(r[k])/160000 for k in('p50_cycles','p95_cycles','worst_cycles')) if r else '-')
    print('| %s | %s |'%(p,' | '.join(out)))
print()
print('| layout | phase | file reads | file writes | syncs | blk reads | blk progs | blk erases | read B | write B | scanned | min heap | min block | stack | resident | working peak |')
print('|---|---|'+'---:|'*14)
for r in rows:
    if r['phase'] in('hills_cold_one','hills_cold_four','interleaved_512','interleaved_4096','compact_first','restart_cold_one','long_cold_one'):
        print('| %s | %s | %s |'%(r['layout'],r['phase'],' | '.join(r[k] for k in('reads','writes','file_syncs','block_reads','block_progs','block_erases','read_bytes','write_bytes','scanned','min_heap','min_block','stack_sample','resident_or_cache','modeled_working_peak'))))
