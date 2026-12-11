"""Extract only artwork from the user's original WoT client. Never modify it."""
import io, json, re, struct, zipfile
from pathlib import Path
from PIL import Image, ImageOps

SIZE=(768,432)
EXT={'.png','.dds','.jpg','.jpeg','.tga','.bmp'}

def score(name,kind,refs):
    n=name.lower().replace('\\','/'); stem=Path(n).stem
    if Path(n).suffix not in EXT:return 0
    loading=any(x in n for x in ('loading','load_screen','loadscreen','battleloading','/screen/','/screens/','/splash/'))
    mapname='murovanka' in n or 'murovanka' in stem
    if kind=='battle':
        if not mapname:return 0
        if '/map/screen/' in n or '/maps/screens/' in n:return 120
        if loading:return 110
        if '/gui/' in '/'+n and any(x in n for x in ('background','/bg/','/map/')):return 60
        return 0
    if mapname or re.search(r'/(?:\d{2}_\w+)(?:\.|/)',n):return 0
    if n in refs or (n.startswith("gui/") and n[4:] in refs):return 130
    if ('hangar' in n or 'garage' in n) and (loading or 'background' in n or 'splash' in n):return 120
    if loading and any(x in stem for x in ('background','back','bg','splash','loading','loadscreen','load_screen')):return 100
    if '/login/' in n and any(x in stem for x in ('background','bg','back','splash')):return 50
    return 0

def prepare(res,out,report,overrides=None):
    res,out,report=map(Path,(res,out,report)); out.mkdir(parents=True,exist_ok=True); report.parent.mkdir(parents=True,exist_ok=True)
    config=json.loads(Path(overrides).read_text(encoding='utf-8')) if overrides and Path(overrides).is_file() else {}
    sources=[]; refs=set(); candidates=[]
    # Read only directory entries from packages; image contents are opened on demand.
    pkgs=sorted((res/'packages').glob('*.pkg'),key=lambda p:(p.name.lower()!='gui.pkg',p.name.lower()))
    for p in pkgs:
        if not zipfile.is_zipfile(p):continue
        with zipfile.ZipFile(p) as z:
            for info in z.infolist():
                n=info.filename.replace('\\','/'); lo=n.lower()
                if lo.endswith('loading_screen.gui') and info.file_size<1024*1024:
                    raw=z.read(info).decode('latin1').lower().replace('\\','/')
                    refs.update(re.findall(r'(?:gui/)?maps/[a-z0-9_./ -]+?\.(?:png|dds|jpg|tga)',raw))
                if Path(n).suffix.lower() in EXT and info.file_size<=32*1024*1024:sources.append((p,info.filename,n,info.file_size))
    for p in (res/'gui').rglob('*'):
        if p.is_file() and p.suffix.lower() in EXT and p.stat().st_size<=32*1024*1024:sources.append((None,p,p.relative_to(res).as_posix(),p.stat().st_size))
    result={'size':list(SIZE),'sources':{},'candidates':{}}
    for kind in ('battle','hangar'):
        override=config.get(kind,'').lower().replace('\\','/')
        ranked=[]
        for pkg,entry,n,size in sources:
            label=(pkg.name+'::' if pkg else '')+n
            s=1000 if override and override in (label.lower(),n.lower()) else (0 if override else score(n,kind,refs))
            if s:ranked.append((s,size,label,pkg,entry))
        ranked.sort(key=lambda v:(-v[0],-v[1],v[2]))
        result['candidates'][kind]=[v[2] for v in ranked[:80]]
        for s,_,label,pkg,entry in ranked:
            try:
                if pkg:
                    with zipfile.ZipFile(pkg) as z:raw=z.read(entry)
                else:raw=Path(entry).read_bytes()
                with Image.open(io.BytesIO(raw)) as im:
                    w,h=im.size
                    # Reject minimaps, icons, progress strips, decorative frames and tiny pictures.
                    if w<640 or h<320 or not 1.25<=w/h<=2.8:continue
                    rgba=im.convert('RGBA')
                    if rgba.getchannel('A').getextrema()[0]<255 and sum(rgba.getchannel('A').histogram()[:128])>w*h*.15:continue
                    image=ImageOps.fit(rgba.convert('RGB'),SIZE,method=Image.Resampling.LANCZOS)
                (out/f'loading30_{kind}.hbtx').write_bytes(struct.pack('>4sHH',b'HBTX',*SIZE)+image.tobytes())
                result['sources'][kind]={'entry':label,'original_size':[w,h],'selection':'explicit' if s==1000 else ('original login fallback' if s==50 else 'original loading candidate')}
                break
            except (OSError,ValueError,KeyError,NotImplementedError):continue
        if kind not in result['sources']:
            report.write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
            raise RuntimeError(f'Original {kind} loading artwork not found; see {report}. Set {kind} to package.pkg::entry in Tools/Build14/loading30_sources.json')
    report.write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
    return result['sources']
