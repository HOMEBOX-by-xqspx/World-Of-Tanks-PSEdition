"""Read-only inventory and extraction of legacy hangar scene resources."""
import argparse, json, re, sys, zipfile, shutil
from collections import deque, Counter
from pathlib import Path, PurePosixPath
import xml.etree.ElementTree as ET
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'WoTAssetConverter'))
try:
    from hangar27_packed import packed
except ImportError:
    packed=None

def normalize(s): return s.strip().replace('\\','/').lstrip('./').casefold()
def safe(s):
    p=PurePosixPath(s.replace('\\','/'))
    return bool(p.parts) and not p.is_absolute() and '..' not in p.parts and all(':' not in k and k not in ('.','') for k in p.parts)
def relevant(s):
    k=normalize(s)
    return (k.startswith(('spaces/hangar/','content/interface/shells/hangar/'))
        or k in {'system/data/hangar.xml','gui/flash/hangar.swf',
                 'audio/ambient_hangar_fon.fsb','audio/ambient_hangar_fx_common.fsb',
                 'scripts/client/gui/clienthangarspace.pyc',
                 'scripts/client/gui/scaleform/hangar.pyc',
                 'scripts/client/gui/scaleform/utils/hangarspace.pyc'})
REQUIRED = ['spaces/hangar/'+n for n in ('00000000o.chunk','00000000o.cdata','00aa0000i.chunk','00aa0000i.cdata','space.settings')] + ['content/interface/shells/hangar/'+n for n in ('hangar.model','hangar.visual','hangar.primitives','hangar_uv0.dds','hangar_uv1.dds','hangar_nm.dds','hangar_sm.dds')] + ['system/data/hangar.xml']
XML_EXT={'.xml','.settings','.chunk','.model','.visual','.mfm','.space','.def','.gui','.fx','.hlsl','.vso','.pso','.animation','.font','.texanim','.particle','.material','.graph','.atlas','.layout','.environment'}
EXTS=('.model','.visual','.primitives','.dds','.tga','.png','.bmp','.mfm','.xml','.settings','.spt','.ctree','.fx','.fxo','.fxh','.chunk','.cdata','.animation','.anca','.font','.gui','.swf','.jpg','.jpeg','.wav','.ogg','.mp3','.fev','.fsb','.texanim','.particle','.material','.space','.def','.atlas','.layout','.environment')

