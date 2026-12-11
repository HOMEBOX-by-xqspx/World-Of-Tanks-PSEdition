"""Five original 0.8.2 arenas in isolated RSX316 resource namespaces.

No original or Murovanka runtime file is overwritten. Expensive conversion is
explicit; normal builds only validate the completed, hashed map cache.
"""
import argparse, hashlib, io, json, math, os, re, shutil, struct, sys, zipfile
from pathlib import Path
from PIL import Image, ImageOps

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/WoTAssetConverter'))
from vehicles320 import xml
from runtime_layout316 import category

MAPS=[('11_murovanka','Мурованка'),('05_prohorovka','Прохоровка'),
      ('02_malinovka','Малиновка'),('04_himmelsdorf','Химмельсдорф'),
      ('34_redshire','Редшир'),('23_westfeld','Вестфилд')]
RES=ROOT/'OriginProject/WorldOfTanks/Client_0.8.2/res'
OUT=ROOT/'PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR'
REPORT=ROOT/'Reports/maps356_conversion.json'

def digest(p):
    with Path(p).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def metadata():
    records=[];header=['#pragma once','#include "BattleData316.hpp"',
      '// Original CTF transforms; IDs preserve the existing Murovanka map.',
      'struct MapData356 {',' static constexpr unsigned Count=6;',
      ' struct Entry {const char* id;const char* name;float x0,z0,x1,z1;unsigned points;};',
      ' static const Entry& get(unsigned n){static const Entry entries[]={']
    spawn=[]
    for index,(key,name) in enumerate(MAPS):
        arena=xml((RES/'scripts/arena_defs'/f'{key}.xml').read_bytes())
        bounds=[float(v) for tag in ['bottomLeft','upperRight'] for v in arena.findtext('boundingBox/'+tag).split()]
        assert len(bounds)==4 and bounds[2]>bounds[0] and bounds[3]>bounds[1]
        teams={1:[],2:[]};sources=[]
        with zipfile.ZipFile(RES/'packages'/f'{key}.pkg') as z:
            for n in sorted(z.namelist()):
                if not re.fullmatch('[0-9a-fA-F]{8}o.chunk',Path(n).name):continue
                raw=z.read(n);tree=xml(raw)
                points=[e for e in tree.findall('UserDataObject') if e.findtext('type')=='SpawnPoint' and int(e.findtext('visibilityMask','0'))&1]
                if not points:continue
                stem=Path(n).stem;cx,cz=[int.from_bytes(bytes.fromhex(stem[i:i+4]),'big',signed=True)*100 for i in (0,4)]
                sources.append({'entry':n,'sha256':hashlib.sha256(raw).hexdigest()})
                dest=ROOT/'OriginProject/WorldOfTanks/Extracted'/n;dest.parent.mkdir(parents=True,exist_ok=True)
                if not dest.exists():dest.write_bytes(raw)
                for e in points:
                    a=[float(v) for v in e.findtext('transform').split()];team=int(e.findtext('properties/team'))
                    teams[team].append([cx+a[9],cz+a[11],math.atan2(a[6],a[8])])
        assert len(teams[1])==len(teams[2]) and len(teams[1])>=30,(key,{k:len(v) for k,v in teams.items()})
        header.append('  {"'+key+'",u8"'+name+'",'+','.join(f'{v:.6f}f' for v in bounds)+','+str(len(teams[1]))+'},')
        for team in (1,2):
            spawn.append(f'  case {index*2+team-1}:{{static const BattleData316::Spawn p[]={{')
            spawn+=['   {'+','.join(f'{v:.9f}f' for v in p)+'},' for p in teams[team]]
            spawn.append('  };return p;}')
        records.append({'id':key,'name':name,'bounds':bounds,'teams':teams,'spawn_sources':sources,'arena_sha256':digest(RES/'scripts/arena_defs'/f'{key}.xml')})
    header+=[' };return entries[n<Count?n:0];}',
      ' static const BattleData316::Spawn* spawns(unsigned n,bool enemy){switch((n<Count?n:0)*2+unsigned(enemy)){']+spawn+[
      ' }return BattleData316::team1();}','};','']
    p=ROOT/'PS3Native/WoTLegacy/Renderer/MapData356.hpp';data='\n'.join(header)
    if not p.exists() or p.read_text(encoding='utf-8')!=data:p.write_text(data,encoding='utf-8')
    return records

