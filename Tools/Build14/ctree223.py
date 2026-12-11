"""Read original BigWorld v105 billboard LOD, no procedural substitutes."""
import struct,re
import numpy as np

def read_billboards(raw):
    if len(raw)<3200 or struct.unpack_from('<I',raw)[0]!=105:raise ValueError('Unsupported CTREE version')
    # Tail: two length-prefixed texture paths, preceded by indexed billboard block.
    paths=list(re.finditer(rb'speedtree[\\/][^\x00\r\n]+?\.dds',raw,re.I))
    if len(paths)<4:raise ValueError('CTREE texture references missing')
    d,n=paths[-2:];end=d.start()-4
    for m in (d,n):
        if struct.unpack_from('<I',raw,m.start()-4)[0]!=len(m.group()):raise ValueError('CTREE texture length')
    if d.end()!=n.start()-4 or n.end()!=len(raw):raise ValueError('CTREE tail mismatch')
    # 42 vertices, 17 floats/vertex, one triangle-list LOD, 42 uint32 indices.
    start=end-3036
    if start<0 or struct.unpack_from('<I',raw,start)[0]!=42:raise ValueError('CTREE billboard vertex count')
    v=np.frombuffer(raw,'<f4',42*17,start+4).reshape(42,17)
    off=start+4+42*68;lod,count=struct.unpack_from('<II',raw,off)
    ix=np.frombuffer(raw,'<u4',42,off+8)
    if lod!=1 or count!=42 or not np.array_equal(ix,np.arange(42)) or not np.isfinite(v).all():raise ValueError('CTREE billboard topology')
    # Native cache V is in [-1,0], repeat sampler addresses the DDS from top.
    if not ((v[:,9]>=0)&(v[:,9]<=1)&(v[:,10]>=-1)&(v[:,10]<=0)).all():raise ValueError('CTREE UV range')
    # Three original vertical planes out of six directions. Opposite directions
    # would be coplanar and cause z-fighting. Original top plane omitted.
    vv=np.column_stack((v[:18,:3],v[:18,9],v[:18,10]+1)).astype(np.float32)
    tex=d.group().decode('ascii').replace('\\','/')
    if not 'diffuse' in tex.lower():raise ValueError('CTREE diffuse path')
    return [(vv,np.arange(18,dtype=np.uint16),(tex,96))]

def original_parts(asset,ref):
    return read_billboards(asset.get(ref.rsplit('.',1)[0]+'.ctree'))
