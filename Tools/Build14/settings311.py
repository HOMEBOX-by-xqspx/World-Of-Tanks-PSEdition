"""Overlay the original settings icon in unused HUD cells; preserve the base atlas."""
import io
import json
import struct
import zipfile
from pathlib import Path
from PIL import Image

ENTRY='gui/maps/icons/buttons/settings.png'
BOX=(96,320,120,340)

def prepare(root,out,report_name='settings311_conversion.json'):
    root,out=Path(root),Path(out)
    path=out/'hud26_a128.hbtx';data=path.read_bytes()
    if len(data)!=8+512*512*4 or struct.unpack_from('>4sHH',data)!=(b'HBA4',512,512):
        raise ValueError('Settings311 requires the existing 512x512 RGBA HUD atlas')
    with zipfile.ZipFile(root/'OriginProject/WorldOfTanks/Client_0.8.2/res/packages/gui.pkg') as z:
        icon=Image.open(io.BytesIO(z.read(ENTRY))).convert('RGBA')
    if icon.size!=(24,20):raise ValueError('Unexpected original settings icon dimensions')
    atlas=Image.frombytes('RGBA',(512,512),data[8:]);atlas.paste(icon,BOX[:2])
    path.write_bytes(data[:8]+atlas.tobytes())
    report={'source':'gui.pkg::'+ENTRY,'size':list(icon.size),'atlas_box':list(BOX),'extra_texture_bytes':0,'destination':str(path)}
    (root/'Reports'/report_name).write_text(json.dumps(report,indent=2),encoding='utf-8')
    return report
