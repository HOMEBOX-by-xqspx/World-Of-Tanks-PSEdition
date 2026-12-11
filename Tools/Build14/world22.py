"""Offline preparation for stages 18-22. No writes to original client."""
import io, math, re, struct, zipfile, zlib, json, hashlib, sys, random, os
from pathlib import Path
from collections import Counter, defaultdict
import xml.etree.ElementTree as ET
import numpy as np
from PIL import Image
from bake_terrain17 import height_tiles, signed, layers, seams, norm
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'WoTAssetConverter'))
from decode import packed, primitives
from vegetation221 import survey, imported_parts
from ctree223 import original_parts
from dual223 import bake as bake_dual
from ctree224 import read_lods

def xml(b): return ET.fromstring(packed(b) if b[:4]==b'EN\xa1b' else b)
def hbtx(path,a):
    a=np.asarray(a,dtype=np.uint8);h,w=a.shape[:2];path.write_bytes(struct.pack('>4sHH',b'HBTX',w,h)+a[:,:,:3].tobytes())
def readtex(path):
    b=path.read_bytes();m,w,h=struct.unpack_from('>4sHH',b)
    if m==b'HBAR' and len(b)==8+w*h*4:return np.frombuffer(b[8:],np.uint8).reshape(h,w,4)[:,:,1:].copy()
    if m!=b'HBTX' or len(b)!=8+w*h*3:raise ValueError('HBTX '+str(path))
    return np.frombuffer(b[8:],np.uint8).reshape(h,w,3).copy()

def lighting(cdata,h,size):
    # AO uses neutral value 127 in supplied samples. Horizon data stores two angles;
    # the linear encoding and fixed 45-degree sun are provisional, not engine parity.
    with zipfile.ZipFile(io.BytesIO(cdata)) as q:
        ao=q.read('terrain2/ambientOcclusion');im=Image.open(io.BytesIO(ao[ao.index(b'\x89PNG\r\n\x1a\n'):])).convert('L')
        ao=np.asarray(im.resize((size,size),Image.Resampling.BILINEAR),dtype=np.float32)
        raw=q.read('terrain2/horizonShadows');d=zlib.decompress(raw[12:]);m,w,hh,bpp,version,*_=struct.unpack_from('<4s7I',d)
        if m!=b'shd\0' or bpp!=32 or version!=1 or len(d)!=32+w*hh*4:raise ValueError('Horizon header')
        a=np.frombuffer(d[32:],'<u2').reshape(hh,w,2).astype(np.float32)/65535
        sun=.25 # fixed 45 degrees on 0..pi interval (experimental)
        vis=((a[:,:,0]<=sun)&(a[:,:,1]>=sun)).astype(np.float32)
        vis=np.asarray(Image.fromarray(vis).resize((size,size),Image.Resampling.BILINEAR))
    dz,dx=np.gradient(h,3.125); nd=(.5*dx+.82-.27*dz)/np.sqrt(1+dx*dx+dz*dz);nd=np.clip(nd,0,1)
    nd=np.asarray(Image.fromarray(nd).resize((size,size),Image.Resampling.BILINEAR))
    # Conservative ambient floor, no dynamic lighting.
    factor=(.70+.30*nd*(.4+.6*vis))*np.clip(.88+ao/127*.12,.88,1.08)
    return factor, float(vis.mean())

class Assets:
    def __init__(self,res,source):
        self.index={};self.zips={};self.res=res;self.material_diagnostics=[];self.generated={};self.dual_cache={}
        for p in sorted((res/'packages').glob('*.pkg'),key=lambda p:(p!=source,p.name)):
            try:
                z=zipfile.ZipFile(p);self.zips[p]=z
                for n in z.namelist():
                    if n.lower().endswith(('.model','.visual','.primitives','.dds','.tga','.png','.mfm','.xml','.settings','.spt','.ctree','.srt','.tree','.stf')):self.index.setdefault(norm(n),(p,n))
            except zipfile.BadZipFile:pass
        for p in res.rglob('*'):
            if p.is_file() and p.suffix.lower() in ('.model','.visual','.primitives','.dds','.tga','.png','.mfm','.xml','.settings','.spt','.ctree','.srt','.tree','.stf'):self.index[norm(p.relative_to(res).as_posix())]=(p,None)
    def get(self,ref):
        key=norm(ref)
        if key in self.generated:return self.generated[key]
        if key not in self.index:raise ValueError('missing '+ref)
        p,n=self.index[key];return self.zips[p].read(n) if n else p.read_bytes()
    def close(self):
        for z in self.zips.values():z.close()

