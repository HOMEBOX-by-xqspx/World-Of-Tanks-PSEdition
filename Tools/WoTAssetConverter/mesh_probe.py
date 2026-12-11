import json, math, struct, sys, zipfile
from pathlib import Path
from decode import primitives


def mesh(v, i):
    fmt=v[:64].split(b'\0',1)[0]
    count=struct.unpack_from('<I',v,64)[0]
    stride={b'xyznuv':32,b'xyznuviiiwwtb':37}.get(fmt)
    if not stride or not count or len(v)!=68+count*stride: raise ValueError('unsupported vertex layout '+repr(fmt))
    typ=i[:64].split(b'\0',1)[0]
    n,g=struct.unpack_from('<II',i,64)
    if typ not in (b'list',b'list32'): raise ValueError('unsupported index layout')
    size=2 if typ==b'list' else 4
    if n%3 or len(i)!=72+n*size+g*16: raise ValueError('invalid index length')
    indices=struct.unpack_from('<'+('H' if size==2 else 'I')*n,i,72)
    if not indices or max(indices)>=count: raise ValueError('index out of range')
    pts=[struct.unpack_from('<3f',v,68+j*stride) for j in range(count)]
    if not all(math.isfinite(x) for p in pts for x in p): raise ValueError('nonfinite positions')
    return pts,indices,fmt.decode()

def run(root):
    client=root/'OriginProject/WorldOfTanks/Client_0.8.2/res/packages'
    output=root/'Reports/mesh_preview'; output.mkdir(parents=True,exist_ok=True)
    report=[]
    with zipfile.ZipFile(client/'vehicles_russian.pkg') as z, zipfile.ZipFile(root/'Reports/is_lod0_samples.zip','w',zipfile.ZIP_DEFLATED) as samples:
        for name in z.namelist():
            low=name.lower()
            if not low.startswith('vehicles/russian/r01_is/normal/lod0/') or not low.endswith(('.model','.visual','.primitives')): continue
            b=z.read(name); samples.writestr(name,b)
            if not low.endswith('.primitives'): continue
            try:
                sections=dict(primitives(b))
                for k,v in sections.items():
                    if not k.endswith('vertices'): continue
                    try:
                        pts,idx,fmt=mesh(v,sections[k[:-8]+'indices'])
                        stem=Path(name).stem+'_'+k.replace('.','_'); dest=output/(stem+'.obj')
                        with dest.open('w',encoding='ascii') as f:
                            f.write('# Raw BigWorld positions; no skinning, transforms, UV or materials\n')
                            for p in pts: f.write('v %.9g %.9g %.9g\n'%p)
                            for j in range(0,len(idx),3): f.write('f %d %d %d\n'%tuple(x+1 for x in idx[j:j+3]))
                        report.append(dict(file=name,section=k,format=fmt,vertices=len(pts),triangles=len(idx)//3,obj=dest.name))
                    except Exception as e: report.append(dict(file=name,section=k,error=str(e)))
            except Exception as e: report.append(dict(file=name,error=str(e)))
    (output/'mesh_report.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    print('Exported:',sum('obj' in r for r in report),'Errors:',sum('error' in r for r in report))
    print('Send Reports/is_lod0_samples.zip and Reports/mesh_preview/mesh_report.json')

if __name__=='__main__': run(Path(__file__).resolve().parents[2])
