"""Stock USSR 0.8.2 catalogue and bounded native mesh/texture conversion in groups."""
import argparse
import gettext
import hashlib
import io
import json
import math
import struct
import sys
import zipfile
from pathlib import Path
import xml.etree.ElementTree as ET
from PIL import Image

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/WoTAssetConverter'))
from decode import packed,primitives
from export_is import read_mesh

def xml(raw):return ET.fromstring(packed(raw) if raw[:4]==b'EN\xa1b' else raw)
def floats(s):return [float(x) for x in s.split()]
def first(e):return next(iter(e))
def value(a,b,key,default=None):
    v=a.findtext(key) if a is not None else None
    if v is None and b is not None:v=b.findtext(key)
    if v is None:v=default
    if v is None:raise ValueError('Missing stock field '+key)
    return float(v)

class Converter:
    def __init__(self,root=ROOT):
        self.root=Path(root);self.res=self.root/'OriginProject/WorldOfTanks/Client_0.8.2/res'
        self.out=self.root/'PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR'
        self.external={};self.textures={};self.archives={};self.entries=[];self.nations=[]
        for nation in ('ussr','germany','usa','france','uk','china'):
            entries=xml((self.res/'scripts/item_defs/vehicles'/nation/'list.xml').read_bytes())
            ordered=[n for n in entries if n.tag!='Observer']
            if nation=='ussr':ordered.sort(key=lambda n:(n.tag!='IS',list(entries).index(n)))
            self.entries+=ordered;self.nations += [nation]*len(ordered)
        self.report_path=self.root/'Reports/vehicles320_conversion.json'
        old=json.loads(self.report_path.read_text(encoding='utf-8')) if self.report_path.exists() else {}
        self.old={(r.get('nation','ussr'),r['id']):r for r in old.get('vehicles',[])}
        self.activate('ussr')
    def activate(self,nation):
        self.nation=nation;self.base=self.res/'scripts/item_defs/vehicles'/nation
        package={'ussr':'vehicles_russian.pkg','germany':'vehicles_german.pkg','usa':'vehicles_american.pkg','france':'vehicles_french.pkg','uk':'vehicles_british.pkg','china':'vehicles_chinese.pkg'}[nation]
        if nation not in self.archives:self.archives[nation]=zipfile.ZipFile(self.res/'packages'/package)
        self.archive=self.archives[nation];self.names={n.lower():n for n in self.archive.namelist()}
        self.guns=xml((self.base/'components/guns.xml').read_bytes());self.shells=xml((self.base/'components/shells.xml').read_bytes())
        self.trans=gettext.GNUTranslations((self.res/'text/lc_messages'/(('gb' if nation=='uk' else nation)+'_vehicles.mo')).open('rb'))
        self.source_stamp=hashlib.sha256((self.base/'list.xml').read_bytes()+(self.base/'components/guns.xml').read_bytes()+(self.base/'components/shells.xml').read_bytes()).hexdigest()
    @staticmethod
    def resource_name(name):
        # The 0.8.2 regional archive has no Gold art; same hull uses original Type59 geometry.
        return name.replace('vehicles/chinese/Ch01_Type59_Gold/','vehicles/chinese/Ch01_Type59/')
    def read(self,name):
        name=self.resource_name(name)
        name=name.replace('\\','/');key=name.lower()
        if key in self.names:raw=self.archive.read(self.names[key])
        else:
            if key not in self.external:
                for p in sorted((self.res/'packages').glob('*.pkg')):
                    if p.name=='vehicles_russian.pkg':continue
                    with zipfile.ZipFile(p) as z:
                        n=next((n for n in z.namelist() if n.lower()==key),None)
                        if n:self.external[key]=(p,n);break
            if key not in self.external:raise ValueError('Missing original resource '+name)
            p,n=self.external[key]
            with zipfile.ZipFile(p) as z:raw=z.read(n)
        dest=self.root/'OriginProject/WorldOfTanks/Extracted'/name
        dest.parent.mkdir(parents=True,exist_ok=True)
        if not dest.exists() or dest.stat().st_size!=len(raw):dest.write_bytes(raw)
        return raw
    def texture(self,name):
        if name in self.textures:return self.textures[name]
        raw=self.read(name);image=Image.open(io.BytesIO(raw)).convert('RGBA');image.thumbnail((512,512),Image.Resampling.LANCZOS)
        key='v32_'+hashlib.sha256(raw).hexdigest()[:16]+'.hbtx';dest=self.out/'Texture'/key;dest.parent.mkdir(parents=True,exist_ok=True)
        alpha=image.getchannel('A').getextrema()[0]<255
        data=struct.pack('>4sHH',b'HBA4' if alpha else b'HBTX',*image.size)+(image if alpha else image.convert('RGB')).tobytes()
        if not dest.exists() or dest.read_bytes()!=data:dest.write_bytes(data)
        result={'file':key,'source':name,'bytes':len(data),'size':list(image.size),'alpha':alpha}
        self.textures[name]=result;return result
    def visual(self,model):
        m=xml(self.read(model));ref=m.findtext('nodefullVisual') or m.findtext('nodelessVisual')
        if not ref:raise ValueError('No visual in '+model)
        return ref,xml(self.read(ref+'.visual'))
    def joint(self,tree,name,fallback):
        for n in tree.iter('node'):
            if n.findtext('identifier')==name:return floats(n.findtext('transform'))[-3:]
        return fallback
    def convert(self,index,node):
        ident=node.tag;raw=(self.base/(ident+'.xml')).read_bytes();v=xml(raw)
        fingerprint=hashlib.sha256(raw+self.source_stamp.encode()+b'vehicle320-v2').hexdigest()
        cached=self.old.get((self.nation,ident))
        if cached and cached.get('fingerprint')==fingerprint and all((self.out/'Texture'/t['file']).exists() and (not t.get('sha256') or hashlib.sha256((self.out/'Texture'/t['file']).read_bytes()).hexdigest()==t['sha256']) for t in cached['textures']):
            p=self.out/'Model'/cached['mesh']
            if p.exists() and hashlib.sha256(p.read_bytes()).hexdigest()==cached['mesh_sha256']:return dict(cached,nation=self.nation)
        ch=first(v.find('chassis'));turret=first(v.find('turrets0'));gun=first(turret.find('guns'))
        shared=next((n for n in self.guns.iter(gun.tag) if n.find('shots') is not None),None)
        if shared is None:raise ValueError('No shared gun '+gun.tag)
        paths={'Chassis':ch.findtext('models/undamaged'),'Hull':v.findtext('hull/models/undamaged'),'Turret':turret.findtext('models/undamaged'),'Gun':gun.findtext('models/undamaged')}
        trees={};refs={}
        for role,path in paths.items():refs[role],trees[role]=self.visual(path)
        hp=floats(ch.findtext('hullPosition','0 0 0'))
        tp=[a+b for a,b in zip(hp,self.joint(trees['Hull'],'HP_turretJoint',floats(v.findtext('hull/turretPositions/turret','0 0 0'))))]
        gp=[a+b for a,b in zip(tp,self.joint(trees['Turret'],'HP_gunJoint',floats(turret.findtext('gunPosition','0 0 0'))))]
        pivots={'Chassis':[0,0,0],'Hull':hp,'Turret':tp,'Gun':gp};parts=[];textures={};hull_points=[]
        for role in paths:
            sections=dict(primitives(self.read(refs[role]+'.primitives')))
            for ri,rs in enumerate(trees[role].findall('renderSet')):
                geo=rs.find('geometry');vk=geo.findtext('vertices');ik=geo.findtext('primitive');vk=vk if vk in sections else 'vertices'
                fmt,vs,uv,ids=read_mesh(sections[vk],sections[ik]);flip=rs.findtext('treatAsWorldSpaceObject')=='true'
                vb=sections[ik];ni,ng=struct.unpack_from('<II',vb,64);size=4 if vb[:64].split(b'\0')[0]==b'list32' else 2
                groups=[struct.unpack_from('<4I',vb,72+ni*size+i*16) for i in range(ng)]
                for gi,pg in enumerate(geo.findall('primitiveGroup')):
                    group=int((pg.text or '0').strip());start,ntri,_,_=groups[group];subset=ids[start:start+ntri*3]
                    if not subset:continue
                    mat=pg.find('material');tex=next((q.findtext('Texture') for q in mat.findall('property') if (q.text or '').strip()=='diffuseMap'),None)
                    if not tex:
                        if mat.findtext('fx','').endswith('lightonly.fx'):continue
                        raise ValueError('No diffuseMap '+ident+' '+role)
                    try:texture=self.texture(tex)
                    except ValueError:
                        if not tex.lower().endswith('.tga'):raise
                        texture=self.texture(tex[:-4]+'.dds')
                    textures[texture['file']]=texture
                    used={};vertices=[];indices=[]
                    for ix in subset:
                        if ix not in used:
                            used[ix]=len(vertices);x,y,z=vs[ix];z=-z if flip else z
                            vertices.append((x,y,z,uv[ix][0],1-uv[ix][1]))
                            if role in ('Chassis','Hull'):hull_points.append((x+pivots[role][0],y+pivots[role][1],z+pivots[role][2]))
                        indices.append(used[ix])
                    if flip:indices=[x for i in range(0,len(indices),3) for x in indices[i:i+3][::-1]]
                    if len(vertices)>65535:raise ValueError('Mesh exceeds u16 vertices '+ident)
                    parts.append({'name':f'{role}_{ri}_{gi}','pivot':pivots[role],'texture':texture['file'],'track':int('track' in mat.findtext('identifier','').lower()),'vertices':vertices,'indices':indices})
        if not parts or not hull_points:raise ValueError('Empty assembled vehicle '+ident)
        low=[min(p[i] for p in hull_points) for i in range(3)];high=[max(p[i] for p in hull_points) for i in range(3)];lift=max(0,-low[1])
        blob=bytearray(struct.pack('>4sI',b'HBM2',len(parts)))
        for part in parts:
            pivot=part['pivot'].copy();pivot[1]+=lift
            blob+=struct.pack('>64sIII3f64s',part['name'].encode(),part['track'],len(part['vertices']),len(part['indices']),*pivot,part['texture'].encode())
            for vertex in part['vertices']:blob+=struct.pack('>5f',*vertex)
            blob+=struct.pack('>'+str(len(part['indices']))+'H',*part['indices'])
        mesh=f'v32_{index:03d}.hbm';dest=self.out/'Model'/mesh;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(blob)
        yaw=floats(turret.findtext('yawLimits','-180 180'));pitch=floats(gun.findtext('pitchLimits') or shared.findtext('pitchLimits'))
        capacity=int(value(gun,shared,'maxAmmo'));ammo=[{'count':0,'damage':0,'pen':0,'speed':160,'gravity':9.81,'kind':i} for i in range(3)]
        for shot in shared.find('shots'):
            shell=self.shells.find(shot.tag)
            if shell is None:raise ValueError('Missing shell '+shot.tag)
            kind=shell.findtext('kind');slot=2 if kind=='HIGH_EXPLOSIVE' else 1 if kind in ('ARMOR_PIERCING_CR','HOLLOW_CHARGE') else 0
            if slot==1 and not ammo[0]['damage'] and next(iter(shared.find('shots'))).tag==shot.tag:slot=0
            ammo[slot]={'count':int(capacity*float(shot.findtext('defaultPortion','0'))),'damage':int(float(shell.findtext('damage/armor'))),'pen':float(shot.findtext('piercingPower').split()[0]),'speed':float(shot.findtext('speed')),'gravity':float(shot.findtext('gravity','9.81')),'kind':{'ARMOR_PIERCING':0,'ARMOR_PIERCING_CR':1,'HIGH_EXPLOSIVE':2,'HOLLOW_CHARGE':3}[kind]}
        remainder=capacity-sum(a['count'] for a in ammo);fallback=next((i for i in (2,0,1) if ammo[i]['damage']),0);ammo[fallback]['count']+=remainder
        if not any(a['count'] for a in ammo):raise ValueError('Empty ammunition')
        tags=node.findtext('tags','').split();cls=next(i for i,k in enumerate(['lightTank','mediumTank','heavyTank','AT-SPG','SPG']) if k in tags)
        armor=v.find('hull/armor');armorvals=[float(armor.findtext('armor_'+str(i),'10')) for i in range(1,6)]
        r={'index':index,'id':ident,'nation':self.nation,'name':self.trans.gettext(node.findtext('userString').split(':')[-1]).replace('\n',' '),'tier':int(node.findtext('level')),'class':cls,'hidden':'secret' in tags,'mesh':mesh,'mesh_sha256':hashlib.sha256(blob).hexdigest(),'fingerprint':fingerprint,'textures':list(textures.values()),'parts':len(parts),'vertices':sum(len(p['vertices']) for p in parts),'triangles':sum(len(p['indices'])//3 for p in parts),'model_sources':paths,'stock_modules':[ch.tag,turret.tag,gun.tag],
           'hp':int(float(v.findtext('hull/maxHealth'))+float(turret.findtext('maxHealth'))),'forward':float(v.findtext('speedLimits/forward'))/3.6,'reverse':float(v.findtext('speedLimits/backward'))/3.6,'traverse':math.radians(float(ch.findtext('rotationSpeed'))),'trackScale':-float(ch.findtext('tracks/textureScale','-1')),'climb':math.radians(float(ch.findtext('maxClimbAngle','25'))),'halfX':max(abs(low[0]),abs(high[0])),'halfZ':max(abs(low[2]),abs(high[2])),'height':high[1]-low[1]+1,'hullY':hp[1]+lift,'turretX':tp[0],'turretY':tp[1]+lift,'turretZ':tp[2],'yawMin':math.radians(yaw[0]),'yawMax':math.radians(yaw[1]),'pitchMin':math.radians(-pitch[1]),'pitchMax':math.radians(-pitch[0]),'yawRate':math.radians(float(turret.findtext('rotationSpeed'))),'pitchRate':math.radians(value(gun,shared,'rotationSpeed')),'reload':value(gun,shared,'reloadTime'),'viewRange':float(turret.findtext('circularVisionRadius','240')),'dispersion':value(gun,shared,'shotDispersionRadius'),'ammo':ammo,'armor':armorvals,'asset_bytes':len(blob)+sum(x['bytes'] for x in textures.values())}
        if not (0<r['hp']<=5000 and .2<r['halfX']<4 and .4<r['halfZ']<8 and r['asset_bytes']<20*1024*1024):raise ValueError('Vehicle budget/bounds invalid '+ident)
        return r
    def run(self,batch=7):
        if not 5<=batch<=8:raise ValueError('Group target must be 5..8')
        records=[];errors=[];count=len(self.entries);groups=math.ceil(count/batch);small,extra=divmod(count,groups);start=0;group_report=[]
        for group in range(groups):
            end=start+small+(group<extra);group_report.append({'first':start,'last':end-1,'count':end-start})
            print(f'GROUP {group+1}: {start+1}..{end}',flush=True)
            for i in range(start,end):
                n=self.entries[i];self.activate(self.nations[i])
                try:
                    r=self.convert(i,n)
                    r['definition_sha256']=hashlib.sha256((self.base/(n.tag+'.xml')).read_bytes()).hexdigest()
                    for t in r['textures']:t['sha256']=hashlib.sha256((self.out/'Texture'/t['file']).read_bytes()).hexdigest()
                    records.append(r);print(f"OK {i:02d} {r['id']} {r['vertices']} vertices, {r['asset_bytes']} bytes",flush=True)
                except Exception as e:errors.append({'index':i,'id':n.tag,'error':str(e)});print('ERROR',n.tag,str(e),flush=True)
            report={'schema':1,'count':len(self.entries),'ready':len(records),'vehicles':records,'errors':errors,'batch_size':batch,'groups':group_report}
            self.report_path.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
            start=end
        if errors:return False
        self.header(records);return True
    def header(self,records):
        fields=['forward','reverse','traverse','trackScale','climb','halfX','halfZ','height','hullY','turretX','turretY','turretZ','yawMin','yawMax','pitchMin','pitchMax','yawRate','pitchRate','reload','viewRange','dispersion']
        roots={nat:next((r['index'] for r in records if r['nation']==nat and r['tier']==1),next(r['index'] for r in records if r['nation']==nat)) for nat in ('ussr','germany','usa','france','uk','china')}
        text=['#pragma once','#include "VehicleSpec320.hpp"','struct VehicleCatalog320 {',f'static constexpr unsigned Count={len(records)},SovietCount=65,NationCount=6;',
              'static bool battleEligible(unsigned i){return i!=134;}',
              'static bool appearanceFallback(unsigned i){return i==251;}',
              'static unsigned nation(unsigned i){return i<65?1:i<125?2:i<186?3:i<224?4:i<249?5:6;}',
              'static unsigned root(unsigned n){static const unsigned a[]={'+','.join(str(roots[n]) for n in ('ussr','germany','usa','france','uk','china'))+'};return a[n>=1&&n<=NationCount?n-1:0];}',
              'static unsigned starter(unsigned n){return n==6?Count:root(n);}',
              'static const char* nationName(unsigned n){static const char* a[]={"",u8"СССР",u8"Германия",u8"США",u8"Франция",u8"Британия",u8"Китай"};return a[n<=NationCount?n:0];}',
              'static const VehicleSpec320& get(unsigned i){static const VehicleSpec320 data[]={']

        for r in records:
            strings=','.join(json.dumps(r[k],ensure_ascii=False) for k in ['id','name','mesh'])
            stats=','.join(f'{r[k]:.8f}f' for k in fields)
            ammo=','.join('{'+','.join([str(a['count']),str(a['damage']),f"{a['pen']:.6f}f",f"{a['speed']:.6f}f",f"{a['gravity']:.6f}f",str(a['kind'])])+'}' for a in r['ammo'])
            text.append('{'+strings+','+str(r['tier'])+','+str(r['class'])+','+str(r['hp'])+','+stats+',{'+ammo+'},{'+','.join(f'{v:.6f}f' for v in r['armor'])+'}},')
        canonical={}
        visual=[]
        for r in records:visual.append(canonical.setdefault(r['mesh_sha256'],r['index']))
        text+=['};return data[i<Count?i:0];}','static unsigned visual(unsigned i){static const unsigned char ids[]={'+','.join(map(str,visual))+'};return ids[i<Count?i:0];}','};','']
        path=self.root/'PS3Native/WoTLegacy/Renderer/VehicleCatalog320.hpp';data='\n'.join(text)
        if not path.exists() or path.read_text(encoding='utf-8')!=data:path.write_text(data,encoding='utf-8')

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--batch-size',type=int,default=7);args=p.parse_args()
    raise SystemExit(0 if Converter().run(args.batch_size) else 1)
