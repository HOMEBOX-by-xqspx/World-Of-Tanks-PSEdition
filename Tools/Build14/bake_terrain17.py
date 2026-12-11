"""Experimental BigWorld terrain material bake. Original packages are read only."""
import argparse, io, json, math, re, struct, zipfile
from pathlib import Path
from collections import defaultdict
from PIL import Image
import numpy as np

ROOT=Path(__file__).resolve().parents[2]
CLIENT=ROOT/'OriginProject/WorldOfTanks/Client_0.8.2/res'
TILE_RE=re.compile(r'([0-9a-f]{8}o)\.cdata',re.I)
LAYER_RE=re.compile(r'terrain2/layer (\d+)')

def norm(s): return s.replace('\\','/').lower().lstrip('/')
def signed(s):
    n=int(s,16);return n-65536 if n>=32768 else n

def layers(raw):
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        keys=sorted((k for k in z.namelist() if LAYER_RE.fullmatch(k)),key=lambda k:int(LAYER_RE.fullmatch(k)[1]))
        if not keys: raise ValueError('No material layers')
        result=[]
        for k in keys:
            b=z.read(k)
            if len(b)<69: raise ValueError('Short layer')
            magic,w,h,bpp,*p=struct.unpack_from('<4sIII8fI',b)
            n=struct.unpack_from('<I',b,64)[0];end=68+n
            if magic!=b'bld\0' or bpp!=8 or p[-1]!=2 or not 0<n<=1024 or end>=len(b) or not all(math.isfinite(x) for x in p[:8]):raise ValueError('Unsupported layer header '+k)
            ref=b[68:end].decode('utf-8')
            # Some 0.8.2 arenas include a normal-map resource after diffuse.
            # Keep its bytes out of the blend PNG; diffuse baking needs no normals.
            while b[end:end+8]!=b'\x89PNG\r\n\x1a\n':
                if end+4>len(b):raise ValueError('Missing blend PNG '+k)
                length=struct.unpack_from('<I',b,end)[0]
                if not 0<length<=1024 or end+4+length>=len(b):raise ValueError('Invalid extra layer resource '+k)
                b[end+4:end+4+length].decode('utf-8');end+=4+length
            mask=Image.open(io.BytesIO(b[end:]));mask.load()
            if mask.mode!='L' or mask.size!=(w,h):raise ValueError('Invalid blend mask '+k)
            result.append((ref,tuple(p[:4]),tuple(p[4:8]),mask.copy()))
        return result

def height_tiles(path):
    b=path.read_bytes();magic,n=struct.unpack_from('>4sI',b)
    if magic!=b'HBW1' or len(b)!=8+n*4364:raise ValueError('Invalid HBW1')
    result={}
    for i in range(n):
        x,z,*v=struct.unpack_from('>ii1089i',b,8+i*4364)
        name=f'{x&65535:04x}{z&65535:04x}o'
        if name in result:raise ValueError('Duplicate height tile')
        result[name]=np.array(v,dtype=np.float32).reshape(33,33)*.001
    return result

def texture_index(res,refs,preferred):
    aliases=defaultdict(set)
    for ref in refs:
        p=norm(ref);stem=p.rsplit('.',1)[0]
        for ext in ('.dds','.tga','.png'):aliases[stem+ext].add(ref)
    candidates=defaultdict(list)
    # Prefer exact path (case insensitive) then other extensions. Map package first.
    pkgs=sorted((res/'packages').glob('*.pkg'),key=lambda p:(p.name.lower()!=preferred.name.lower(),p.name.lower()))
    for pkg in pkgs:
        try:
            with zipfile.ZipFile(pkg) as z:
                for entry in z.namelist():
                    key=norm(entry)
                    for ref in aliases.get(key,()):candidates[ref].append((key!=norm(ref),1,pkg!=preferred,str(pkg),entry))
        except zipfile.BadZipFile:continue
    for path in res.rglob('*'):
        if not path.is_file():continue
        key=norm(path.relative_to(res).as_posix())
        for ref in aliases.get(key,()):candidates[ref].append((key!=norm(ref),0,False,str(path),None))
    result={};sources={};missing=[]
    for ref in sorted(refs):
        failures=[]
        for _,_,_,path,entry in sorted(candidates[ref],key=lambda c:(c[:4],c[4] or '')):
            try:
                if entry:
                    with zipfile.ZipFile(path) as z:data=z.read(entry)
                else:data=Path(path).read_bytes()
                with Image.open(io.BytesIO(data)) as im:result[ref]=im.convert('RGB').copy()
                sources[ref]={'file':path,'entry':entry,'size':list(result[ref].size)};break
            except (OSError,ValueError,KeyError) as e:failures.append(str(e))
        else:missing.append({'ref':ref,'errors':failures})
    return result,sources,missing

def sample(im,u,v):
    # Periodic bilinear sample, using a prefiltered source level when minifying.
    w,h=im.size
    def delta(a):return max(float(np.max(np.abs(np.diff(a,axis=0)))),float(np.max(np.abs(np.diff(a,axis=1)))))
    factor=max(delta(u)*w,delta(v)*h,1.)
    level=max(0,int(math.floor(math.log2(factor))))
    if level:im=im.resize((max(1,w>>level),max(1,h>>level)),Image.Resampling.BOX)
    a=np.asarray(im,dtype=np.float32);h,w=a.shape[:2]
    sx=(u%1)*w-.5;sy=(v%1)*h-.5
    ix=np.floor(sx).astype(np.int32);iy=np.floor(sy).astype(np.int32)
    fx=(sx-ix)[...,None];fy=(sy-iy)[...,None]
    return (a[iy%h,ix%w]*(1-fx)+a[iy%h,(ix+1)%w]*fx)*(1-fy)+(a[(iy+1)%h,ix%w]*(1-fx)+a[(iy+1)%h,(ix+1)%w]*fx)*fy

