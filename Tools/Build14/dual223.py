"""Offline approximation of the two diffuse maps in BigWorld dual materials.
Rasterize UV1 onto UV2, multiply the two original color maps. No RSX shader change.
"""
import io
import numpy as np
from PIL import Image

def image(asset,ref):
    try:return Image.open(io.BytesIO(asset.get(ref))).convert('RGBA')
    except (OSError,ValueError,KeyError):return Image.open(io.BytesIO(asset.get(ref.rsplit('.',1)[0]+'.dds'))).convert('RGBA')

def bake(asset,base,second,uv1,uv2,indices,size=512):
    src=np.asarray(image(asset,base),np.float32);dst=np.asarray(image(asset,second).resize((size,size),Image.Resampling.LANCZOS)).copy()
    overlay=dst.copy();valid=np.zeros((size,size),bool); h,w=src.shape[:2]
    used_uv=uv2[np.unique(indices)]
    if not np.isfinite(used_uv).all() or used_uv.min() < -.01 or used_uv.max()>1.01:raise ValueError('UV2 is not atlas coordinates')
    for tri in indices.reshape(-1,3):
        p=uv2[tri]*size-.5; a,b,c=p; x0=max(0,int(np.floor(p[:,0].min())));x1=min(size-1,int(np.ceil(p[:,0].max())));y0=max(0,int(np.floor(p[:,1].min())));y1=min(size-1,int(np.ceil(p[:,1].max())))
        if x1<x0 or y1<y0:continue
        e=b-a;f=c-a;den=e[0]*f[1]-e[1]*f[0]
        if abs(den)<1e-8:continue
        yy,xx=np.mgrid[y0:y1+1,x0:x1+1]; X=xx-a[0];Y=yy-a[1];u=(X*f[1]-Y*f[0])/den;v=(e[0]*Y-e[1]*X)/den;mask=(u>=-1e-5)&(v>=-1e-5)&(u+v<=1+1e-5)
        if not mask.any():continue
        uv=uv1[tri[0]]+(uv1[tri[1]]-uv1[tri[0]])*u[mask,None]+(uv1[tri[2]]-uv1[tri[0]])*v[mask,None]
        x=uv[:,0]*w-.5;y=uv[:,1]*h-.5;ix=np.floor(x).astype(int);iy=np.floor(y).astype(int);fx=(x-ix)[:,None];fy=(y-iy)[:,None];rgb=(src[iy%h,ix%w]*(1-fx)+src[iy%h,(ix+1)%w]*fx)*(1-fy)+(src[(iy+1)%h,ix%w]*(1-fx)+src[(iy+1)%h,(ix+1)%w]*fx)*fy
        ys=yy[mask];xs=xx[mask];dst[ys,xs,:3]=np.clip(rgb[:,:3]*overlay[ys,xs,:3]/255,0,255).astype(np.uint8);dst[ys,xs,3]=rgb[:,3].astype(np.uint8);valid[ys,xs]=True
    if not valid.any():raise ValueError('Empty UV2 bake')
    # Pad islands by 3 texels to avoid sampling the unused overlay at edges.
    for _ in range(3):
        prev=valid.copy();old=dst.copy()
        for dy,dx in ((1,0),(-1,0),(0,1),(0,-1)):
            m=np.roll(prev,(dy,dx),(0,1))&~valid
            if dy==1:m[0,:]=False
            if dy==-1:m[-1,:]=False
            if dx==1:m[:,0]=False
            if dx==-1:m[:,-1]=False
            dst[m]=np.roll(old,(dy,dx),(0,1))[m];valid[m]=True
    return Image.fromarray(dst),float(valid.mean())
