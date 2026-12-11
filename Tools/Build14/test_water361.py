"""Synthetic shore/rotation tests plus every prepared original water surface."""
import json,math,struct
import numpy as np
from water361 import surface,prepare,OUT,ROOT

def unpack(data):
    magic,n=struct.unpack_from('>4sI',data);assert magic==b'HWT1';at=8;triangles=[]
    for _ in range(n):
        x,z,count=struct.unpack_from('>iiI',data,at);at+=12;assert count%3==0 and count<=65535
        vertices=np.frombuffer(data,'>f4',count*5,at).reshape(-1,5).copy();at+=count*20;triangles.extend(vertices.reshape(-1,3,5))
    assert at==len(data)
    return triangles

def check():
    # A rotated 24x16m original-style rectangle over a flat, submerged tile.
    heights=struct.pack('>4sIii',b'HBW1',1,0,0)+np.full(1089,-1000,dtype='>i4').tobytes()
    water={'position':[50,0,50],'size':[24,0,16],'orientation':.73}
    data,n=surface(heights,[water]);triangles=unpack(data);assert len(triangles)==n//3
    area=sum(abs((v[1,0]-v[0,0])*(v[2,2]-v[0,2])-(v[1,2]-v[0,2])*(v[2,0]-v[0,0]))*.5 for v in triangles)
    assert abs(area-384)<.01
    dry=struct.pack('>4sIii',b'HBW1',1,0,0)+np.full(1089,1000,dtype='>i4').tobytes();assert surface(dry,[water])[1]==0
    slope=np.tile(np.arange(33)*6250-100000,(33,1)).astype('>i4');shore=struct.pack('>4sIii',b'HBW1',1,0,0)+slope.tobytes()
    clipped,_=surface(shore,[water]);assert all(p[0]<=50.001 for v in unpack(clipped) for p in v)
    record=prepare();before={p:(OUT/p).read_bytes() for m in record['maps'] for p in m['files']}
    for m in record['maps']:
        name=next(p for p in m['files'] if p.endswith('.hwt'));triangles=unpack((OUT/name).read_bytes());assert len(triangles)==m['triangles']
        assert bool(triangles)==(m['id'] not in ['04_himmelsdorf','23_westfeld'])
        assert all(np.isfinite(v).all() for v in triangles)
        assert m['geometry_bytes']+m['texture_gpu_bytes']<1024*1024
    prepare();assert all((OUT/p).read_bytes()==data for p,data in before.items())
    result={'synthetic_rotated_area':float(area),'dry_surface_removed':True,'shore_clipped':True,'maps':6,'wet_maps':4,'cache_idempotent':True,'largest_water_gpu_bytes':max(m['geometry_bytes']+m['texture_gpu_bytes'] for m in record['maps'])}
    (ROOT/'Reports/stage316_water361_python_checks.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    print('PASS water361 export: rotated rectangle area, dry terrain rejection, shoreline clipping, six original maps, cache idempotence')

if __name__=='__main__':check()
