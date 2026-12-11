"""Read real terrain layer headers and locate their source textures in client packages."""
import argparse,io,json,re,struct,zipfile
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[2]
CLIENT=ROOT/'OriginProject/WorldOfTanks/Client_0.8.2/res'

def analyze(source, res):
    refs=set();tiles=[];errors=[]
    with zipfile.ZipFile(source) as z:
        for name in sorted(z.namelist()):
            if not re.fullmatch(r'[0-9a-f]{8}o\.cdata',Path(name).name,re.I):continue
            layers=[]
            try:
                with zipfile.ZipFile(io.BytesIO(z.read(name))) as c:
                    for key in sorted(c.namelist()):
                        if not re.fullmatch(r'terrain2/layer \d+',key):continue
                        raw=c.read(key)
                        m,w,h,bpp,*rest=struct.unpack_from('<4sIII8fI',raw)
                        length=struct.unpack_from('<I',raw,64)[0];end=68+length
                        if m!=b'bld\0' or bpp!=8 or rest[-1]!=2 or not 0<length<=1024 or end>=len(raw):raise ValueError(f'Unexpected layer header {key}')
                        ref=raw[68:end].decode('utf-8');mask=Image.open(io.BytesIO(raw[end:]));mask.load()
                        if mask.mode!='L' or mask.size!=(w,h):raise ValueError(f'Unexpected mask {key}')
                        refs.add(ref);layers.append({'section':key,'texture':ref,'mask_size':[w,h],'u_projection':rest[:4],'v_projection':rest[4:8]})
                    if not layers:raise ValueError('No layers')
                tiles.append({'tile':Path(name).stem,'layers':layers})
            except Exception as e:errors.append({'tile':name,'error':str(e)})
    wanted={r.lower():r for r in refs};matches={r:[] for r in refs};aliases={}
    for r in refs:
        stem=str(Path(r).with_suffix('')).replace('\\','/').lower()
        for ext in ('.dds','.tga','.png'):aliases.setdefault(stem+ext,set()).add(r)
    for pkg in sorted((res/'packages').glob('*.pkg')):
        try:
            with zipfile.ZipFile(pkg) as z:
                for n in z.namelist():
                    k=n.replace('\\','/').lower().lstrip('/')
                    for r in aliases.get(k,()):matches[r].append({'package':pkg.name,'entry':n,'exact':k==r.lower()})
        except (OSError,zipfile.BadZipFile) as e:errors.append({'package':pkg.name,'error':str(e)})
    for k,rs in aliases.items():
        path=res/k
        if path.is_file():
            for r in rs:matches[r].append({'loose_file':str(path),'exact':k==r.lower()})
    return {'tiles':len(tiles),'layers':sum(len(t['layers']) for t in tiles),'unique_textures':len(refs),'missing_textures':[r for r in sorted(refs) if not matches[r]],'texture_candidates':matches,'tile_layers':tiles,'errors':errors}

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--source',type=Path,default=CLIENT/'packages/11_murovanka.pkg');p.add_argument('--res',type=Path,default=CLIENT);p.add_argument('--out',type=Path,default=ROOT/'Reports/terrain_layers162.json');a=p.parse_args();r=analyze(a.source,a.res);a.out.parent.mkdir(parents=True,exist_ok=True);a.out.write_text(json.dumps(r,indent=2),encoding='utf-8');print(json.dumps({k:v for k,v in r.items() if k not in ('tile_layers','texture_candidates')},indent=2));raise SystemExit(bool(r['errors']) or not r['tiles'])
