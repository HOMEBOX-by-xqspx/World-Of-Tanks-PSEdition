"""Local WoT audio discovery and original sample extraction; never modifies client."""
import argparse, hashlib, json, re, shutil, struct, subprocess, sys, urllib.request, wave, zipfile
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
URL = 'https://github.com/vgmstream/vgmstream-releases/releases/download/nightly/vgmstream-win64.zip'

def fsb_index(p):
    with p.open('rb') as f:
        h=f.read(48)
        if len(h)<24 or h[:4] not in (b'FSB3',b'FSB4'):
            return {'format':h[:4].decode('ascii','replace'),'samples':[], 'note':'Use decoder metadata; unsupported index version'}
        count, length, data, version, mode=struct.unpack_from('<5I',h,4)
        start=48 if h[:4]==b'FSB4' else 24
        if not 0<count<=100000 or length>64*1024*1024 or start+length+data>p.stat().st_size:
            raise ValueError('Invalid FSB header lengths')
        f.seek(start); headers=f.read(length)
    out=[]; offset=0
    # BASICHEADERS banks store only length pairs after the first header.
    for i in range(count):
        if i and mode&2:
            if offset+8>len(headers): raise ValueError('Truncated basic header')
            samples, compressed=struct.unpack_from('<II',headers,offset); offset+=8
            out.append({'index':i+1,'name':f'subsong_{i+1}', 'frames':samples,'compressed_bytes':compressed})
            continue
        if offset+64>len(headers): raise ValueError('Truncated sample header')
        size=struct.unpack_from('<H',headers,offset)[0]
        if size<64 or offset+size>len(headers): raise ValueError('Invalid sample header size')
        name=headers[offset+2:offset+32].split(b'\0')[0].decode('utf-8','replace')
        frames,compressed,loop_start,loop_end,flags,rate=struct.unpack_from('<6I',headers,offset+32)
        channels=struct.unpack_from('<H',headers,offset+62)[0]
        out.append(dict(index=i+1,name=name,frames=frames,compressed_bytes=compressed,loop_start=loop_start,loop_end=loop_end,mode=hex(flags),rate=rate,channels=channels))
        offset+=size
    return {'format':h[:4].decode(),'count':count,'samples':out}

def decoder(root,download):
    base=root/'Tools/Audio28/vgmstream'; base.mkdir(parents=True,exist_ok=True)
    for name in ('vgmstream-cli.exe','vgmstream-cli'):
        hits=sorted(base.rglob(name))
        if hits:return hits[0]
        x=shutil.which(name)
        if x:return Path(x)
    if not download:return None
    if sys.platform!='win32':raise RuntimeError('Automatic decoder install supports Windows only')
    archive=base/'vgmstream-win64.zip.part'; print('Downloading official vgmstream CLI:',URL,flush=True)
    with urllib.request.urlopen(URL,timeout=60) as response, archive.open('wb') as out:shutil.copyfileobj(response,out)
    with zipfile.ZipFile(archive) as z:
        for item in z.infolist():
            p=(base/item.filename).resolve()
            if not p.is_relative_to(base.resolve()):raise RuntimeError('Unsafe decoder archive path')
        z.extractall(base)
    archive.unlink()
    hits=sorted(base.rglob('vgmstream-cli.exe'))
    if not hits:raise RuntimeError('vgmstream-cli.exe not found in release')
    return hits[0]

def sdk_report(root,out):
    sdk=root/'Tools/PS3DK'; result=[]; files=[]
    if sdk.is_dir():
        for p in sdk.rglob('*'):
            if not p.is_file():continue
            rel=p.relative_to(sdk).as_posix(); low=rel.lower(); name=p.name.lower()
            if (name.startswith(('libaudio','libcell_audio','libcellaudio','libaudiomixer')) and p.suffix.lower()=='.a'):
                result.append(rel)
            if p.suffix.lower() in ('.h','.hpp','.c','.cpp','.txt','.cmake') and ('audio' in low or 'sound' in low) and p.stat().st_size<=512000:
                try:
                    b=p.read_bytes()
                    if b'cellAudio' in b or b'audioPort' in b or b'audioInit' in b:files.append((p,rel))
                except OSError:pass
    with zipfile.ZipFile(out/'audio28_sdk.zip','w',zipfile.ZIP_DEFLATED) as z:
        z.writestr('libraries.json',json.dumps(result,indent=2))
        for p,rel in files:z.write(p,'PS3DK/'+rel)
    return {'found':sdk.is_dir(),'libraries':result,'source_files':[rel for p,rel in files]}

def classify(path,sample):
    b=path.stem.lower(); n=sample.lower(); s=b+' '+n
    if 'hangar' in s:
        if any(x in s for x in ('premium','prem_','_ny','_ch')):return None
        return 'hangar_background' if 'fon' in s else 'hangar_fx'
    if re.search(r'engine|motor|diesel|engines',s):return 'engine'
    if re.search(r'track|tread|chassis|caterpillar|treads',s):return 'tracks'
    if re.search(r'gun|shot|fire|cannon|shoot|weapon',s):return 'gun'
    if re.search(r'explos|impact|hit|ricochet',s):return 'impact'
    if re.search(r'gui|interface|button|menu',s):return 'ui'
    if re.search(r'music|murovanka|ambient',s):return 'music_ambient'
    if re.search(r'voice|crew|speech',s):return 'voice'
    return None