def transform(node):
    s=node.findtext('transform','');a=[float(x) for x in s.split()]
    if len(a)!=12 or not all(math.isfinite(x) for x in a):raise ValueError('invalid transform')
    return np.array(a,dtype=np.float32).reshape(4,3)

def apply(v,m):
    v=v.copy();v[:,:3]=v[:,:3]@m[:3]+m[3];return v

def decode_geom(v,i):
    fmt=v[:64].split(b'\0')[0].decode('ascii');n=struct.unpack_from('<I',v,64)[0]
    stride=(len(v)-68)//n if n else 0
    allowed={'xyznuv':(24,32),'xyznuvtb':(32,56),'xyznuvi':(28,36),'xyznuviiiwwtb':(37,)}
    if stride not in allowed.get(fmt,()):raise ValueError('unsupported layout '+fmt+' stride '+str(stride))
    uv_offset=24 if (fmt,stride) in (('xyznuv',32),('xyznuvtb',56),('xyznuvi',36)) else 16
    if not stride or not n or n>65535 or len(v)!=68+n*stride:raise ValueError('unsupported layout '+fmt)
    a=np.ndarray((n,3),'<f4',buffer=v,offset=68,strides=(stride,4));uv=np.ndarray((n,2),'<f4',buffer=v,offset=68+uv_offset,strides=(stride,4))
    verts=np.column_stack((a,uv)).astype(np.float32);
    if os.environ.get("WOT_OBJECT_FLIP_V","0") == "1":verts[:,4]=1-verts[:,4]
    typ=i[:64].split(b'\0')[0];cnt,groups=struct.unpack_from('<II',i,64);step={b'list':2,b'list32':4}.get(typ)
    if not step or cnt%3 or len(i)!=72+cnt*step+groups*16:raise ValueError('index layout')
    idx=np.frombuffer(i,dtype='<u2' if step==2 else '<u4',count=cnt,offset=72)
    if not cnt or idx.max()>=n or not np.isfinite(verts).all():raise ValueError('mesh invalid')
    gr=[struct.unpack_from('<4I',i,72+cnt*step+k*16) for k in range(groups)]
    return verts,idx,gr

