"""Prepare a small native control descriptor from the supplied 0.8.2 item defs."""
import hashlib
import json
import math
import struct
import sys
from pathlib import Path
import xml.etree.ElementTree as ET

def prepare(root,out):
    root,out=Path(root),Path(out)
    sys.path.insert(0,str(root/'Tools/WoTAssetConverter'))
    from decode import packed
    base=root/'OriginProject/WorldOfTanks/Client_0.8.2/res/scripts/item_defs/vehicles/ussr'
    def read(path):
        data=path.read_bytes()
        return ET.fromstring(packed(data) if data[:4]==b'EN\xa1b' else data)
    vehicle=read(base/'is.xml');components=read(base/'components/guns.xml')
    # assemble_is.py currently selects Turret_01 / Gun_01: the stock IS-85/D-5T
    # configuration is the first original module pair matching these models.
    turret=vehicle.find('turrets0/IS-85');gun=turret.find('guns/_85mm_D-5T')
    if not turret.findtext('models/undamaged','').endswith('/Turret_01.model') or not gun.findtext('models/undamaged','').endswith('/Gun_01.model'):
        raise ValueError('Original control configuration no longer matches converted IS models')
    shared=next(e for e in components.iter('_85mm_D-5T') if e.find('pitchLimits') is not None)
    pitch=[float(v) for v in shared.findtext('pitchLimits').split()]
    yaw=float(turret.findtext('rotationSpeed'));elevation=float(shared.findtext('rotationSpeed'))
    yaw_limits=[float(v) for v in turret.findtext('yawLimits').split()]
    if yaw_limits!=[-180,180] or len(pitch)!=2 or not (-85<pitch[0]<0<pitch[1]<85) or not (0<yaw<=180 and 0<elevation<=180):
        raise ValueError('Unsupported original gun/turret limits')
    # Native tankModel rotates the gun by rx(-elevation): its positive angle is up.
    native=[math.radians(-pitch[1]),math.radians(-pitch[0]),math.radians(yaw),math.radians(elevation)]
    out.mkdir(parents=True,exist_ok=True);dest=out/'controls312.hbc';dest.write_bytes(struct.pack('>4s4f',b'HBC1',*native))
    source_files=[base/'is.xml',base/'components/guns.xml']
    report={'configuration':'IS-85 / _85mm_D-5T','selection':'First stock item definition matching existing Turret_01/Gun_01; shared geometry does not identify researched turret modules',
            'sources':[{'path':p.relative_to(root).as_posix(),'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in source_files],
            'original':{'pitch_degrees':pitch,'turret_degrees_per_second':yaw,'gun_degrees_per_second':elevation},
            'native':{'min_pitch':native[0],'max_pitch':native[1],'yaw_rate':native[2],'pitch_rate':native[3]},
            'format':'HBC1 + 4 big-endian float32; 20 bytes','destination':str(dest),
            'unchanged':'Arcade reload, damage, speed and dispersion formula; bots retain their current controls'}
    (root/'Reports/controls312_conversion.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    return report