def artwork(key,temp):
    with zipfile.ZipFile(RES/'packages'/f'{key}.pkg') as z:
        im=Image.open(io.BytesIO(z.read(f'spaces/{key}/mmap.dds'))).convert('RGBA').resize((256,256),Image.Resampling.LANCZOS)
    (temp/'minimap356_a001.hbtx').write_bytes(struct.pack('>4sHH',b'HBA4',256,256)+im.tobytes())
    screen=f'gui/maps/icons/map/screen/{key}.png'
    # Some regional packages keep Redshire artwork in shared_content.pkg.
    for pkg in sorted((RES/'packages').glob('*.pkg'),key=lambda p:p.name!='gui.pkg'):
        with zipfile.ZipFile(pkg) as z:
            entry={n.lower():n for n in z.namelist()}.get(screen.lower())
            if entry is None:continue
            im=ImageOps.fit(Image.open(io.BytesIO(z.read(entry))).convert('RGB'),(768,432),method=Image.Resampling.LANCZOS)
            (temp/'loading30_battle.hbtx').write_bytes(struct.pack('>4sHH',b'HBTX',768,432)+im.tobytes())
            return {'loading':pkg.name+'::'+entry,'minimap':f'spaces/{key}/mmap.dds'}
    # Map thumbnail is original art and preferable to another arena's screen.
    with zipfile.ZipFile(RES/'packages/gui.pkg') as z:
        im=ImageOps.fit(Image.open(io.BytesIO(z.read(f'gui/maps/icons/map/{key}.png'))).convert('RGB'),(768,432),method=Image.Resampling.LANCZOS)
    (temp/'loading30_battle.hbtx').write_bytes(struct.pack('>4sHH',b'HBTX',768,432)+im.tobytes())
    return {'loading':'gui.pkg::gui/maps/icons/map/'+key+'.png','loading_thumbnail_fallback':True,'minimap':f'spaces/{key}/mmap.dds'}

def convert():
    import export_terrain,pack_runtime,bake_terrain17,world22,terrain242
    os.environ['WOT_STAGE']='24'
    records=metadata()
    previous=json.loads(REPORT.read_text(encoding='utf-8')) if REPORT.exists() else {'maps':[]}
    old={r['id']:r for r in previous['maps']}
    for record in records:
        key=record['id'];source=RES/'packages'/f'{key}.pkg'
        if key==MAPS[0][0]:continue
        cached=old.get(key)
        revision=5 if key=='02_malinovka' else 4
        if cached and cached.get('revision')==revision and cached.get('complete') and all((OUT/p).is_file() and digest(OUT/p)==h for p,h in cached['files'].items()):
            record.update(cached);print('CACHE',key,flush=True);continue
        temp=ROOT/'Temp/Maps356'/key;temp.mkdir(parents=True,exist_ok=True)
        height=temp/'height';runtime=temp/'runtime';stage=temp/'stage';reports=temp/'reports';reports.mkdir(exist_ok=True)
        reuse=cached and cached.get('revision',0)>=2 and cached.get('source_sha256')==digest(source) and len(list(stage.glob('*o.hbar')))==cached['tiles']
        if not reuse:
            print('HEIGHT',key,flush=True)
            if not export_terrain.run(source,height):raise RuntimeError('Incomplete terrain export: '+key)
            pack_runtime.pack(height,runtime,partial=True)
            print('BAKE',key,flush=True);bake_terrain17.run(source,RES,runtime,stage,reports/'terrain.json',size=512,partial=True)
        else:print('REUSE TERRAIN',key,flush=True)
        print('WORLD',key,flush=True);stats=world22.run(source,RES,runtime,stage,reports/'world.json',partial=True,static_lod=2 if key=='04_himmelsdorf' else 1 if key=='23_westfeld' else 0,geometry_budget=(64 if key=='04_himmelsdorf' else 32 if key=='23_westfeld' else 24)*1024*1024,terrain_prepared=bool(reuse))
        assert not any(e['reason']=='environment geometry budget' for e in stats['object_errors'].values()),'Map geometry exceeds budget: '+key
        terrain242.prepare(stage,stats['tiles']);shutil.copy2(runtime/'murovanka.hbw',stage/'murovanka.hbw')
        record['artwork']=artwork(key,stage)
        record['files']={}
        for p in sorted(stage.iterdir()):
            if not p.is_file() or p.suffix not in ['.hbtx','.hbar','.hbe','.htr','.hbw','.hcl','.hds']:continue
            if p.name.startswith('env_') and p.name not in stats['environment_texture_allocation']['textures']:continue
            dest=OUT/category(p.name)/key/p.name;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,dest)
            record['files'][dest.relative_to(OUT).as_posix()]=digest(dest)
        # Retire only previously tracked generated files in this map namespace.
        for name in set(cached.get('files',{} ) if cached else {})-set(record['files']):
            stale=OUT/name
            assert stale.resolve().is_relative_to(OUT.resolve()) and stale.parent.name==key
            stale.unlink(missing_ok=True)
        record.update(complete=True,revision=revision,tiles=stats['tiles'],world=stats,source_sha256=digest(source))
        old[key]=record
        REPORT.write_text(json.dumps({'maps':[old[k] for k,_ in MAPS if k in old]},ensure_ascii=False,indent=2),encoding='utf-8')
        print('READY',key,len(record['files']),flush=True)
    # A separate minimap for Murovanka allows switching back without atlas rebuild.
    temp=ROOT/'Temp/Maps356/11_murovanka';temp.mkdir(parents=True,exist_ok=True);artwork(MAPS[0][0],temp)
    shutil.copy2(temp/'minimap356_a001.hbtx',OUT/'Texture/minimap356_a001.hbtx')
    validate()

