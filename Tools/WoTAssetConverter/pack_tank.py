import argparse,json,struct,math,shutil
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
def pack(src,out,allow_missing=False):
    report=json.loads((src/'assembly_report.json').read_text())
    pos=[]; uv=[]; groups={}; name=None; mat=None
    for line in (src/'IS_assembled.obj').read_text().splitlines():
        s=line.split()
        if not s: continue
        if s[0]=='v': pos.append(tuple(map(float,s[1:4])))
        elif s[0]=='vt': uv.append(tuple(map(float,s[1:3])))
        elif s[0]=='o': name=s[1]; mat=None
        elif s[0]=='usemtl': mat=s[1]
        elif s[0]=='f':
            if len(s)!=4 or not name or not mat: raise ValueError('Unsupported face')
            g=groups.setdefault(name,{'mat':mat,'verts':[],'indices':[],'lookup':{}})
            if g['mat']!=mat: raise ValueError('Multiple materials per part')
            for token in s[1:]:
                a,b,*_=token.split('/'); a,b=int(a),int(b)
                if not (1<=a<=len(pos) and 1<=b<=len(uv)): raise ValueError('Invalid OBJ index')
                key=(a,b)
                if key not in g['lookup']:
                    g['lookup'][key]=len(g['verts']); g['verts'].append(pos[a-1]+uv[b-1])
                g['indices'].append(g['lookup'][key])
    if set(groups)!={p['part'] for p in report['parts']}: raise ValueError('Missing parts')
    out.mkdir(parents=True,exist_ok=True)
    blob=bytearray(struct.pack('>4sI',b'HBM1',len(groups))); stats=[]
    for name,g in groups.items():
        pivot=report['pivots']['Turret_01' if name.startswith('Turret') else 'Gun_01' if name.startswith('Gun') else 'Chassis']
        material=int(g['mat'].startswith('track_')); vs=g['verts']; ids=g['indices']; n=name.encode('ascii')
        if len(n)>63 or len(vs)>65535 or not all(math.isfinite(v) for p in vs for v in p): raise ValueError('Invalid mesh')
        blob+=struct.pack('>64sIII3f',n,material,len(vs),len(ids),*pivot)
        for p in vs: blob+=struct.pack('>5f',p[0]-pivot[0],p[1]-pivot[1],p[2]-pivot[2],*p[3:])
        blob+=struct.pack('>%dH'%len(ids),*ids)
        stats.append(dict(part=name,vertices=len(vs),triangles=len(ids)//3,material=material,pivot=pivot))
    missing=[]
    for name in ('IS.dds','KV_track.dds'):
        p=src/'textures'/name
        if not p.is_file(): missing.append(name); continue
        if p.read_bytes()[:4]!=b'DDS ': raise ValueError('Invalid DDS '+name)
        shutil.copyfile(p,out/name)
    if missing and not allow_missing: raise ValueError('Missing textures: '+str(missing))
    (out/'is.hbm').write_bytes(blob)
    result=dict(parts=stats,vertices=sum(p['vertices'] for p in stats),triangles=sum(p['triangles'] for p in stats),bytes=len(blob),missing_textures=missing)
    (out/'tank_runtime_report.json').write_text(json.dumps(result,indent=2)); print(json.dumps(result,indent=2))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--src',type=Path,default=ROOT/'Reports/is_assembled');p.add_argument('--out',type=Path,default=ROOT/'PS3Native/WoTLegacy/Assets/Runtime');p.add_argument('--allow-missing',action='store_true');a=p.parse_args();pack(a.src,a.out,a.allow_missing)
