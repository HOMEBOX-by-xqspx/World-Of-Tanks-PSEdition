"""Decode explicit original WoT banks using the installed vgmstream CLI."""
import json, subprocess, tempfile, wave, struct
from pathlib import Path
import numpy as np
# id, original bank, subsong, stereo (preserve spatial background)
SOUNDS=[('hangar','ambient_hangar_fon',1,True),('hangarfx','ambient_hangar_fx_common',1,True),('forest','ambient_birds_forest_birds',1,True),('idle','vehicles_heavy_is-2',1,False),('run','vehicles_heavy_is-2',3,False),('tracks','heavy_tank_treads',1,False),('gun','gun_large_115-152mm',1,False),('far','shot_large_far',1,False),('ground','hit_ground_large',1,False),('armor','tank_hit_armor_pierce',1,False),('death','hit_tank_death',1,False),('ui','gui_button_arrows',1,False),('play','gui_button_play',1,False)]
EXTRA=[('lobbymusic','music_lobby_load',1,True),('battlemusic','music_combat',6,True),('start1','ingame_voice',231,False),('start2','ingame_voice',232,False),('hit1','ingame_voice',44,False),('hit2','ingame_voice',45,False),('kill1','ingame_voice',155,False),('kill2','ingame_voice',156,False),('victory','ingame_voice',341,False),('defeat','ingame_voice',111,False)]
def convert(wav,out,stereo):
    with wave.open(str(wav),'rb') as w:
        rate,ch,n=w.getframerate(),w.getnchannels(),w.getnframes()
        if rate not in (22050,48000) or ch not in (1,2) or w.getsampwidth()!=2 or not 0<n<=48000*120: raise ValueError(f'Unexpected WAV: {wav} {rate} {ch} {n}')
        data=np.frombuffer(w.readframes(n),dtype='<i2').reshape(-1,ch).astype(np.int32)
    if not stereo and ch==2: data=(data[:,0:1]+data[:,1:2])//2
    if rate==48000:
        if len(data)%2: data=data[:-1]
        data=(data[::2]+data[1::2])//2
    else:
        x=np.arange(int(len(data)*24000/rate),dtype=np.float64)*rate/24000
        data=np.stack([np.interp(x,np.arange(len(data)),data[:,i]) for i in range(data.shape[1])],axis=1).round().astype(np.int32)
    raw=data.astype('>i2').tobytes(); out.write_bytes(struct.pack('>4sIII',b'HBA8',24000,data.shape[1],len(data))+raw)
    return {'rate':24000,'channels':data.shape[1],'frames':len(data),'bytes':len(raw)}
def prepare(root,res,dest,extended=False):
    cli=root/'Tools/Audio28/vgmstream/vgmstream-cli.exe'
    if not cli.is_file(): raise RuntimeError(f'Missing {cli}; run EXTRACT_AUDIO28.bat first')
    report=[]
    with tempfile.TemporaryDirectory(prefix='audio28_',dir=root/'Reports') as tmp:
        wav=Path(tmp)/'sample.wav'
        for name,bank,index,stereo in SOUNDS+(EXTRA if extended else []):
            source=res/'audio'/(bank+'.fsb')
            if not source.is_file(): raise RuntimeError(f'Missing original bank: {source}')
            if wav.exists(): wav.unlink()
            subprocess.run([str(cli),'-s',str(index),'-i','-o',str(wav),str(source)],check=True,timeout=180)
            info=convert(wav,dest/('a28_'+name+'.hba'),stereo)
            report.append(dict(id=name,bank=source.name,index=index,**info))
    total=sum(r['bytes'] for r in report)
    if total>(28 if extended else 16)*1024*1024: raise RuntimeError(f'Audio budget exceeded: {total}')
    (root/('Reports/audio282_build.json' if extended else 'Reports/audio28_build.json')).write_text(json.dumps(report,indent=2),encoding='utf-8')
    return total
