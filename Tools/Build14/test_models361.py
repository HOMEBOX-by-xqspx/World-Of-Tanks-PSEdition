import hashlib,json,struct,zipfile
from models361 import prepare,ROOT,OUT

def check():
    record=prepare();assert len(record['restored_models'])==record['added_colliders']==3
    with zipfile.ZipFile(ROOT/'Backups/stage316_water361_20261206/models_before.zip') as z:
        before={p:z.read(p) for p in z.namelist()}
    old=before['Model/environment.hbe'];new=(OUT/'Model/environment.hbe').read_bytes();assert new[8:len(old)]==old[8:]
    assert struct.unpack_from('>I',new,4)[0]-struct.unpack_from('>I',old,4)[0]==record['added_batches']
    old=before['Data/collision23.hcl'];new=(OUT/'Data/collision23.hcl').read_bytes();assert new[8:len(old)]==old[8:] and len(new)==len(old)+3*32
    old=before['Data/damage24.hds'];new=(OUT/'Data/damage24.hds').read_bytes();_,n,ns,nt=struct.unpack_from('>4sIII',old)
    assert struct.unpack_from('>4sIII',new)==(b'HDS1',n+3,ns,nt)
    assert new[16:16+n]==old[16:16+n] and new[16+n:19+n]==bytes(3) and new[19+n:]==old[16+n:]
    snapshots={p:(OUT/p).read_bytes() for p in record['files']};prepare();assert all((OUT/p).read_bytes()==b for p,b in snapshots.items())
    result={'restored_models':3,'colliders':3,'old_geometry_preserved':True,'old_collision_ids_preserved':True,'old_damage_spans_and_tree_ids_preserved':True,'cache_idempotent':True}
    (ROOT/'Reports/stage316_models361_checks.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    print('PASS models361: three original boats/colliders, byte-exact previous geometry, owner IDs, damage spans, tree IDs and idempotence')

if __name__=='__main__':check()