def visual_mesh(asset,ref):
    if ref.lower().endswith('.model'):
        r=xml(asset.get(ref));visual=r.findtext('nodefullVisual') or r.findtext('nodelessVisual') or r.findtext('billboardVisual')
        if not visual:raise ValueError('model visual absent '+ref)
        ref=visual if visual.lower().endswith('.visual') else visual+'.visual'
    root=xml(asset.get(ref));primitive_ref=root.findtext('primitivesName') or ref[:-7]
    data=dict(primitives(asset.get(primitive_ref if primitive_ref.endswith('.primitives') else primitive_ref+'.primitives')))
    result=[]
    # Normal models can contain both intact and destroyed variants in one mesh.
    # Only exclude d_* when a matching n_* exists; keep textured shared s_*.
    ids={m.findtext('identifier','') for m in root.findall('.//primitiveGroup/material')}
    intact='/normal/' in ref.lower()
    nodes={}
    def collect(node,parent):
        local=np.eye(4,dtype=np.float32)
        if node.findtext('transform'):local[:,:3]=transform(node)
        matrix=local@parent;nodes[node.findtext('identifier','')]=matrix[:,:3]
        for child in node.findall('node'):collect(child,matrix)
    for node in root.findall('node'):collect(node,np.eye(4,dtype=np.float32))
    for rs in root.findall('renderSet'):
        node=rs.findtext('node');rootnode=root.find('node');mat=np.eye(4,3,dtype=np.float32)
        if node in nodes:mat=nodes[node]
        elif node and node!='Scene Root':raise ValueError('unsupported visual node '+str(node))
        for g in rs.findall('geometry'):
            def section(tag,suffix):
                name=g.findtext(tag,'');matches=[k for k in data if k.endswith(suffix)]
                if name in data:return data[name]
                if len(matches)==1:return data[matches[0]]
                raise ValueError('ambiguous section '+name)
            v,ix,groups=decode_geom(section('vertices','vertices'),section('primitive','indices'));v=apply(v,mat)
            for pg in g.findall('primitiveGroup'):
                k=int((pg.text or '0').strip());start,num,_,_=groups[k];sel=ix[start:start+num*3]
                if len(sel)!=num*3 or not len(sel):raise ValueError('invalid primitive group')
                material=pg.find('material');mfm=material.findtext('mfm') if material is not None else None
                ident=material.findtext('identifier','') if material is not None else ''
                if intact and ident.startswith('d_') and ('n_'+ident[2:]) in ids:continue
                if material is not None and not mfm and not material.findtext('fx') and not list(material.iter('property')):continue
                props={}
                if mfm:
                    inherited=xml(asset.get(mfm));props.update({(p.text or '').strip().lower():p for p in inherited.iter('property')})
                if material is not None:props.update({(p.text or '').strip().lower():p for p in material.iter('property')})
                tex=next((props[k].findtext('Texture') for k in ('diffusemap','diffusetexture') if k in props and props[k].findtext('Texture')),None)
                alpha=props.get('alphatestenable'); enabled=alpha is not None and alpha.findtext('Bool','false').lower() in ('true','1')
                ar=props.get('alphareference');threshold=max(0,min(255,int(ar.findtext('Int','128')))) if enabled and ar is not None else (128 if enabled else 0)
                if not tex:raise ValueError('no diffuse texture '+ref)
                second=props.get('diffusemap2');second=second.findtext('Texture') if second is not None else None
                def append_part(verts,indices,texture):
                    if not len(indices):return
                    used,inv=np.unique(indices,return_inverse=True)
                    if hasattr(asset,'material_diagnostics'):
                        asset.material_diagnostics.append({'visual':ref,'group':k,'texture':texture,'alpha_reference':threshold,'mfm':mfm,'uv_min':verts[used,3:].min(axis=0).tolist(),'uv_max':verts[used,3:].max(axis=0).tolist(),'triangles':len(indices)//3})
                    result.append((verts[used],inv.astype(np.uint16),(texture,threshold)))
                if second and 'uv2' in data and len(data['uv2'])==len(v)*8 and os.environ.get('WOT_DUAL_BAKE','0')=='1':
                    try:
                        uv2=np.frombuffer(data['uv2'],'<f4').reshape(-1,2).copy()
                        if os.environ.get('WOT_OBJECT_FLIP_V','0')=='1':uv2[:,1]=1-uv2[:,1]
                        good=np.isfinite(uv2).all(axis=1)&(uv2>=-.001).all(axis=1)&(uv2<=1.001).all(axis=1)
                        tri=sel.reshape(-1,3);ok=good[tri].all(axis=1)
                        cache_key=(ref,tex,second,g.findtext('vertices'),g.findtext('primitive'))
                        if ok.any() and cache_key not in asset.dual_cache:
                            matched=[]
                            for pg2 in g.findall('primitiveGroup'):
                                m2=pg2.find('material')
                                if m2 is None:continue
                                p2={(p.text or '').strip().lower():p.findtext('Texture') for p in m2.iter('property')}
                                ident2=m2.findtext('identifier','')
                                if intact and ident2.startswith('d_') and ('n_'+ident2[2:]) in ids:continue
                                if p2.get('diffusemap')==tex and p2.get('diffusemap2')==second:
                                    start2,num2,_,_=groups[int((pg2.text or '0').strip())];t=ix[start2:start2+num2*3].reshape(-1,3);matched.append(t[good[t].all(axis=1)].reshape(-1))
                            matched=[m for m in matched if len(m)]
                            if not matched:matched=[tri[ok].reshape(-1)]
                            im,coverage=bake_dual(asset,tex,second,v[:,3:],uv2,np.concatenate(matched));buf=io.BytesIO();im.save(buf,format='PNG')
                            name='@dual/'+hashlib.sha1(repr(cache_key).encode()).hexdigest()+'.png';asset.generated[norm(name)]=buf.getvalue();asset.dual_cache[cache_key]=name
                            asset.material_diagnostics.append({'visual':ref,'dual_baked':name,'base':tex,'secondary':second,'coverage':coverage})
                        if ok.any():
                            vv=v.copy();vv[:,3:]=np.clip(uv2,0,1);append_part(vv,tri[ok].reshape(-1),asset.dual_cache[cache_key])
                        if (~ok).any():
                            append_part(v,tri[~ok].reshape(-1),tex)
                            asset.material_diagnostics.append({'visual':ref,'group':k,'dual_fallback_triangles':int((~ok).sum()),'reason':'UV2 outside unit atlas; preserve original UV1'})
                        continue
                    except (ValueError,OSError,KeyError,IndexError) as e:
                        asset.material_diagnostics.append({'visual':ref,'dual_error':str(e)})
                append_part(v,sel,tex)
    if not result:raise ValueError('empty visual '+ref)
    return result

def ground(h,x,z):
    i=max(0,min(15,int(x/6.25)));j=max(0,min(15,int(z/6.25)));u=max(0,min(1,x/6.25-i));v=max(0,min(1,z/6.25-j));a,b,c,d=h[j*2,i*2],h[j*2,i*2+2],h[j*2+2,i*2],h[j*2+2,i*2+2]
    return float(a+(b-a)*u+(c-a)*v if u+v<=1 else d+(c-d)*(1-u)+(b-d)*(1-v))

class Batches:
    def __init__(self,out,asset,budget=24*1024*1024):self.out=out;self.asset=asset;self.budget=budget;self.groups=defaultdict(list);self.textures={};self.bytes=0;self.texbytes=0;self.texture_report={};self.damage_spans=[]
    def texture(self,ref):
        if ref in self.textures:return self.textures[ref]
        original=ref
        ref,alpha=ref if isinstance(ref,tuple) else (ref,0)
        name='env_'+hashlib.sha1(repr(original).encode()).hexdigest()[:16]+(f'_a{alpha:03d}' if alpha else '')+'.hbtx'
        palette={'@leaf':(73,100,46),'@trunk':(96,72,46),'@grass':(105,119,61),'@sky':(0,0,0)}
        if ref in palette:
            im=Image.new('RGB',(16,16),palette[ref])
            if ref=='@sky':
                a=np.linspace(0,1,128)[:,None,None];im=Image.fromarray(np.uint8(np.tile(np.array([75,125,184])*(1-a)+np.array([170,190,199])*a,(1,16,1))))
        else:
            try:im=Image.open(io.BytesIO(self.asset.get(ref))).convert('RGBA')
            except (ValueError,OSError):
                im=Image.open(io.BytesIO(self.asset.get(ref.rsplit('.',1)[0]+'.dds'))).convert('RGBA')
            im.thumbnail((1024,1024) if 'compositemap_diffuse' in ref.lower() else ((512,512) if alpha==0 else (256,256)),Image.Resampling.LANCZOS)
            dims=tuple(max(16,2**int(math.floor(math.log2(d)))) for d in im.size)
            if im.size!=dims:im=im.resize(dims,Image.Resampling.LANCZOS)
        # Stage 22.1 hotfix: stage full textures first; fit the entire set after
        # geometry is collected. No first-come-first-served exhaustion.
        if alpha:
            a=np.asarray(im.convert('RGBA'));(self.out/name).write_bytes(struct.pack('>4sHH',b'HBA4',im.width,im.height)+a.tobytes())
        else:hbtx(self.out/name,np.asarray(im.convert('RGB')))
        self.texture_report[name]={'resource':ref,'alpha_reference':alpha,'original_size':list(im.size),'size':list(im.size)}
        self.textures[original]=name;return name
    def fit_textures(self,budget=40*1024*1024,extra_used=()):
        # Count only referenced textures; a rejected mesh can leave unused staged files.
        used={key[3] for key in self.groups}|set(extra_used)
        for name in list(self.texture_report):
            if name not in used:
                (self.out/name).unlink(missing_ok=True);del self.texture_report[name]
        def cost(e):return e['size'][0]*e['size'][1]*4
        self.texbytes=sum(cost(e) for e in self.texture_report.values())
        initial=self.texbytes
        # Reduce the largest images first. Plan dimensions before resampling,
        # to avoid repeated filtering and ensure predictable memory use.
        while self.texbytes>budget:
            candidates=[(cost(e),name) for name,e in self.texture_report.items() if max(e['size'])>16 and ('compositemap_diffuse' not in e['resource'].lower() or max(e['size'])>1024)]
            if not candidates:raise ValueError(f'environment texture budget: {self.texbytes} bytes at minimum size, limit {budget}')
            _,name=max(candidates);e=self.texture_report[name];old=cost(e)
            e['size']=[max(16,d//2) for d in e['size']]
            self.texbytes+=cost(e)-old
        reduced=0
        for name,e in sorted(self.texture_report.items()):
            path=self.out/name;raw=path.read_bytes();magic,w,h=struct.unpack_from('>4sHH',raw)
            mode={b'HBTX':'RGB',b'HBA4':'RGBA'}.get(magic)
            if mode is None or len(raw)!=8+w*h*len(mode):raise ValueError('Invalid staged texture '+name)
            if [w,h]!=e['original_size']:raise ValueError('Invalid staged dimensions '+name)
            if e['size']!=[w,h]:
                im=Image.frombytes(mode,(w,h),raw[8:]).resize(tuple(e['size']),Image.Resampling.LANCZOS)
                path.write_bytes(struct.pack('>4sHH',magic,*im.size)+im.tobytes());reduced+=1
            e['vram_bytes']=cost(e)
        # Forget discarded entries in case the instance is reused.
        self.textures={ref:name for ref,name in self.textures.items() if name in used}
        print(f'Environment textures: {len(used)}, reduced: {reduced}, VRAM: {initial} -> {self.texbytes} / {budget} bytes',flush=True)
        return {'budget_bytes':budget,'before_bytes':initial,'after_bytes':self.texbytes,'unique_textures':len(used),'reduced_textures':reduced,'textures':self.texture_report}
    def add(self,kind,tx,tz,parts,m,owner=-1,variant=0):
        ready=[]
        for v,i,ref in parts:
            tex=self.texture(ref);v=apply(v,m)
            if not np.isfinite(v).all():raise ValueError('nonfinite transformed geometry')
            ready.append((tex,v,i))
        cost=sum(v.nbytes+i.nbytes for _,v,i in ready)
        if self.bytes+cost>self.budget-(0 if kind==6 else 64*1024):raise ValueError('environment geometry budget')
        self.bytes+=cost
        for tex,v,i in ready:self.groups[kind,tx,tz,tex].append((v,i,owner,variant))
    def write(self):
        b=[];tri=0;self.damage_spans=[]
        for (kind,x,z,tex),parts in sorted(self.groups.items()):
            vs=[];ix=[];n=0;first=0
            def flush():
                if not n:return
                v=np.concatenate(vs);i=np.concatenate(ix);t=tex.encode('ascii');b.append(struct.pack('>IiiIII',kind,x,z,len(t),len(v),len(i))+t+v.astype('>f4').tobytes()+i.astype('>u2').tobytes())
            for v,i,owner,variant in parts:
                if n+len(v)>60000:flush();vs=[];ix=[];n=0;first=0
                if owner>=0:self.damage_spans.append((owner,len(b),first,len(i),variant))
                vs.append(v);ix.append(i.astype(np.uint32)+n);n+=len(v);first+=len(i);tri+=len(i)//3
            flush()
        (self.out/'environment.hbe').write_bytes(struct.pack('>4sI',b'HBE1',len(b))+b''.join(b));return len(b),tri

def run(source,res,runtime,out,report,lighting_on=True,objects_on=True,flora_on=True,sky_on=True,partial=False,static_lod=0,geometry_budget=24*1024*1024,terrain_prepared=False):
    out.mkdir(parents=True,exist_ok=True);hs=height_tiles(runtime/'murovanka.hbw');stats={'stages':[18,19,20,21,22,221,222,223,224],'object_flip_v':os.environ.get('WOT_OBJECT_FLIP_V','0'),'tree_mode':'original CTREE indexed branches/fronds + static leaf cards; distant billboard; no procedural proxies','tiles':len(hs),'lighting':lighting_on,'objects':objects_on,'flora':flora_on,'sky':sky_on,'texture_pool_bytes':(100*64**2+9*512**2+16*256**2+24*128**2)*4,'object_errors':{},'counts':{},'horizon_mode':'experimental fixed sun at normalized .25; AO neutral 127'}
    from collision23 import CollisionExport
    combat=os.environ.get("WOT_STAGE")=="24"; physics=os.environ.get("WOT_STAGE") in ("23","24"); collision=CollisionExport(); damage_types={}; tree_owners=[]; crash_errors={}; pending_crash=[]
    asset=Assets(res,source);batch=Batches(out,asset,geometry_budget);counts=Counter();err=defaultdict(lambda:{'count':0,'reason':''});cache={};maps={};grass_masks={};placements=[];tree_modes={};tree_meshes={};tree_instances=[]
    collision_parts={};stats['static_lod_limit']=static_lod;stats['geometry_budget']=geometry_budget;stats['static_lod_sources']={}
    root=Path(__file__).resolve().parents[2];tree_folder=root/'Temp/SpeedTree221/converted'; flora={}
    if flora_on:
        survey(source,asset,xml,root/'Temp/SpeedTree221/source',report.with_name('speedtree221.json'))
        try:
            for e in xml(asset.get(f'spaces/{source.stem}/flora.xml')).findall('ecotypes/grass'):
                ref=e.findtext('texture','');refs=[v.text.strip() for v in e.iter('visual') if v.text and v.text.strip().lower().endswith('.visual')]
                if ref and refs:flora[norm(ref)]=refs
        except Exception as e:stats['flora_config_error']=str(e)
        for ref in sorted({r for refs in flora.values() for r in refs}):
            try:
                parts=visual_mesh(asset,ref);cache[ref]=parts
                for _,_,tex in parts:batch.texture(tex)
            except Exception as e:cache[ref]=str(e)
    try:
        with zipfile.ZipFile(source) as z:
            data={Path(n).stem.lower():n for n in z.namelist() if re.fullmatch('[0-9a-fA-F]{8}o\\.cdata',Path(n).name)}
            chunks={Path(n).stem.lower():n for n in z.namelist() if re.fullmatch('[0-9a-fA-F]{8}o\\.chunk',Path(n).name)}
            if not partial and (set(hs)-data.keys() or set(hs)-chunks.keys()):raise ValueError('missing chunks')
            for name,h in sorted(hs.items()):
                raw=z.read(data[name]);a=readtex(out/(name+('.hbar' if terrain_prepared else '.hbtx')))
                if a.shape[:2]!=(512,512):raise ValueError('Stage 22 requires 512 bake')
                if lighting_on and not terrain_prepared:
                    try:
                        f,vis=lighting(raw,h,512);a=np.clip(np.rint(a*f[:,:,None]),0,255).astype(np.uint8);counts['lit_tiles']+=1
                    except (KeyError,ValueError,OSError,zlib.error,struct.error) as e:
                        stats.setdefault('lighting_errors',{})[name]=str(e);counts['unlit_tiles']+=1
                maps[name]=a
                if flora_on:grass_masks[name]=[(norm(ref),np.asarray(m,dtype=np.float32)/255) for ref,_,_,m in layers(raw) if norm(ref) in flora]
                if name not in chunks:continue
                x,zz=signed(name[:4]),signed(name[4:8]);root=xml(z.read(chunks[name]))
                for obj in root:
                    if obj.tag not in ('model','speedtree'):
                        counts['other_'+obj.tag]+=1;continue
                    ref=obj.findtext('resource' if obj.tag=='model' else 'spt','');counts[obj.tag+'_found']+=1
                    try:
                        m=transform(obj);m[3]+=(x*100,0,zz*100)
                        placements.append({'kind':obj.tag,'resource':ref,'chunk':name,'transform':m.tolist()})
                        if obj.tag=='model' and objects_on:
                            if ref not in cache:
                                try:
                                    cache[ref]=visual_mesh(asset,ref);collision_parts[ref]=cache[ref]
                                    level=ref;cost=lambda parts:sum(v.nbytes+i.nbytes for v,i,t in parts)
                                    for _ in range(static_lod):
                                        parent=xml(asset.get(level)).findtext('parent')
                                        if not parent:break
                                        level=parent if parent.endswith('.model') else parent+'.model'
                                        try:
                                            candidate=visual_mesh(asset,level)
                                            if cost(candidate)<cost(cache[ref]):cache[ref]=candidate;stats['static_lod_sources'][ref]=level
                                        except (ValueError,KeyError,OSError):pass # Incomplete regional LOD: retain valid original detail.
                                except Exception as e:cache[ref]=str(e)
                            parts=cache[ref]
                            if isinstance(parts,str):
                                if physics and '/bbox/' in ref.lower() and parts.startswith('empty visual'):
                                    model=xml(asset.get(ref));lo=[float(v) for v in model.findtext('visibilityBox/min').split()];hi=[float(v) for v in model.findtext('visibilityBox/max').split()]
                                    vertices=np.array([[xx,yy,zz,0,0] for xx in (lo[0],hi[0]) for yy in (lo[1],hi[1]) for zz in (lo[2],hi[2])],np.float32)
                                    collision.add(ref,[(vertices,np.array([],np.uint16),'')],m);counts['original_collision_only_walls']+=1;continue
                                raise ValueError(parts)
                            owner=-1
                            if combat:
                                # First add intact geometry; collision IDs must match only successful objects.
                                # Precompute texture/geometry validation before registering collider.
                                before=len(collision.boxes)
                                batch.add(4,x,zz,parts,m,owner=before)
                                owner=collision.add(ref,collision_parts.get(ref,parts),m)
                                if owner is None:
                                    # No collider: clear provisional ownership of just-added parts.
                                    for v,i,t in parts:
                                        key=(4,x,zz,batch.texture(t)); entries=batch.groups[key]
                                        for j in range(len(entries)-1,-1,-1):
                                            vv,ii,oo,variant=entries[j]
                                            if oo!=before:break
                                            entries[j]=(vv,ii,-1,variant)
                                else:
                                    name=norm(ref)
                                    if '/normal/' in name and ('gatesandfences/' in name):damage_types[owner]=1
                                    elif '/normal/' in name and ('/buildings/' in name or '/buildingsrare/' in name):
                                        candidate=ref.replace('/normal/','/crash/').rsplit('.',1)[0]+'_crash.model'
                                        try:
                                            if candidate not in cache:
                                                try:cache[candidate]=visual_mesh(asset,candidate)
                                                except Exception as e:cache[candidate]=str(e)
                                            broken=cache[candidate]
                                            if isinstance(broken,str):raise ValueError(broken)
                                            pending_crash.append((ref,owner,x,zz,broken,m.copy()))
                                        except (ValueError,OSError,KeyError,IndexError,struct.error) as e:crash_errors[ref]=str(e)
                            else:
                                batch.add(4,x,zz,parts,m)
                                if physics:collision.add(ref,parts,m)
                            counts['models_rendered']+=1
                        elif obj.tag=='speedtree' and flora_on:
                            seed=int(obj.findtext('seed','1'));k=norm(ref)
                            if k not in tree_meshes:
                                try:
                                    lods,detail=read_lods(asset.get(ref.rsplit('.',1)[0]+'.ctree'))
                                    converted=[[(v,i,batch.texture(t)) for v,i,t in level] for level in lods]
                                    tree_meshes[k]=(converted,detail,lods[2])
                                except (ValueError,OSError,KeyError,struct.error) as e:tree_meshes[k]=str(e)
                            owner=-1
                            if combat and not any(s in k for s in ('bush','shrub','sedge','grass')):owner=len(collision.boxes)
                            if isinstance(tree_meshes[k],str):
                                # A supported original billboard is retained if the close decoder rejects the file.
                                batch.add(5,x,zz,original_parts(asset,ref),m,owner=owner);counts['tree_billboard_only']+=1
                            else:
                                batch.add(10,x,zz,tree_meshes[k][2],m,owner=owner)
                                tree_owners.append(owner);tree_instances.append((k,m.copy(),x,zz));counts['tree_mesh_instances']+=1
                            counts['original_trees_rendered']+=1
                            if physics:
                                tid=collision.add(ref,[],m,tree=True)
                                if combat and tid is not None:damage_types[tid]=2
                    except (ValueError,OSError,KeyError,IndexError,struct.error) as e:
                        err[ref]['count']+=1;err[ref]['reason']=str(e)
            stats['seams']=seams(maps)
            for name,a in maps.items():
                hbtx(out/(name+'.hbtx'),a)
                for size in (256,128,64):hbtx(out/(name+f'_{size}.hbtx'),np.asarray(Image.fromarray(a).resize((size,size),Image.Resampling.BOX)))
            # Use only original flora meshes and diffuse/alpha textures from flora.xml.
            if flora_on:
                for name,h in hs.items():
                    masks=grass_masks[name];x,zz=signed(name[:4]),signed(name[4:8]);rng=random.Random(int(name[:8],16))
                    if not masks:continue
                    for _ in range(100):
                        xx,yy=rng.uniform(0,100),rng.uniform(0,100)
                        weights=[float(a[min(a.shape[0]-1,int(yy/100*a.shape[0])),min(a.shape[1]-1,int(xx/100*a.shape[1]))]) for _,a in masks]
                        total=sum(weights)
                        if total<=0 or rng.random()>min(1,total):continue
                        ref=rng.choice(flora[rng.choices([r for r,_ in masks],weights=weights,k=1)[0]])
                        try:
                            if ref not in cache:
                                try:cache[ref]=visual_mesh(asset,ref)
                                except Exception as e:cache[ref]=str(e)
                            if isinstance(cache[ref],str):raise ValueError(cache[ref])
                            angle=rng.uniform(0,math.tau);c=math.cos(angle);sn=math.sin(angle);scale=rng.uniform(.8,1.2)
                            m=np.array([[c,0,-sn],[0,1,0],[sn,0,c],[xx+x*100,ground(h,xx,yy),yy+zz*100]],np.float32);m[:3]*=scale
                            batch.add(7,x,zz,cache[ref],m);counts['original_grass_clumps']+=1
                        except (ValueError,OSError,KeyError,IndexError,struct.error) as e:
                            err[ref]['count']+=1;err[ref]['reason']=str(e)
            if sky_on:
                original=False
                try:
                    settings=xml(asset.get(f'spaces/{source.stem}/space.settings'));skyref=settings.findtext('skyDome');stats['original_sky_reference']=skyref;stats['original_sky_settings']=settings.findtext('timeOfDay')
                    parts=visual_mesh(asset,skyref);radius=max(float(np.linalg.norm(v[:,:3],axis=1).max()) for v,_,_ in parts)
                    if not radius>0:raise ValueError('sky radius')
                    m=np.eye(4,3,dtype=np.float32);m[:3]*=600/radius;batch.add(6,0,0,parts,m);original=True
                except Exception as e:stats['sky_reference_error']=str(e)
                if not original:
                    v=[];ix=[];n=32;rows=12
                    for j in range(rows+1):
                        el=math.pi/2-j*math.pi/rows
                        for i in range(n+1):
                            a=i*math.tau/n;v.append([600*math.cos(el)*math.sin(a),600*math.sin(el),600*math.cos(el)*math.cos(a),i/n,min(1,j/(rows/2))])
                    for j in range(rows):
                        for i in range(n):a=j*(n+1)+i;c=a+n+1;ix.extend([a,c,a+1,a+1,c,c+1])
                    batch.add(6,0,0,[(np.array(v,np.float32),np.array(ix,np.uint16),'@sky')],np.eye(4,3,dtype=np.float32))
                stats['sky_mode']='original static mesh' if original else 'gradient dome fallback'
            # Multiplicative blob RGB. White outside -> no change; no shader changes.
            u=np.linspace(-1,1,64);xx,yy=np.meshgrid(u,u);f=1-.50*np.clip((1-xx*xx-yy*yy)*2,0,1)**2;hbtx(out/'blob22.hbtx',np.repeat(np.uint8(f[:,:,None]*255),3,axis=2))
            if combat:
                # Original scene gets priority over optional damaged variants.
                for ref,owner,x,z,parts,m in pending_crash:
                    try:batch.add(4,x,z,parts,m,owner=owner,variant=1);damage_types[owner]=3
                    except (ValueError,OSError,KeyError,IndexError,struct.error) as e:crash_errors[ref]=str(e)
            used_keys=sorted({k for k,_,_,_ in tree_instances});shared=set();payload=[struct.pack('>4sI',b'HTR1',len(used_keys))];tree_bytes=0
            for k in used_keys:
                lods,detail,_=tree_meshes[k]
                for level in lods:
                    payload.append(struct.pack('>I',len(level)))
                    for v,i,tex in level:
                        t=tex.encode('ascii');payload.append(struct.pack('>III',len(t),len(v),len(i))+t+v.astype('>f4').tobytes()+i.astype('>u2').tobytes());shared.add(tex);tree_bytes+=v.nbytes+i.nbytes
            if tree_bytes>4*1024*1024:raise ValueError('Shared tree geometry budget')
            keys={k:i for i,k in enumerate(used_keys)};payload.append(struct.pack('>I',len(tree_instances)))
            for k,m,x,z in tree_instances:payload.append(struct.pack('>Iii',keys[k],x,z)+m.astype('>f4').tobytes())
            (out/'trees224.htr').write_bytes(b''.join(payload));stats['tree_mesh_bytes']=tree_bytes;stats['tree_species']={k:tree_meshes[k][1] for k in used_keys}
            stats['environment_texture_allocation']=batch.fit_textures(extra_used=shared);stats['batches'],stats['triangles']=batch.write();stats['environment_geometry_bytes']=batch.bytes;stats['environment_texture_bytes']=batch.texbytes;stats['counts']=dict(counts);stats['object_errors']=dict(err);stats['status']='ok';stats['material_diagnostics']=asset.material_diagnostics
            if physics:
                stats['stages'].append(23)
                stats['collision']=collision.write(out/'collision23.hcl')
            if combat:
                # All spans use environment-relative batch indices, matching HBE1 order.
                spans=[s for s in batch.damage_spans if s[0] in damage_types]
                types=bytes(damage_types.get(i,0) for i in range(len(collision.boxes)))
                payload=struct.pack('>4sIII',b'HDS1',len(types),len(spans),len(tree_owners))+types
                payload+=b''.join(struct.pack('>5I',*s) for s in spans)+b''.join(struct.pack('>i',i) for i in tree_owners)
                (out/'damage24.hds').write_bytes(payload)
                hbtx(out/'shot24.hbtx',np.full((4,4,3),[255,190,75],dtype=np.uint8))
                stats['stages'].append(24);stats['damage']={'fences':sum(t==1 for t in types),'trees':sum(t==2 for t in types),'buildings_with_crash':sum(t==3 for t in types),'crash_unavailable':crash_errors,'spans':len(spans)}
            report.parent.mkdir(parents=True,exist_ok=True);report.write_text(json.dumps(stats,indent=2),encoding='utf8');report.with_name('placements'+report.stem.removeprefix('world')+'.json').write_text(json.dumps(placements,indent=2),encoding='utf8');Image.fromarray(maps.get('00000000o',next(iter(maps.values())))).save(report.with_name('terrain'+report.stem.removeprefix('world')+'_preview.png'));return stats
    finally:asset.close()
