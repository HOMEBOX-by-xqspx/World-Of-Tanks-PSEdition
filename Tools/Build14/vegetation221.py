"""Original vegetation discovery and explicit imported mesh pipeline. No synthetic tree fallback."""
import json, hashlib, zipfile, re, sys
from pathlib import Path, PurePosixPath
from collections import Counter
import numpy as np

def key(ref,seed):return hashlib.sha1((ref.lower().replace('\\','/')+'#'+str(seed)).encode()).hexdigest()[:16]

def survey(source,asset,xml,output,report):
    output.mkdir(parents=True,exist_ok=True); counts=Counter(); types={}
    with zipfile.ZipFile(source) as z:
        for n in z.namelist():
            if not re.fullmatch(r'[0-9a-fA-F]{8}o\.chunk',Path(n).name):continue
            for o in xml(z.read(n)).findall('speedtree'):
                ref=o.findtext('spt','');seed=int(o.findtext('seed','1')); counts[(ref,seed)]+=1
    for (ref,seed),count in sorted(counts.items()):
        k=key(ref,seed); entry={'resource':ref,'seed':seed,'instances':count,'id':k}
        try:
            data=asset.get(ref);entry.update(size=len(data),header_hex=data[:96].hex(),sha256=hashlib.sha256(data).hexdigest());(output/(k+'.spt')).write_bytes(data)
        except Exception as e:entry['error']=str(e)
        types[k]=entry
    # Include paths for all likely original tree resources, not guessed material assignments.
    candidates=[]
    for n in sorted(asset.index):
        if 'speedtree' in n or n.endswith(('.spt','.ctree','.srt','.tree')):candidates.append(n)
    report.parent.mkdir(parents=True,exist_ok=True);report.write_text(json.dumps({'unique_seeded_trees':len(types),'instances':sum(counts.values()),'trees':types,'candidate_resources':candidates},indent=2),encoding='utf8')
    # Small diagnostic archive, includes actual source SPTs (one per resource/seed) and inventory.
    archive=report.with_name('speedtree221_samples.zip')
    with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
        z.write(report,report.name)
        seen=set(); size=0
        for k,e in types.items():
            p=output/(k+'.spt')
            if 'error' in e or e['resource'] in seen or not p.is_file():continue
            if size+p.stat().st_size>20*1024*1024:break
            z.write(p,'source/'+p.name);size+=p.stat().st_size;seen.add(e['resource'])
    return types

def imported_parts(folder,ref,seed):
    """Explicit manifest produced from user-owned original tree export. XYZ Y-up, UV bottom-left."""
    k=key(ref,seed); p=folder/(k+'.json')
    if not p.is_file():raise ValueError('Original SPT geometry not exported: '+k)
    data=json.loads(p.read_text(encoding='utf8'))
    if data.get('resource')!=ref or int(data.get('seed',-1))!=seed:raise ValueError('Tree export resource/seed mismatch')
    out=[]
    for part in data['parts']:
        v=np.asarray(part['vertices'],np.float32);i=np.asarray(part['indices'],np.int64)
        if v.ndim!=2 or v.shape[1]!=5 or not len(v) or len(v)>65535 or not np.isfinite(v).all() or i.ndim!=1 or not len(i) or len(i)%3 or i.min()<0 or i.max()>=len(v):raise ValueError('Invalid tree geometry')
        v=v.copy();v[:,4]=1-v[:,4]
        tex=part['texture'];threshold=int(part.get('alpha_reference',128));out.append((v,i.astype(np.uint16),(tex,max(0,min(255,threshold)))))
    if not out:raise ValueError('Empty tree export')
    return out

if __name__=='__main__':
    from world22 import Assets,xml
    root=Path(__file__).resolve().parents[2];res=root/'OriginProject/WorldOfTanks/Client_0.8.2/res';source=res/'packages/11_murovanka.pkg';a=Assets(res,source)
    try:survey(source,a,xml,root/'Temp/SpeedTree221/source',root/'Reports/speedtree221.json')
    finally:a.close()
    print('Reports/speedtree221.json; original SPT files: Temp/SpeedTree221/source')
