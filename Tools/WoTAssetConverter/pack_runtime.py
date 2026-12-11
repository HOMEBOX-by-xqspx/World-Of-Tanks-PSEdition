import struct, json, argparse, collections
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
def pack(src,dst,partial=False):
    tiles={}; shared=collections.defaultdict(list)
    for p in sorted(src.glob('*.hbt')):
        raw=p.read_bytes(); magic,x,z,w,h,*v=struct.unpack('>4siiHH1089i',raw)
        if (magic,w,h)!=(b'HBT1',33,33) or (x,z) in tiles: raise ValueError(f'Invalid tile {p}')
        tiles[x,z]=v
        for j in range(33):
            for i in range(33): shared[x*32+i,z*32+j].append((v,j*33+i))
    if not tiles or (not partial and set(tiles)!={(x,z) for x in range(-5,5) for z in range(-5,5)}): raise ValueError('Missing or unexpected tiles; run EXPORT_TERRAIN first')
    changed=0; max_delta=0
    for refs in shared.values():
        vals=[v[i] for v,i in refs]; delta=max(vals)-min(vals); max_delta=max(delta,max_delta)
        if delta>10: raise ValueError(f'Unexpected seam {delta} mm')
        avg=round(sum(vals)/len(vals))
        for v,i in refs:
            changed+=v[i]!=avg; v[i]=avg
    dst.mkdir(parents=True,exist_ok=True)
    with (dst/'murovanka.hbw').open('wb') as f:
        f.write(struct.pack('>4sI',b'HBW1',len(tiles)))
        for (x,z),v in sorted(tiles.items()): f.write(struct.pack('>ii1089i',x,z,*v))
    report=dict(tiles=len(tiles),max_seam_before_mm=max_delta,max_seam_after_mm=0,changed_samples=changed,bytes=(dst/'murovanka.hbw').stat().st_size)
    (dst/'runtime_report.json').write_text(json.dumps(report,indent=2)); print(json.dumps(report,indent=2))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--src',type=Path,default=ROOT/'Reports/terrain_export');p.add_argument('--out',type=Path,default=ROOT/'PS3Native/WoTLegacy/Assets/Runtime');p.add_argument('--partial',action='store_true');a=p.parse_args();pack(a.src,a.out,a.partial)