def run(res, reports, inventory_only=False):
    reports.mkdir(parents=True,exist_ok=True)
    index={}; seeds=set(); packages=[]; errors=[]; zips={}; candidates=[]
    if not res.is_dir(): raise FileNotFoundError(res)
    try:
        for p in sorted((res/'packages').glob('*.pkg')):
            try:
                z=zipfile.ZipFile(p);zips[p]=z; dedicated=p.name.casefold()=='hangar.pkg'; count=0; matches=0
                for i in z.infolist():
                    n=i.filename.replace('\\','/')
                    if i.is_dir() or not safe(n):continue
                    k=normalize(n); count+=1
                    # dedicated package overrides a shared copy, matching loose-file precedence below
                    if k not in index or dedicated:index[k]=(p,n,i.file_size)
                    if dedicated or relevant(n):seeds.add(k);matches+=1
                packages.append({'name':p.name,'entries':count,'hangar_entries':matches,'dedicated':dedicated})
            except (zipfile.BadZipFile,OSError) as e:errors.append({'package':p.name,'error':str(e)})
        for p in res.rglob('*'):
            if not p.is_file() or p.suffix.casefold()=='.pkg':continue
            n=p.relative_to(res).as_posix()
            if not safe(n):continue
            k=normalize(n);index[k]=(p,None,p.stat().st_size)
            if relevant(n):seeds.add(k)
        candidates=[{'path':index[k][1] or index[k][0].relative_to(res).as_posix(),'package':index[k][0].name if index[k][1] else 'loose','bytes':index[k][2]} for k in sorted(seeds)]
        report={'client':str(res),'packages':packages,'candidate_count':len(seeds),'candidate_bytes':sum(index[k][2] for k in seeds),'candidates':candidates,'errors':errors}
        inv=reports/'hangar27_basic_inventory.json';inv.write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding='utf-8')
        print('Packages:',len(packages),'hangar candidates:',len(seeds),'bytes:',report['candidate_bytes']);print('Inventory:',inv)
        if inventory_only:return report
        missing_core=[k for k in REQUIRED if k not in index]
        if missing_core:raise RuntimeError('Missing required basic hangar assets: '+', '.join(missing_core))
        seeds.update(REQUIRED)
        print('Extracting ordinary hangar and references...',flush=True)
        dst=reports/'hangar27_source.zip';tmp=dst.with_suffix('.tmp');pending=deque(sorted(seeds));seen=set();manifest=[];missing=set();decoded_count=0
        def resolve(ref,parent):
            ref=ref.strip().replace('\\','/');
            if not safe(ref):return None
            stem=normalize(ref); options=[stem,normalize(str(PurePosixPath(parent).parent/ref))]
            for x in tuple(options):
                if x.endswith(('.tga','.png','.bmp','.jpg')):options.append(x.rsplit('.',1)[0]+'.dds')
                if not PurePosixPath(x).suffix:options.extend(x+ext for ext in ('.visual','.model','.animation','.xml','.settings','.dds'))
            for x in options:
                if x in index:return x
            return None
        def add(ref,parent,required=False):
            k=resolve(ref,parent)
            if k:pending.append(k)
            elif required:missing.add((parent,ref))
        def references(root,parent):
            for el in root.iter():
                tag=el.tag.split('}')[-1].casefold();v=(el.text or '').strip()
                if v and len(v)<1024 and not ('\n' in v or '\r' in v):
                    if v.casefold().endswith(EXTS):add(v,parent,True)
                    elif tag in ('nodefullvisual','nodelessvisual','billboardvisual','visual','model','resource','parent','animation','texture','diffusemap','mfm','spt','space','skybox','environment','effect','skyvisual') and ('/' in v or '\\' in v):add(v,parent,True)
                for v in el.attrib.values():
                    if v.casefold().endswith(EXTS):add(v,parent,True)
        with zipfile.ZipFile(tmp,'w',zipfile.ZIP_DEFLATED,compresslevel=3,allowZip64=True) as out:
            while pending:
                k=pending.popleft()
                if k in seen:continue
                seen.add(k);p,n,size=index[k]; actual=n or p.relative_to(res).as_posix(); ext=PurePosixPath(actual).suffix.casefold()
                try:
                    # Stream large textures/audio rather than holding them all in RAM.
                    with (zips[p].open(n) if n else p.open('rb')) as src, out.open('source/'+actual,'w',force_zip64=True) as target:shutil.copyfileobj(src,target,1024*1024)
                    manifest.append({'path':actual,'package':p.name if n else 'loose','bytes':size,'seed':k in seeds})
                    if ext=='.visual':add(actual[:-7]+'.primitives',actual,True)
                    if ext=='.chunk':add(actual[:-6]+'.cdata',actual)
                    if ext=='.spt':add(actual[:-4]+'.ctree',actual)
                    if ext in XML_EXT and size<=32*1024*1024:
                        b=zips[p].read(n) if n else p.read_bytes()
                        if b[:4]==b'EN\xa1b':
                            if packed is None:raise RuntimeError('Existing Tools/WoTAssetConverter/decode.py missing')
                            b=packed(b)
                        elif not b.lstrip().startswith(b'<'):continue
                        root=ET.fromstring(b);references(root,actual);out.writestr('decoded/'+actual+'.xml',ET.tostring(root,encoding='utf-8'));decoded_count+=1
                except Exception as e:errors.append({'path':actual,'error':str(e)})
                if len(seen)%10==0:print('Processed',len(seen),'files',flush=True)
            result={'status':'partial' if errors or missing else 'ok','variant':'basic','files':manifest,'decoded_xml':decoded_count,'missing_references':[{'from':a,'ref':b} for a,b in sorted(missing)],'errors':errors,'source_bytes':sum(x['bytes'] for x in manifest),'extension_counts':dict(Counter(PurePosixPath(x['path']).suffix.casefold() for x in manifest))}
            out.writestr('manifest.json',json.dumps(result,indent=2,ensure_ascii=False))
        tmp.replace(dst);(reports/'hangar27_manifest.json').write_text(json.dumps(result,indent=2,ensure_ascii=False),encoding='utf-8')
        print('Archive:',dst,'bytes:',dst.stat().st_size,'files:',len(manifest),'unresolved:',len(missing),'errors:',len(errors));
        if any(k not in {normalize(m['path']) for m in manifest} for k in REQUIRED):raise RuntimeError('Core files failed to extract; inspect manifest')
        return result
    finally:
        for z in zips.values():z.close()

if __name__=='__main__':
    parser=argparse.ArgumentParser();root=Path(__file__).resolve().parents[2];parser.add_argument('--res',type=Path,default=root/'OriginProject/WorldOfTanks/Client_0.8.2/res');parser.add_argument('--reports',type=Path,default=root/'Reports');parser.add_argument('--inventory',action='store_true');args=parser.parse_args()
    try:run(args.res,args.reports,args.inventory)
    except Exception as e:print('ERROR:',e,file=sys.stderr);sys.exit(1)
