"""Prepare only the newly requested original effects; reuse all previous PCM."""
import hashlib
import json
import struct
import subprocess
from pathlib import Path
from audio28 import convert

SOUNDS=[('gun85','gun_main_85-107mm',1),('ricochet','hit_armor_ricochet',1),
        ('blocked','tank_hit_armor_not_pierce',1),('collision','hit_collision_with_an_obstacle',1),
        ('trackhit','hit_treads',1),('burning','objects_fire_burning',1),
        ('trackbroken','ingame_voice',312),('trackrepaired','ingame_voice',316),('notpierced','ingame_voice',31)]

def prepare(root):
    root=Path(root);dest=root/'PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR/Sound'
    dest.mkdir(parents=True,exist_ok=True)
    report_path=root/'Reports/sounds316_conversion.json'
    previous=json.loads(report_path.read_text(encoding='utf-8')) if report_path.exists() else {}
    cached={r['id']:r for r in previous.get('clips',[])};records=[]
    cli=root/'Tools/Audio28/vgmstream/vgmstream-cli.exe'
    tmp=root/'Temp/sounds316_decode';tmp.mkdir(parents=True,exist_ok=True)
    for name,bank,index in SOUNDS:
        source=root/'OriginProject/WorldOfTanks/Client_0.8.2/res/audio'/(bank+'.fsb')
        target=dest/('a316_'+name+'.hba');sha=hashlib.sha256(source.read_bytes()).hexdigest();old=cached.get(name,{})
        if target.exists() and old.get('source_sha256')==sha and old.get('index')==index and old.get('sha256')==hashlib.sha256(target.read_bytes()).hexdigest():
            records.append(old);continue
        wav=Path(tmp)/(name+'.wav')
        subprocess.run([str(cli),'-s',str(index),'-i','-o',str(wav),str(source)],check=True,stdout=subprocess.DEVNULL,timeout=60)
        info=convert(wav,target,False)
        records.append(dict(id=name,source=source.relative_to(root).as_posix(),source_sha256=sha,index=index,**info,sha256=hashlib.sha256(target.read_bytes()).hexdigest()))
    # Count previous files through the existing organized layout, not a duplicate staging copy.
    usr=dest.parent;old=list(dest.glob('a28_*.hba')) or list((usr/'Runtime').glob('a28_*.hba'))
    total=sum(p.stat().st_size-16 for p in old)+sum(r['bytes'] for r in records)
    if len(old)!=23 or total>28*1024*1024:raise ValueError(f'Audio PCM budget invalid: {len(old)} base clips, {total} bytes')
    report={'clips':records,'new_pcm_bytes':sum(r['bytes'] for r in records),'total_pcm_bytes':total,'budget_bytes':28*1024*1024}
    report_path.write_text(json.dumps(report,indent=2),encoding='utf-8');return report