def score(category,p,s):
    text=(p.stem+' '+s.get('name','')).lower(); val=0
    if category=='engine' and re.search(r'(^|[^a-z0-9])(is|v[-_]?2|v[-_]?11|v[-_]?54)([^a-z0-9]|$)',text):val+=100
    if category=='gun' and re.search(r'122|d[-_]?25',text):val+=100
    if category=='music_ambient' and 'murovanka' in text:val+=100
    if category=='engine' and 'idle' in text:val+=10
    if category=='gun' and re.search(r'fire|shot',text):val+=10
    return val

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--root',type=Path,default=ROOT);ap.add_argument('--res',type=Path);ap.add_argument('--inventory-only',action='store_true');ap.add_argument('--no-download',action='store_true');a=ap.parse_args();root=a.root.resolve();res=(a.res or root/'OriginProject/WorldOfTanks/Client_0.8.2/res').resolve()
    out=root/'Reports/Audio28';out.mkdir(parents=True,exist_ok=True)
    if not res.is_dir():raise RuntimeError('Client res not found: '+str(res))
    banks=sorted(p for p in res.rglob('*') if p.is_file() and p.suffix.lower()=='.fsb'); fevs=sorted(p for p in res.rglob('*') if p.is_file() and p.suffix.lower()=='.fev'); entries=[]; choices={}
    for p in banks:
        item={'path':p.relative_to(res).as_posix(),'bytes':p.stat().st_size}
        try:item.update(fsb_index(p))
        except (OSError,ValueError,struct.error) as e:item.update(error=str(e),samples=[])
        entries.append(item)
        for s in item['samples'] or [{'index':1,'name':''}]:
            category=classify(p,s['name'])
            if category:choices.setdefault(category,[]).append((p,s))
    sdk=sdk_report(root,out)
    inv={'res':str(res),'banks':entries,'fev':[{'path':p.relative_to(res).as_posix(),'bytes':p.stat().st_size} for p in fevs], 'sdk':sdk}
    (out/'audio28_inventory.json').write_text(json.dumps(inv,ensure_ascii=False,indent=2),encoding='utf-8');print('Found',len(banks),'FSB;',len(fevs),'FEV; indexed',sum(len(i['samples']) for i in entries),'samples',flush=True)
    if not banks:raise RuntimeError('No FSB banks found')
    if a.inventory_only:return
    cli=decoder(root,not a.no_download)
    if not cli:raise RuntimeError('Install vgmstream CLI under Tools/Audio28/vgmstream and retry')
    preview=out/'Preview';preview.mkdir(exist_ok=True); results=[]; written=[]
    for category, group in sorted(choices.items()):
        group.sort(key=lambda x:(-score(category,*x),x[0].as_posix(),x[1]['index']))
        # At most 3 examples per category, preferably different banks; both original hangar banks included.
        limit=1 if category=='hangar_background' else 3
        picks=[]; seen=set()
        for p,s in group:
            if p not in seen:picks.append((p,s));seen.add(p)
            if len(picks)==limit:break
        if len(picks)<limit:
            for pair in group:
                if pair not in picks:picks.append(pair)
                if len(picks)==limit:break
        for p,s in picks:
            name=re.sub(r'[^a-zA-Z0-9_.-]','_',p.stem)[:70]; target=preview/f'{category}_{len(results):02d}_{name}_{s["index"]}.wav'
            if target.exists():target.unlink()
            entry={'category':category,'bank':p.relative_to(res).as_posix(),'sample':s,'wav':target.name}
            print('Decoding',entry['bank'],s['index'],category,flush=True)
            try:
                r=subprocess.run([str(cli),'-i','-s',str(s['index']),'-o',str(target),str(p)],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=180)
                entry['decoder_log']=r.stdout.decode('utf-8','replace')[-5000:]
                if r.returncode:raise RuntimeError('Decoder exit '+str(r.returncode))
                with wave.open(str(target),'rb') as w:
                    entry.update(rate=w.getframerate(),channels=w.getnchannels(),sample_bytes=w.getsampwidth(),frames=w.getnframes(),seconds=round(w.getnframes()/w.getframerate(),3))
                    if w.getnframes()==0:raise ValueError('Empty WAV')
                entry['sha256']=hashlib.sha256(target.read_bytes()).hexdigest();entry['status']='ok';written.append(target)
            except (OSError,RuntimeError,ValueError,wave.Error,subprocess.TimeoutExpired) as e:entry.update(status='error',error=str(e));target.unlink(missing_ok=True)
            results.append(entry)
    report={'decoder':str(cli),'selection':'heuristic preview only; confirm correct vehicle and events before integration','results':results}
    reportpath=out/'audio28_decode.json';reportpath.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    # Send metadata + short original samples only; long tracks remain available locally.
    with zipfile.ZipFile(out/'audio28_samples.zip','w',zipfile.ZIP_DEFLATED) as z:
        for p in (out/'audio28_inventory.json',reportpath,out/'audio28_sdk.zip'):z.write(p,p.name)
        for p in written:
            if p.stat().st_size<=12*1024*1024:z.write(p,'Preview/'+p.name)
    print('Decoded',len(written),'of',len(results),'samples. Output:',out,flush=True)
    if not written:raise RuntimeError('No audio decoded; inspect audio28_decode.json')
if __name__=='__main__':
    try:main()
    except Exception as e:print('ERROR:',e,flush=True);sys.exit(1)
