import json, math, struct, zipfile, sys
from pathlib import Path
import xml.etree.ElementTree as ET
from decode import primitives, packed

def read_mesh(v,i):
    fmt=v[:64].split(b'\0',1)[0].decode('ascii'); count=struct.unpack_from('<I',v,64)[0]
    stride={'xyznuvtb':32,'xyznuviiiwwtb':37,'xyznuv':32}.get(fmt)
    if not stride or not count or len(v)!=68+count*stride: raise ValueError('unsupported vertex layout '+fmt)
    typ=i[:64].split(b'\0',1)[0]; n,g=struct.unpack_from('<II',i,64)
    if typ not in (b'list',b'list32'): raise ValueError('unsupported indices')
    size=2 if typ==b'list' else 4
    if not n or n%3 or len(i)!=72+n*size+g*16: raise ValueError('bad index length')
    idx=struct.unpack_from('<'+('H' if size==2 else 'I')*n,i,72)
    if max(idx)>=count: raise ValueError('index out of range')
    p=[struct.unpack_from('<3f',v,68+j*stride) for j in range(count)]
    uv=[struct.unpack_from('<2f',v,68+(24 if fmt=='xyznuv' else 16)+j*stride) for j in range(count)]
    if not all(math.isfinite(x) for t in p+uv for x in t): raise ValueError('nonfinite data')
    return fmt,p,uv,idx

def write_obj(path,p,uv,idx):
    with path.open('w',encoding='ascii') as f:
        f.write('# Raw positions, UV V flipped for OBJ; no skinning or node transforms\n')
        for a in p: f.write('v %.9g %.9g %.9g\n'%a)
        for u,v in uv: f.write('vt %.9g %.9g\n'%(u,1-v))
        for j in range(0,len(idx),3): f.write('f '+' '.join(f'{x+1}/{x+1}' for x in idx[j:j+3])+'\n')

def run(source,out):
    out.mkdir(parents=True,exist_ok=True); report=[]; nodes={}
    with zipfile.ZipFile(source) as z:
        for name in z.namelist():
            if not name.lower().startswith('vehicles/russian/r01_is/normal/lod0/'): continue
            part=Path(name).stem
            if name.endswith('.visual'):
                try:
                    xml=packed(z.read(name)); (out/(part+'.xml')).write_bytes(xml)
                    tree=ET.fromstring(xml); nodes[part]=[{'name':n.findtext('identifier'),'transform':n.findtext('transform')} for n in tree.iter('node') if n.find('identifier') is not None]
                except Exception as e: report.append({'file':name,'error':str(e)})
            if not name.endswith('.primitives'): continue
            try:
                sections=dict(primitives(z.read(name)))
                for k,v in sections.items():
                    if not k.endswith('vertices'): continue
                    try:
                        fmt,p,uv,idx=read_mesh(v,sections[k[:-8]+'indices']); dest=out/(part+'_'+k.replace('.','_')+'.obj'); write_obj(dest,p,uv,idx)
                        report.append({'file':name,'section':k,'format':fmt,'vertices':len(p),'triangles':len(idx)//3,'obj':dest.name,'bounds':[[min(a),max(a)] for a in zip(*p)]})
                    except Exception as e: report.append({'file':name,'section':k,'error':str(e)})
            except Exception as e: report.append({'file':name,'error':str(e)})
    (out/'mesh_report.json').write_text(json.dumps(report,indent=2),encoding='utf-8'); (out/'nodes.json').write_text(json.dumps(nodes,indent=2),encoding='utf-8')
    print('Exported:',sum('obj' in r for r in report),'Errors:',sum('error' in r for r in report)); return int(any('error' in r for r in report) or not report)
if __name__=='__main__':
    root=Path(__file__).resolve().parents[2]; sys.exit(run(Path(sys.argv[1]) if len(sys.argv)>1 else root/'OriginProject/WorldOfTanks/Client_0.8.2/res/packages/vehicles_russian.pkg',Path(sys.argv[2]) if len(sys.argv)>2 else root/'Reports/is_uv_preview'))
