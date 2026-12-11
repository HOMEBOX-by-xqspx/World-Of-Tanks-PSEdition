"""Collect source evidence for original static objects and SpeedTree. Read-only client."""
import json, zipfile, re, hashlib, sys
from pathlib import Path, PurePosixPath
from collections import Counter, deque
from world22 import Assets, xml, norm
from decode import primitives

CAP=48*1024*1024
FILE_CAP=16*1024*1024

def collect(res, destination, source=None):
    res=Path(res);destination=Path(destination);source=Path(source or res/'packages/11_murovanka.pkg')
    if not source.is_file():raise FileNotFoundError(source)
    destination.parent.mkdir(parents=True,exist_ok=True)
    a=Assets(res,source);models=Counter();trees=Counter();errors=[];samples={};seen=set();size=0
    report={'status':'ok','source':str(source),'files':samples,'errors':errors}
    try:
        with zipfile.ZipFile(source) as z:
            for n in z.namelist():
                if not re.fullmatch(r'[0-9a-fA-F]{8}o\.chunk',Path(n).name):continue
                try:
                    r=xml(z.read(n));models.update(o.findtext('resource','') for o in r.findall('model'));trees.update((o.findtext('spt',''),o.findtext('seed','1')) for o in r.findall('speedtree'))
                except Exception as e:errors.append({'chunk':n,'error':str(e)})
        report['model_instances']=dict(models);report['tree_instances']=[{'ref':r,'seed':s,'count':n} for (r,s),n in sorted(trees.items())];report['dll_names']=[str(p.relative_to(res.parent)) for p in res.parent.glob('*.dll') if 'tree' in p.name.lower()]
        # Keep native relative names and exact variants; no guessing file content.
        preferred=[r for r in sorted(models) if any(x in r.lower() for x in ('bld701_vhouse','blr002_pchurch','bld003_littlewoodshed','bld004_littlestoneshed'))]
        preferred=(preferred[:8] or [r for r,_ in models.most_common(5)])
        report['sample_models']=preferred
        tree_refs=sorted({r for r,s in trees if r}); tree_dirs={norm(str(PurePosixPath(r).parent))+'/' for r in tree_refs}
        candidates=[n for n in sorted(a.index) if any(n.startswith(d) for d in tree_dirs) or n.endswith(('.ctree','.srt','.stf','.tree'))]
        report['tree_candidate_paths']=candidates
        # Prefer SPT geometry and actual building dependencies over texture siblings.
        pending=deque((r,'speedtree') for r in tree_refs);pending.extend((r,'model') for r in preferred)
        def safe(ref):
            p=PurePosixPath(ref.replace('\\','/'));return not p.is_absolute() and '..' not in p.parts and ':' not in str(p) and bool(p.parts)
        def enqueue(ref,kind):
            if ref and safe(ref):pending.append((ref,kind))
        def get(ref):
            try:return ref,a.get(ref)
            except ValueError:
                if ref.lower().endswith(('.tga','.png','.bmp')):ref=ref.rsplit('.',1)[0]+'.dds';return ref,a.get(ref)
                raise
        with zipfile.ZipFile(destination,'w',zipfile.ZIP_DEFLATED) as out:
            def drain():
                nonlocal size
                while pending:
                    ref,kind=pending.popleft();ref=ref.strip().replace('\\','/');k=norm(ref)
                    if k in seen or not safe(ref):continue
                    seen.add(k)
                    try:
                        actual,b=get(ref);entry='source/'+actual
                        if len(b)>FILE_CAP or size+len(b)>CAP:raise ValueError('sample size limit')
                        if entry not in out.namelist():out.writestr(entry,b);size+=len(b)
                        meta={'actual':actual,'kind':kind,'size':len(b),'sha256':hashlib.sha256(b).hexdigest()};samples[ref]=meta
                        ext=Path(actual).suffix.lower()
                        if ext in ('.model','.visual','.mfm'):
                            r=xml(b);out.writestr('decoded/'+actual+'.xml',__import__('xml.etree.ElementTree',fromlist=['tostring']).tostring(r,encoding='utf-8'))
                            if ext=='.model':
                                for tag in ('nodefullVisual','nodelessVisual','billboardVisual'):
                                    v=r.findtext(tag,'').strip()
                                    if v:enqueue(v if v.lower().endswith('.visual') else v+'.visual','visual')
                            if ext=='.visual':enqueue(actual[:-7]+'.primitives','primitives')
                            for el in r.iter():
                                v=(el.text or '').strip()
                                if v.lower().endswith(('.dds','.tga','.png','.mfm')):enqueue(v,'material_dependency')
                        elif ext=='.primitives':
                            meta['sections']=[{'name':n,'size':len(d),'header_hex':d[:72].hex()} for n,d in primitives(b)]
                        elif ext in ('.spt','.ctree','.srt','.stf','.tree'):meta['header_hex']=b[:128].hex()
                    except Exception as e:errors.append({'ref':ref,'kind':kind,'error':str(e)})
            drain();pending.extend((r,'tree_related') for r in candidates if r.lower().endswith(('.dds','.tga','.png','.ctree','.srt','.stf','.tree','.spt')));drain()
            report['source_bytes']=size;report['status']='partial' if errors else 'ok';out.writestr('manifest.json',json.dumps(report,ensure_ascii=False,indent=2))
        print(f'Wrote {destination} ({destination.stat().st_size} bytes), files {len(samples)}, issues {len(errors)}')
        return report
    finally:a.close()
if __name__=='__main__':
    root=Path(__file__).resolve().parents[2];res=root/'OriginProject/WorldOfTanks/Client_0.8.2/res';collect(res,root/'Reports/world222_source_samples.zip')
