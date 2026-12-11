"""Static SpeedTree v105 cache decoder. Original indexed wood/fronds and leaf-card data.
Leaf cards use a fixed orientation derived from their stored normals; wind and
camera-facing original shader behavior are not reproduced. No generated trees.
"""
import struct
import numpy as np
from ctree223 import read_billboards

def read_lods(raw):
    if len(raw)<36 or struct.unpack_from('<I',raw)[0]!=105:raise ValueError('CTREE version')
    off=36
    def u32():
        nonlocal off
        if off+4>len(raw):raise ValueError('CTREE truncated')
        n=struct.unpack_from('<I',raw,off)[0];off+=4;return n
    def array(dtype,n):
        nonlocal off
        size=np.dtype(dtype).itemsize*n
        if n<0 or off+size>len(raw):raise ValueError('CTREE array bounds')
        a=np.frombuffer(raw,dtype,n,off);off+=size;return a
    def text():
        nonlocal off
        n=u32()
        if n>512 or off+n>len(raw):raise ValueError('CTREE texture length')
        s=raw[off:off+n].decode('ascii').replace('\\','/');off+=n;return s
    def compact(v,idx,tex,alpha):
        used,inv=np.unique(idx,return_inverse=True)
        if len(used)>65535:raise ValueError('CTREE index overflow')
        return (v[used].astype(np.float32),inv.astype(np.uint16),(tex,alpha))
    result=[[],[]];info=[]
    for section,stride in [('branches',13),('fronds',13),('leaves',22)]:
        n=u32()
        if n>65535:raise ValueError('CTREE vertex limit')
        v=array('<f4',n*stride).reshape(n,stride)
        if not np.isfinite(v).all():raise ValueError('CTREE nonfinite')
        levels=u32()
        if levels>8:raise ValueError('CTREE LOD count')
        indices=[]
        for _ in range(levels):
            count=u32();ix=array('<u4',count)
            if count and ix.max()>=n:raise ValueError('CTREE index bounds')
            if section=='leaves':
                if count%3:raise ValueError('CTREE leaf index count')
                tri=ix.reshape(-1,3)
            elif count>=3:
                tri=np.column_stack((ix[:-2],ix[1:-1],ix[2:])).copy()
                tri[1::2]=tri[1::2][:,[1,0,2]]
                tri=tri[(tri[:,0]!=tri[:,1])&(tri[:,1]!=tri[:,2])&(tri[:,0]!=tri[:,2])]
            else:tri=np.empty((0,3),np.uint32)
            indices.append(tri.reshape(-1))
        tex=text();normal=text()
        info.append((section,n,[len(i)//3 for i in indices]))
        if not n or not any(len(i) for i in indices):continue
        if not tex:raise ValueError('CTREE texture absent')
        xyz=v[:,:3].copy()
        if section=='leaves':
            # v[15] is corner 0..3; size is in v[12:14]. Leaf centers and UV
            # are original. Build fixed vertical cards from original normal
            # pairs; original shader rotates cards at runtime.
            if n%4 or not np.array_equal(v[:,15],np.tile([0,1,2,3],n//4)) or not np.allclose(v.reshape(-1,4,22)[:,:,:3],v[::4,None,:3]):raise ValueError('CTREE unsupported leaf mesh')
            cards=v.reshape(-1,4,22);d=cards[:,1,3:6]-cards[:,0,3:6];d[:,1]=0
            length=np.linalg.norm(d,axis=1);bad=length<1e-5;d[bad]=[1,0,0];length[bad]=1;d/=length[:,None]
            # Match UV corners 0/1/2/3; centered static approximation; dynamic pivot/rotation not reproduced.
            xx=np.array([-.5,.5,.5,-.5],np.float32)[None,:]*cards[:,:,12]
            yy=np.array([.5,.5,-.5,-.5],np.float32)[None,:]*cards[:,:,13]
            xyz=(cards[:,:,:3]+d[:,None,:]*xx[:,:,None]);xyz[:,:,1]+=yy;xyz=xyz.reshape(-1,3)
        verts=np.column_stack((xyz,v[:,6:8]))
        for l in range(2):
            if not indices:continue
            ix=indices[min(l,len(indices)-1)]
            if len(ix):result[l].append(compact(verts,ix,tex,0 if section=='branches' else 96))
    # Last block is the original billboard. Require exact boundary to avoid guessing layout.
    if len(raw)-off<3036 or struct.unpack_from('<I',raw,off)[0]!=42:raise ValueError('CTREE unexpected billboard boundary')
    far=read_billboards(raw)
    if not result[0]:raise ValueError('CTREE empty near mesh')
    if not result[1]:result[1]=result[0]
    return result+[far],info