def bake(name,entries,images,heights,size,flip_v=False,phase_u=0.,phase_v=0.):
    x,z=signed(name[:4]),signed(name[4:8]);axis=np.linspace(0,100,size,dtype=np.float32)
    xx,zz=np.meshgrid(axis+x*100,axis+z*100)
    yy=np.asarray(Image.fromarray(heights).resize((size,size),Image.Resampling.BILINEAR))
    acc=np.zeros((size,size,3),dtype=np.float32);weight=np.zeros((size,size,1),dtype=np.float32)
    for ref,up,vp,mask in entries:
        u=xx*up[0]+yy*up[1]+zz*up[2]+up[3]+phase_u
        v=xx*vp[0]+yy*vp[1]+zz*vp[2]+vp[3]+phase_v
        if flip_v:v=-v
        m=np.asarray(mask.resize((size,size),Image.Resampling.BILINEAR),dtype=np.float32)[...,None]/255.
        acc+=sample(images[ref],u,v)*m;weight+=m
    if float(weight.min())<.01:raise ValueError('Uncovered blend pixels in '+name)
    return np.clip(np.rint(acc/weight),0,255).astype(np.uint8)

def seams(tiles):
    # Equalize shared edge pixels, including four-way corners. No global blur.
    refs=defaultdict(list)
    for name,a in tiles.items():
        x,z=signed(name[:4]),signed(name[4:8]);n=a.shape[0];s=n-1
        for j in range(n):
            for i in range(n) if j in (0,s) else (0,s):refs[(x*s+i,z*s+j)].append((a,j,i))
    count=0;max_before=0
    for group in refs.values():
        if len(group)<2:continue
        colors=np.array([a[j,i] for a,j,i in group],dtype=np.float32)
        max_before=max(max_before,int(np.ptp(colors,axis=0).max()))
        avg=np.rint(colors.mean(axis=0)).astype(np.uint8)
        for a,j,i in group:a[j,i]=avg
        count+=1
    return {'shared_pixels':count,'max_channel_difference_before':max_before,'max_channel_difference_after':0}

def run(source,res,runtime,out,report,size=512,partial=False,flip_v=False,phase_u=0.,phase_v=0.):
    if size not in (256,512):raise ValueError('Only 256 or 512 supported')
    heights=height_tiles(runtime/'murovanka.hbw');all_layers={};refs=set()
    with zipfile.ZipFile(source) as z:
        for name in z.namelist():
            m=TILE_RE.fullmatch(Path(name).name)
            if not m:continue
            key=m[1].lower()
            if key not in heights:continue
            if key in all_layers:raise ValueError('Duplicate cdata tile '+key)
            all_layers[key]=layers(z.read(name));refs.update(x[0] for x in all_layers[key])
    if not all_layers or set(all_layers)!=set(heights) or (not partial and len(heights)!=100):raise ValueError('Incomplete map: cdata %d, heights %d'%(len(all_layers),len(heights)))
    images,sources,missing=texture_index(res,refs,source)
    r={'status':'missing_materials' if missing else 'baking','tiles':len(all_layers),'layers':sum(map(len,all_layers.values())),'resolution':size,'material_sources':sources,'missing_materials':missing,'terrain_vram_bytes':len(all_layers)*size*size*4,'projection':'world XYZ dot UV; periodic bilinear; normalized masks','flip_v':flip_v,'phase':[phase_u,phase_v]}
    report.parent.mkdir(parents=True,exist_ok=True)
    def save():report.write_text(json.dumps(r,indent=2),encoding='utf-8')
    save()
    if missing:raise ValueError('Cannot bake: missing/undecodable original materials; see '+str(report))
    tiles={}
    for i,(name,entry) in enumerate(sorted(all_layers.items()),1):
        tiles[name]=bake(name,entry,images,heights[name],size,flip_v,phase_u,phase_v)
        if i%10==0 or i==len(all_layers):print(f'Terrain bake {i}/{len(all_layers)}',flush=True)
    r['seams']=seams(tiles)
    out.mkdir(parents=True,exist_ok=True)
    for name,a in tiles.items():
        (out/(name+'.hbtx')).write_bytes(struct.pack('>4sHH',b'HBTX',size,size)+a.tobytes())
    preview=tiles.get('00000000o',next(iter(tiles.values())))
    Image.fromarray(preview).save(report.with_name('terrain17_preview.png'))
    r['status']='ok';r['output_bytes']=len(tiles)*(8+size*size*3);save();return r

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--source',type=Path,default=CLIENT/'packages/11_murovanka.pkg');p.add_argument('--res',type=Path,default=CLIENT);p.add_argument('--runtime',type=Path,default=ROOT/'PS3Native/WoTLegacy/Assets/Runtime');p.add_argument('--out',type=Path,default=ROOT/'Temp/Terrain17');p.add_argument('--report',type=Path,default=ROOT/'Reports/terrain17.json');p.add_argument('--size',type=int,choices=(256,512),default=512);p.add_argument('--partial',action='store_true');p.add_argument('--flip-v',action='store_true');p.add_argument('--phase-u',type=float,default=0.);p.add_argument('--phase-v',type=float,default=0.);a=p.parse_args();run(a.source,a.res,a.runtime,a.out,a.report,a.size,a.partial,a.flip_v,a.phase_u,a.phase_v)
