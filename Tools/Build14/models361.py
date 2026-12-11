"""Restore three previously rejected original boats; preserve existing IDs/spans."""
import hashlib,json,struct,zipfile,shutil
from pathlib import Path
from world22 import Assets,Batches,visual_mesh,transform,xml,norm
from collision23 import CollisionExport
from maps356 import ROOT,RES,OUT

REPORT=ROOT/'Reports/models361_conversion.json'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def prepare():
    backup=ROOT/'Backups/stage316_water361_20261206/models_before.zip'
    if not REPORT.exists() and backup.exists():
        with zipfile.ZipFile(backup) as z:
            if any(sha(OUT/p)!=hashlib.sha256(z.read(p)).hexdigest() for p in z.namelist()):raise ValueError('models361 incomplete prior transaction; inspect checkpoint before retry')
    if REPORT.exists():
        record=json.loads(REPORT.read_text(encoding='utf-8'))
        if all((OUT/p).is_file() and sha(OUT/p)==h for p,h in record['files'].items()):return record
        if any(sha(OUT/p)!=h for p,h in record['before'].items()):raise ValueError('models361 overlay changed; inspect before reapplying')
    baseline=json.loads((ROOT/'Reports/world300.json').read_text(encoding='utf-8'))
    missing={norm(p) for p in baseline['object_errors']}
    assert len(missing)==3 and all('boat' in p for p in missing)
    temp=ROOT/'Temp/Models361';temp.mkdir(exist_ok=True);source=RES/'packages/11_murovanka.pkg';asset=Assets(RES,source);batch=Batches(temp,asset);collision=CollisionExport();placements=[]
    try:
        with zipfile.ZipFile(source) as z:
            for name in z.namelist():
                if not name.lower().endswith('o.chunk'):continue
                stem=Path(name).stem;cx,cz=[int.from_bytes(bytes.fromhex(stem[i:i+4]),'big',signed=True)*100 for i in (0,4)]
                for node in xml(z.read(name)).findall('model'):
                    ref=node.findtext('resource','')
                    if norm(ref) not in missing:continue
                    parts=visual_mesh(asset,ref);m=transform(node);m[3]+=(cx,0,cz);batch.add(4,cx//100,cz//100,parts,m);collision.add(ref,parts,m)
                    placements.append({'resource':ref,'chunk':name,'transform':m.tolist()})
        assert len(placements)==3 and len(collision.boxes)==3
        batches,triangles=batch.write();allocation=batch.fit_textures(budget=2*1024*1024)
    finally:asset.close()
    names=['Model/environment.hbe','Data/collision23.hcl','Data/damage24.hds'];before={p:sha(OUT/p) for p in names}
    if not backup.exists():
        with zipfile.ZipFile(backup,'w',zipfile.ZIP_DEFLATED) as z:
            for p in names:z.write(OUT/p,p)
    old=(OUT/names[0]).read_bytes();extra=(temp/'environment.hbe').read_bytes();assert old[:4]==extra[:4]==b'HBE1'
    geometry=struct.pack('>4sI',b'HBE1',struct.unpack_from('>I',old,4)[0]+batches)+old[8:]+extra[8:]
    old=(OUT/names[1]).read_bytes();n=struct.unpack_from('>I',old,4)[0];assert old[:4]==b'HCL1' and len(old)==8+n*32
    collider=struct.pack('>4sI',b'HCL1',n+3)+old[8:]+b''.join(struct.pack('>8f',*b) for b in collision.boxes)
    old=(OUT/names[2]).read_bytes();magic,owners,ns,nt=struct.unpack_from('>4sIII',old);assert magic==b'HDS1' and owners==n
    damage=struct.pack('>4sIII',b'HDS1',n+3,ns,nt)+old[16:16+n]+bytes(3)+old[16+n:]
    for name,data in zip(names,[geometry,collider,damage]):(OUT/name).write_bytes(data)
    files={p:sha(OUT/p) for p in names}
    for name in batch.textures.values():
        dest=OUT/'Texture'/name
        if not dest.exists():shutil.copy2(temp/name,dest);files[dest.relative_to(OUT).as_posix()]=sha(dest)
    result={'restored_models':placements,'added_colliders':3,'added_batches':batches,'added_triangles':triangles,'added_geometry_bytes':batch.bytes,'new_texture_gpu_bytes':sum(allocation['textures'][Path(p).name]['vram_bytes'] for p in files if p.startswith('Texture/')),'old_owner_ids_preserved':True,'old_batch_ids_preserved':True,'before':before,'files':files}
    REPORT.write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print('models361 restored3 original boats:',batches,'batches',triangles,'triangles',flush=True)
    return result

if __name__=='__main__':prepare()
