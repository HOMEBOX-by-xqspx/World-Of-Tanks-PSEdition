import argparse, io, json, re, struct, zipfile
from pathlib import Path
from PIL import Image

def heights(raw):
    magic,w,h,_,version,lo,hi,_=struct.unpack_from('<4sIIIIfff',raw)
    if (magic,w,h,version)!=(b'hmp\0',69,69,4): raise ValueError('Unsupported height header')
    p=raw.index(b'\x89PNG\r\n\x1a\n'); im=Image.open(io.BytesIO(raw[p:]))
    if im.mode!='RGBA' or im.size!=(w,h): raise ValueError('Unexpected PNG layout')
    v=struct.unpack('<4761i',im.tobytes())
    # The two-pixel padding may contain zero sentinels outside the declared
    # range (flat Himmelsdorf and Prohorovka); only the playable 65x65 is data.
    inside=[v[j*69+i] for j in range(2,67) for i in range(2,67)]
    if min(inside)/1000<lo-.002 or max(inside)/1000>hi+.002: raise ValueError('Height range mismatch')
    return v

def signed(s): return int.from_bytes(bytes.fromhex(s),'big',signed=True)

def run(source,out):
    out.mkdir(parents=True,exist_ok=True); tiles={}; errors=[]; records=[]
    with zipfile.ZipFile(source) as z:
        for name in sorted(z.namelist()):
            m=re.fullmatch(r'([0-9a-f]{4})([0-9a-f]{4})o\.cdata',Path(name).name,re.I)
            if not m: continue
            try:
                x,y=map(signed,m.groups()); key=(x,y)
                with zipfile.ZipFile(io.BytesIO(z.read(name))) as c:
                    v=heights(c.read('terrain2/heights'))
                    grid=[v[(2+j*2)*69+2+i*2] for j in range(33) for i in range(33)]
                    tiles[key]=grid
                    stem=Path(name).stem
                    # portable big-endian signed mm, row-major X then Z
                    (out/(stem+'.hbt')).write_bytes(struct.pack('>4siiHH1089i',b'HBT1',x,y,33,33,*grid))
                    for section,ext in [('lodTexture.dds','.dds'),('ambientOcclusion','.ao'),('horizonShadows','.shadow')]:
                        n='terrain2/'+section
                        if n in c.namelist(): (out/(stem+ext)).write_bytes(c.read(n))
                    records.append(dict(tile=stem,x=x,z=y,min_m=min(grid)/1000,max_m=max(grid)/1000))
            except Exception as e: errors.append(dict(file=name,error=str(e)))
    seams=[]
    for (x,z),a in sorted(tiles.items()):
        for dx,dz in [(1,0),(0,1)]:
            b=tiles.get((x+dx,z+dz))
            if b is None: continue
            d=max(abs(a[j*33+32]-b[j*33]) if dx else abs(a[32*33+j]-b[j]) for j in range(33))
            seams.append(dict(a=[x,z],b=[x+dx,z+dz],max_delta_mm=d))
    with (out/'terrain.obj').open('w',encoding='ascii') as f:
        base=1
        for (x,z),v in sorted(tiles.items()):
            f.write(f'o tile_{x}_{z}\n')
            for j in range(33):
                for i in range(33): f.write(f'v {x*100+i*3.125:.3f} {v[j*33+i]/1000:.3f} {z*100+j*3.125:.3f}\n')
            for j in range(32):
                for i in range(32):
                    a=base+j*33+i; b=a+1; c=a+33; d=c+1
                    f.write(f'f {a} {c} {b}\nf {b} {c} {d}\n')
            base+=1089
    report=dict(tiles=len(tiles),vertices=len(tiles)*1089,triangles=len(tiles)*2048,errors=errors,seams_checked=len(seams),max_seam_mm=max((s['max_delta_mm'] for s in seams),default=None),seams=seams,records=records,notes='Candidate coordinate convention: first hex X, second Z; 2-pixel border crop; row +Z. Validate seams and visual orientation before runtime use.')
    (out/'terrain_export_report.json').write_text(json.dumps(report,indent=2),encoding='utf-8'); print(json.dumps({k:v for k,v in report.items() if k not in ('records','seams')},indent=2)); return bool(tiles) and not errors
if __name__=='__main__':
    root=Path(__file__).resolve().parents[2]; p=argparse.ArgumentParser(); p.add_argument('source',nargs='?',type=Path,default=root/'OriginProject/WorldOfTanks/Client_0.8.2/res/packages/11_murovanka.pkg'); p.add_argument('out',nargs='?',type=Path,default=root/'Reports/terrain_export'); a=p.parse_args(); raise SystemExit(0 if run(a.source,a.out) else 1)
