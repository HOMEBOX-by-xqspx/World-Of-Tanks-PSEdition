import struct
import json
import sys
from pathlib import Path
import xml.etree.ElementTree as ET

def prepare(root,out):
    root,out=Path(root),Path(out);sys.path.insert(0,str(root/'Tools/WoTAssetConverter'));from decode import packed
    base=root/'OriginProject/WorldOfTanks/Client_0.8.2/res/scripts/item_defs/vehicles/ussr'
    def read(p):
        b=p.read_bytes();return ET.fromstring(packed(b) if b[:4]==b'EN\xa1b' else b)
    vehicle=read(base/'is.xml');guns=read(base/'components/guns.xml');shells=read(base/'components/shells.xml')
    capacity=int(vehicle.findtext('turrets0/IS-85/guns/_85mm_D-5T/maxAmmo'));gun=next(n for n in guns.iter('_85mm_D-5T') if n.find('shots') is not None)
    rows=[]
    for i,shot in enumerate(gun.find('shots')):
        shell=shells.find(shot.tag);damage=int(float(shell.findtext('damage/armor')));pen=float(shot.findtext('piercingPower').split()[0]);speed=float(shot.findtext('speed'));portion=float(shot.findtext('defaultPortion'))
        rows.append({'id':shot.tag,'kind':shell.findtext('kind'),'damage':damage,'penetration':pen,'original_speed':speed,'default_portion':portion})
    if [r['kind'] for r in rows]!=['ARMOR_PIERCING','ARMOR_PIERCING_CR','HIGH_EXPLOSIVE']:raise ValueError('Unexpected IS stock shell types')
    counts=[int(capacity*r['default_portion']) for r in rows];counts[-1]+=capacity-sum(counts)
    data=struct.pack('>4sII',b'HBS1',capacity,3)+b''.join(struct.pack('>IIff',counts[i],r['damage'],r['penetration'],r['original_speed']) for i,r in enumerate(rows))
    out.mkdir(parents=True,exist_ok=True);(out/'ammo316.hbs').write_bytes(data)
    report={'capacity':capacity,'counts':counts,'shells':rows,'sources':['is.xml','components/guns.xml','components/shells.xml'],'projectile_physics':'Existing native velocity retained; AP/APCR/HE use original damage/penetration with existing arcade armor. HE area splash is not implemented.'}
    (root/'Reports/ammo316_conversion.json').write_text(json.dumps(report,indent=2),encoding='utf-8');return report
