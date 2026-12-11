"""Convert the actual WoT 0.8.2 basic garage, never generate substitute geometry."""
from pathlib import Path
import io, json, struct, zipfile
import numpy as np
from PIL import Image
from world22 import xml, primitives, decode_geom, transform, apply, hbtx

SHELL='content/Interface/shells/Hangar/hangar'
CHUNK='spaces/hangar/00aa0000i.chunk'

def convert(get,out,lit=False):
    out=Path(out);out.mkdir(parents=True,exist_ok=True)
    chunk=xml(get(CHUNK)); shell=chunk.find('shell')
    if shell is None or shell.findtext('resource','').lower()!=(SHELL+'.model').lower():raise ValueError('Unexpected hangar shell')
    visual=xml(get(SHELL+'.visual')); data=dict(primitives(get(SHELL+'.primitives')))
    v,ix,groups=decode_geom(data['vertices'],data['indices'])
    v=apply(v,transform(visual.find('node'))); v=apply(v,transform(shell))
    # The interior chunk has a world translation of +50,0,+50. Work in local
    # coordinates consistently (tank and original shell centered near zero).
    uv2=np.frombuffer(data['uv2'],'<f4').reshape(-1,2)
    if uv2.shape!=(len(v),2) or not np.isfinite(uv2).all():raise ValueError('Invalid second UV stream')
    selected=[]; omitted=[]; lighting=[]
    if lit:
        # Original 11/11/10 signed normals (unit lengths verified on source).
        raw=data['vertices']; stride=(len(raw)-68)//len(v)
        if stride!=32 or not raw.startswith(b'xyznuvtb\0'):raise ValueError('Unsupported garage normal layout')
        packed=np.ndarray((len(v),),'<u4',buffer=raw,offset=80,strides=(stride,))
        normal=[]
        for shift,bits in ((0,11),(11,11),(22,10)):
            q=((packed>>shift)&((1<<bits)-1)).astype(np.int32)
            q=np.where(q>=1<<(bits-1),q-(1<<bits),q)
            normal.append(q/((1<<(bits-1))-1))
        normal=np.asarray(normal).T
        for tr in (transform(visual.find('node')),transform(shell)):
            normal=normal@np.linalg.inv(tr[:3]).T
        normal/=np.maximum(np.linalg.norm(normal,axis=1,keepdims=True),1e-6)
        lights=chunk.findall('omniLight')
        if not lights:raise ValueError('Missing garage lamps')
        # Ambient at the original noon time, plus original static omni lights.
        env=xml(get('system/data/hangar.xml'))
        keys=env.findall('.//ambientkey'); start=float(env.findtext('.//starttime','12'))
        key=min(keys,key=lambda k:abs(float(k.findtext('time'))-start))
        ambient=np.array([float(x) for x in key.findtext('colour').split()])/255
        lum=np.broadcast_to(ambient,(len(v),3)).copy()
        for lamp in lights:
            if lamp.findtext('static','false').lower()!='true':continue
            pos=np.array([float(x) for x in lamp.findtext('position').split()]);rgb=np.array([float(x) for x in lamp.findtext('colour').split()])/255
            inner=float(lamp.findtext('innerRadius'));outer=float(lamp.findtext('outerRadius'));mult=float(lamp.findtext('multiplier','1'))
            if not 0<=inner<outer:raise ValueError('Invalid lamp radius')
            delta=pos-v[:,:3];dist=np.linalg.norm(delta,axis=1)
            lambert=np.maximum(0,np.sum(normal*delta,axis=1)/np.maximum(dist,1e-6))
            atten=np.clip((outer-dist)/(outer-inner),0,1)
            lum+=((atten*lambert*mult)[:,None])*rgb
        lum=np.clip(lum,.25,1.65).astype(np.float32)
        if not np.isfinite(lum).all():raise ValueError('Invalid lighting')
    for pg in visual.findall('.//primitiveGroup'):
        k=int(pg.text.strip()); start,n,_,_=groups[k]; subset=ix[start:start+n*3]
        if len(subset)!=n*3:raise ValueError('Invalid group range')
        mat=pg.find('material'); props={(p.text or '').strip():p.findtext('Texture') for p in mat.findall('property')}
        if not props.get('diffuseMap'):
            omitted.append({'material':mat.findtext('identifier'),'triangles':n});continue
        if props['diffuseMap'].lower()!=(SHELL+'_UV0.dds').lower():raise ValueError('Unexpected diffuse map')
        used,inv=np.unique(subset,return_inverse=True)
        selected.append((v[used],inv.astype(np.uint16),'hg27_original.hbtx'))
        if lit:
            if props.get('diffuseMap2','').lower()!=(SHELL+'_UV1.dds').lower():raise ValueError('Unexpected second diffuse map')
            lighting.append(np.column_stack((uv2[used],lum[used])).astype('>f4'))
    if not selected:raise ValueError('No renderable garage geometry')
    im=Image.open(io.BytesIO(get(SHELL+'_UV0.dds'))).convert('RGB')
    original_size=im.size;im.thumbnail((1024,1024),Image.Resampling.LANCZOS)
    hbtx(out/'hg27_original.hbtx',np.asarray(im))
    with (out/'hangar27.hbe').open('wb') as f:
        f.write(struct.pack('>4sI',b'HBE1',len(selected)))
        for verts,indices,tex in selected:
            name=tex.encode('ascii');f.write(struct.pack('>6I',4,0,0,len(name),len(verts),len(indices)));f.write(name)
            f.write(verts.astype('>f4').tobytes());f.write(indices.astype('>u2').tobytes())
    if lit:
        if len(lighting)!=1:raise ValueError('Expected one dual-material shell batch')
        detail=Image.open(io.BytesIO(get(SHELL+'_UV1.dds'))).convert('RGB');detail.thumbnail((1024,1024),Image.Resampling.LANCZOS)
        hbtx(out/'hg273_detail.hbtx',np.asarray(detail))
        (out/'hangar273.hgl').write_bytes(struct.pack('>4sI',b'HGL1',len(lighting[0]))+lighting[0].tobytes())
    report={'source':SHELL,'original_vertices':len(v),'render_vertices':sum(len(p[0]) for p in selected),'triangles':sum(len(p[1])//3 for p in selected),'omitted_untextured_groups':omitted,'bounds_local':[v[:,:3].min(0).tolist(),v[:,:3].max(0).tolist()],'chunk_translation':transform(chunk)[3].tolist(),'lights_available':len(chunk.findall('omniLight')),'second_uv_available':True,'second_uv_applied':False,'texture_original_size':original_size,'texture_runtime_size':im.size,'texture_vram_bytes':im.width*im.height*4,'mesh_bytes':(out/'hangar27.hbe').stat().st_size,'authored_environment':False}
    if lit:report.update(second_uv_applied=True,light_method='offline Lambert, original static omni parameters and original ambient key; not original PC shader',lighting_vertices=len(lighting[0]),light_min=lum.min(0).tolist(),light_max=lum.max(0).tolist(),detail_size=detail.size,extra_vram_bytes=detail.width*detail.height*4+lighting[0].nbytes)
    return report

def prepare(out,res,lit=False):
    with zipfile.ZipFile(res/'packages/hangar.pkg') as scene,zipfile.ZipFile(res/'packages/shared_content.pkg') as assets,zipfile.ZipFile(res/'packages/misc.pkg') as misc:
        index={n.lower().replace('\\','/'):(z,n) for z in (assets,scene,misc) for n in z.namelist()}
        def get(ref):
            z,n=index[ref.lower()];return z.read(n)
        return convert(get,out,lit)