def validate():
    r=json.loads(REPORT.read_text(encoding='utf-8'))
    assert {m['id'] for m in r['maps']}=={k for k,_ in MAPS[1:]}
    for m in r['maps']:
        assert m['complete']
        for p,h in m['files'].items():assert (OUT/p).is_file() and digest(OUT/p)==h,p
    assert (OUT/'Texture/minimap356_a001.hbtx').is_file()
    print('PASS maps356 cache: 5 new maps; original Murovanka retained',flush=True)
    return r

def collision_only():
    """Preserve original invisible walls; they deliberately have no texture."""
    import numpy as np
    from world22 import Assets,transform
    from collision23 import CollisionExport
    r=json.loads(REPORT.read_text(encoding='utf-8'))
    for m in r['maps']:
        if m.get('collision_only_finalized'):continue
        key=m['id'];source=RES/'packages'/f'{key}.pkg';asset=Assets(RES,source);extra=CollisionExport();cache={}
        try:
            with zipfile.ZipFile(source) as z:
                for n in z.namelist():
                    if not re.fullmatch('[0-9a-fA-F]{8}o.chunk',Path(n).name):continue
                    stem=Path(n).stem;cx,cz=[int.from_bytes(bytes.fromhex(stem[i:i+4]),'big',signed=True)*100 for i in (0,4)]
                    for e in xml(z.read(n)).findall('model'):
                        ref=e.findtext('resource','')
                        if '/bbox/' not in ref.lower() or ref not in m['world']['object_errors']:continue
                        if ref not in cache:
                            model=xml(asset.get(ref));lo=[float(v) for v in model.findtext('visibilityBox/min').split()];hi=[float(v) for v in model.findtext('visibilityBox/max').split()]
                            cache[ref]=[(np.array([[x,y,z,0,0] for x in [lo[0],hi[0]] for y in [lo[1],hi[1]] for z in [lo[2],hi[2]]],np.float32),np.array([],np.uint16),'')]
                        matrix=transform(e);matrix[3]+=(cx,0,cz);extra.add(ref,cache[ref],matrix)
            if extra.boxes:
                c=OUT/'Data'/key/'collision23.hcl';d=OUT/'Data'/key/'damage24.hds';raw=c.read_bytes();hds=d.read_bytes()
                magic,count=struct.unpack_from('>4sI',raw);hm,n,ns,nt=struct.unpack_from('>4sIII',hds);assert magic==b'HCL1' and hm==b'HDS1' and n==count
                c.write_bytes(struct.pack('>4sI',magic,count+len(extra.boxes))+raw[8:]+b''.join(struct.pack('>8f',*b) for b in extra.boxes))
                d.write_bytes(struct.pack('>4sIII',hm,n+len(extra.boxes),ns,nt)+hds[16:16+n]+bytes(len(extra.boxes))+hds[16+n:])
                for p in [c,d]:m['files'][p.relative_to(OUT).as_posix()]=digest(p)
            m['collision_only_finalized']=True;m['collision_only_boxes']=len(extra.boxes)
            print('COLLISION ONLY',key,len(extra.boxes),flush=True)
        finally:asset.close()
    REPORT.write_text(json.dumps(r,ensure_ascii=False,indent=2),encoding='utf-8')

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--convert',action='store_true');p.add_argument('--metadata',action='store_true');p.add_argument('--collisions',action='store_true');a=p.parse_args()
    if a.convert:convert();collision_only();validate()
    elif a.collisions:collision_only();validate()
    elif a.metadata:metadata()
    else:validate()
