import argparse, json, struct, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
def check(root):
    errors=[]; expected={'IS.hbtx','KV_track.hbtx'}; tiles=set()
    try:
        raw=(root/'murovanka.hbw').read_bytes(); magic,n=struct.unpack_from('>4sI',raw)
        if magic!=b'HBW1' or n!=100 or len(raw)!=8+n*4364: raise ValueError('Invalid full HBW1')
        for i in range(n):
            x,z=struct.unpack_from('>ii',raw,8+i*4364); tiles.add((x,z));expected.add(f'{x&65535:04x}{z&65535:04x}o.hbtx')
        if tiles!={(x,z) for x in range(-5,5) for z in range(-5,5)}: raise ValueError('Invalid tile coordinates')
    except Exception as e: errors.append(str(e))
    try:
        raw=(root/'is.hbm').read_bytes(); magic,n=struct.unpack_from('>4sI',raw); off=8
        if magic!=b'HBM1' or n!=7: raise ValueError('Invalid HBM1 header')
        for i in range(n):
            name,mat,nv,ni,*pivot=struct.unpack_from('>64sIII3f',raw,off); off+=88
            if mat>1 or not 0<nv<=65535 or not ni or ni%3: raise ValueError('Invalid HBM1 part')
            off+=20*nv+2*ni
        if off!=len(raw): raise ValueError('Invalid HBM1 length')
    except Exception as e: errors.append(str(e))
    valid=0
    for name in sorted(expected):
        try:
            raw=(root/name).read_bytes(); magic,w,h=struct.unpack_from('>4sHH',raw)
            if magic!=b'HBTX' or not (0<w<=1024 and 0<h<=1024) or len(raw)!=8+w*h*3: raise ValueError('Invalid HBTX')
            valid+=1
        except Exception as e: errors.append(f'{name}: {e}')
    return dict(tiles=len(tiles),textures_expected=len(expected),textures_valid=valid,errors=errors)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--runtime',type=Path,default=ROOT/'PS3Native/WoTLegacy/Assets/Runtime');a=p.parse_args();r=check(a.runtime)
    (ROOT/'Reports').mkdir(exist_ok=True);(ROOT/'Reports/runtime_check12.json').write_text(json.dumps(r,indent=2));print(json.dumps(r,indent=2));sys.exit(bool(r['errors']))
