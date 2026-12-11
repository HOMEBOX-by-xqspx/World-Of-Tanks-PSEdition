from pathlib import Path
from PIL import Image
import struct, json
ROOT=Path(__file__).resolve().parents[2]
OUT=ROOT/'PS3Native/WoTLegacy/Assets/Runtime'
def run(runtime=OUT,terrain=ROOT/'Reports/terrain_export'):
    report=[]
    files=[(runtime/'IS.dds',512),(runtime/'KV_track.dds',256)]+[(p,128) for p in sorted(terrain.glob('????????o.dds'))]
    for p,limit in files:
        dst=runtime/(p.stem+'.hbtx')
        try:
            with Image.open(p) as im:
                im=im.convert('RGB'); im.thumbnail((limit,limit),Image.Resampling.LANCZOS)
                dst.write_bytes(struct.pack('>4sHH',b'HBTX',*im.size)+im.tobytes())
                report.append({'file':p.name,'size':im.size,'bytes':dst.stat().st_size})
        except Exception as e:
            if dst.exists(): dst.unlink()
            report.append({'file':p.name,'error':str(e)})
    result={'textures':report,'terrain_count':len(files)-2,'errors':sum('error' in r for r in report)}
    (ROOT/'Reports').mkdir(exist_ok=True)
    (ROOT/'Reports/preview_texture_report.json').write_text(json.dumps(result,indent=2))
    print('Textures:',len(files),'errors:',result['errors'])
    return result['errors']==0 and len(files)>2
if __name__=='__main__': raise SystemExit(0 if run() else 1)
