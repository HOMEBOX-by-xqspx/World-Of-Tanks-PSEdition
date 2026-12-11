"""Deduplicated module geometry and lightweight valid loadout manifests (HBM3)."""
import argparse, base64, hashlib, json, math, struct
from pathlib import Path
from vehicles320 import Converter, ROOT, xml, floats, value
from decode import primitives
from export_is import read_mesh
from frontend340 import write_changed

class Loadouts(Converter):
    def __init__(self,root=ROOT):
        super().__init__(root);self.research=json.loads((self.root/'Reports/research340_sources.json').read_text(encoding='utf-8'))
        self.node_keys={(n.get('nation','ussr'),n['kind'],n['tag'],n['owner'] if n['kind'] in (1,2) else -1):n['node'] for n in self.research['nodes']}
        self.parts={};self.report=self.root/'Reports/loadouts340_conversion.json'
        old=json.loads(self.report.read_text(encoding='utf-8')) if self.report.exists() else {}
        self.old_parts={p['key']:p for p in old.get('parts',[])};self.old_loadouts=old.get('loadouts',[])
    def activate(self,nation):
        super().activate(nation)
        self.engines=xml((self.base/'components/engines.xml').read_bytes()).find('shared');self.radios=xml((self.base/'components/radios.xml').read_bytes()).find('shared')
    def node(self,kind,tag,owner):return self.node_keys[(self.nation,kind,tag,owner if kind in (1,2) else -1)]
    def part(self,role,path):
        path=self.resource_name(path)
        key=role+':'+path
        if key in self.parts:return self.parts[key]
        cached=self.old_parts.get(key)
        if cached and all((self.out/'Texture'/t['file']).is_file() and (not t.get('sha256') or hashlib.sha256((self.out/'Texture'/t['file']).read_bytes()).hexdigest()==t['sha256']) for t in cached['textures']) and (not cached['file'] or ((self.out/'Model'/cached['file']).is_file() and hashlib.sha256((self.out/'Model'/cached['file']).read_bytes()).hexdigest()==cached['sha256'])):
            self.parts[key]=cached;return cached
        ref,tree=self.visual(path);sections=dict(primitives(self.read(ref+'.primitives')));parts=[];points=[];textures={}
        for ri,rs in enumerate(tree.findall('renderSet')):
            geo=rs.find('geometry');vk=geo.findtext('vertices');ik=geo.findtext('primitive');vk=vk if vk in sections else 'vertices'
            _,vs,uv,ids=read_mesh(sections[vk],sections[ik]);flip=rs.findtext('treatAsWorldSpaceObject')=='true';ib=sections[ik];ni,ng=struct.unpack_from('<II',ib,64);size=4 if ib[:64].split(b'\0')[0]==b'list32' else 2
            groups=[struct.unpack_from('<4I',ib,72+ni*size+i*16) for i in range(ng)]
            for gi,pg in enumerate(geo.findall('primitiveGroup')):
                start,tri,_,_=groups[int((pg.text or '0').strip())];indices=ids[start:start+tri*3]
                if not indices:continue
                mat=pg.find('material');tex=next((p.findtext('Texture') for p in mat.findall('property') if (p.text or '').strip()=='diffuseMap'),None)
                if not tex:
                    if mat.findtext('fx','').endswith('lightonly.fx'):continue
                    raise ValueError('Missing diffuseMap '+path)
                try:texture=self.texture(tex)
                except ValueError:
                    if not tex.lower().endswith('.tga'):raise
                    texture=self.texture(tex[:-4]+'.dds')
                textures[texture['file']]=texture;mapping={};vertices=[];mapped=[]
                for index in indices:
                    if index not in mapping:
                        x,y,z=vs[index];z=-z if flip else z;mapping[index]=len(vertices);vertices.append((x,y,z,uv[index][0],1-uv[index][1]));points.append((x,y,z))
                    mapped.append(mapping[index])
                if flip:mapped=[v for i in range(0,len(mapped),3) for v in mapped[i:i+3][::-1]]
                parts.append((role+f'_{ri}_{gi}',int('track' in mat.findtext('identifier','').lower()),vertices,mapped,texture['file']))
        # A fixed casemate may contain only a dummy light-only turret; an empty
        # component is represented by no reference in the HBM3 assembly.
        filename='p34_'+hashlib.sha256(key.encode()).hexdigest()[:16]+'.hbm';blob=bytearray(struct.pack('>4sI',b'HBM2',len(parts)))
        for name,track,vertices,indices,texture in parts:
            blob+=struct.pack('>64sIII3f64s',name.encode(),track,len(vertices),len(indices),0,0,0,texture.encode())
            for vertex in vertices:blob+=struct.pack('>5f',*vertex)
            blob+=struct.pack('>'+str(len(indices))+'H',*indices)
        if parts:(self.out/'Model'/filename).write_bytes(blob)
        result={'key':key,'file':filename if parts else '', 'sha256':hashlib.sha256(blob).hexdigest(),'source':path,'textures':list(textures.values()),'low':[min(p[i] for p in points) for i in range(3)] if points else [0,0,0],'high':[max(p[i] for p in points) for i in range(3)] if points else [0,0,0],'turretJoint':self.joint(tree,'HP_turretJoint',[]),'gunJoint':self.joint(tree,'HP_gunJoint',[]),'vertices':sum(len(p[2]) for p in parts),'indices':sum(len(p[3]) for p in parts)}
        self.parts[key]=result;return result
    def build(self,vehicle,ch,turret,gun,serial):
        ident=vehicle.tag;doc=xml((self.base/(ident+'.xml')).read_bytes());index=next(i for i,n in enumerate(self.entries) if n.tag==ident);shared=self.guns.find('shared/'+gun.tag)
        paths={'Chassis':ch.findtext('models/undamaged'),'Hull':doc.findtext('hull/models/undamaged'),'Turret':turret.findtext('models/undamaged'),'Gun':gun.findtext('models/undamaged')}
        parts={role:self.part(role,path) for role,path in paths.items()}
        hp=floats(ch.findtext('hullPosition','0 0 0'));tp=[a+b for a,b in zip(hp,parts['Hull']['turretJoint'] or floats(doc.findtext('hull/turretPositions/turret','0 0 0')))];gp=[a+b for a,b in zip(tp,parts['Turret']['gunJoint'] or floats(turret.findtext('gunPosition','0 0 0')))]
        low=[min(parts['Chassis']['low'][i],parts['Hull']['low'][i]+hp[i]) for i in range(3)];high=[max(parts['Chassis']['high'][i],parts['Hull']['high'][i]+hp[i]) for i in range(3)];lift=max(0,-low[1]);pivots={'Chassis':[0,lift,0],'Hull':[hp[0],hp[1]+lift,hp[2]],'Turret':[tp[0],tp[1]+lift,tp[2]],'Gun':[gp[0],gp[1]+lift,gp[2]]}
        refs=[(p['file'],pivots[role]) for role,p in parts.items() if p['file']];blob=bytearray(struct.pack('>4sI',b'HBM3',len(refs)))
        for filename,pivot in refs:blob+=struct.pack('>64s3f',filename.encode(),*pivot)
        mesh=f'b34_{serial:04d}.hbm';dest=self.out/'Model'/mesh
        if not dest.exists() or dest.read_bytes()!=blob:dest.write_bytes(blob)
        ammo=[{'count':0,'damage':0,'pen':0,'speed':160,'gravity':9.81,'kind':i} for i in range(3)];capacity=int(value(gun,shared,'maxAmmo'))
        for shot in shared.find('shots'):
            shell=self.shells.find(shot.tag);kind=shell.findtext('kind');slot=2 if kind=='HIGH_EXPLOSIVE' else 1 if kind in ('ARMOR_PIERCING_CR','HOLLOW_CHARGE') else 0
            if slot==1 and not ammo[0]['damage'] and next(iter(shared.find('shots'))).tag==shot.tag:slot=0
            ammo[slot]={'count':int(capacity*float(shot.findtext('defaultPortion','0'))),'damage':int(float(shell.findtext('damage/armor'))),'pen':float(shot.findtext('piercingPower').split()[0]),'speed':float(shot.findtext('speed')),'gravity':float(shot.findtext('gravity','9.81')),'range':float(shot.findtext('maxDistance','2000')),'kind':{'ARMOR_PIERCING':0,'ARMOR_PIERCING_CR':1,'HIGH_EXPLOSIVE':2,'HOLLOW_CHARGE':3}[kind]}
        remain=capacity-sum(a['count'] for a in ammo);ammo[next((i for i in (2,0,1) if ammo[i]['damage']),0)]['count']+=remain
        yaw=floats(turret.findtext('yawLimits','-180 180'));pitch=floats(gun.findtext('pitchLimits') or shared.findtext('pitchLimits'));armor=doc.find('hull/armor');engine=self.engines.find(next(iter(doc.find('engines'))).tag);radio=self.radios.find(next(iter(doc.find('radios'))).tag)
        engineMass=float(engine.findtext('weight','0'));mass=sum(float(e.findtext('weight','0')) for e in (doc.find('hull'),ch,turret,shared,engine,radio));power=float(engine.findtext('power'));accel=max(1,min(4.5,power*746/max(1,mass*3)))
        tags=vehicle.findtext('tags','').split();cls=next(i for i,k in enumerate(['lightTank','mediumTank','heavyTank','AT-SPG','SPG']) if k in tags)
        r={'serial':serial,'vehicle':index,'id':ident,'nation':self.nation,'name':self.trans.gettext(vehicle.findtext('userString').split(':')[-1]).replace('\n',' '),'mesh':mesh,'mesh_sha256':hashlib.sha256(blob).hexdigest(),'chassis':self.node(1,ch.tag,index),'turret':self.node(2,turret.tag,index),'gun':self.node(3,gun.tag,index),'tier':int(vehicle.findtext('level')),'class':cls,'hp':int(float(doc.findtext('hull/maxHealth'))+float(turret.findtext('maxHealth'))),
        'forward':float(doc.findtext('speedLimits/forward'))/3.6,'reverse':float(doc.findtext('speedLimits/backward'))/3.6,'traverse':math.radians(float(ch.findtext('rotationSpeed'))),'trackScale':-float(ch.findtext('tracks/textureScale','-1')),'climb':math.radians(float(ch.findtext('maxClimbAngle','25'))),'halfX':max(abs(low[0]),abs(high[0])),'halfZ':max(abs(low[2]),abs(high[2])),'height':high[1]-low[1]+1,'hullY':hp[1]+lift,'turretX':tp[0],'turretY':tp[1]+lift,'turretZ':tp[2],'yawMin':math.radians(yaw[0]),'yawMax':math.radians(yaw[1]),'pitchMin':math.radians(-pitch[1]),'pitchMax':math.radians(-pitch[0]),'yawRate':math.radians(float(turret.findtext('rotationSpeed'))),'pitchRate':math.radians(value(gun,shared,'rotationSpeed')),'reload':value(gun,shared,'reloadTime'),'viewRange':float(turret.findtext('circularVisionRadius','240')),'dispersion':value(gun,shared,'shotDispersionRadius'),'ammo':ammo,'armor':[float(armor.findtext('armor_'+str(i),'10')) for i in range(1,6)],'acceleration':accel,'radioRange':float(radio.findtext('distance')),'aimTime':value(gun,shared,'aimingTime'),'clipCount':int(value(gun,shared,'clip/count','1')),'clipInterval':60/value(gun,shared,'clip/rate','60'),'mass':mass,'engineMass':engineMass,'enginePower':power,'maxLoad':float(ch.findtext('maxLoad','1000000')),'parts':[p['file'] for p in parts.values() if p['file']]}
        return r
    def run(self,batch=7):
        records=[];errors=[];count=len(self.entries);groups=math.ceil(count/batch);small,extra=divmod(count,groups);start=0
        for group in range(groups):
            end=start+small+(group<extra);print(f'MODULE GROUP {group+1}: {start+1}..{end}',flush=True)
            for i in range(start,end):
                vehicle=self.entries[i];self.activate(self.nations[i]);doc=xml((self.base/(vehicle.tag+'.xml')).read_bytes());before=len(records)
                for ch in doc.find('chassis'):
                    for turret in doc.find('turrets0'):
                        for gun in turret.find('guns'):
                            try:records.append(self.build(vehicle,ch,turret,gun,len(records)))
                            except Exception as exc:errors.append({'vehicle':vehicle.tag,'chassis':ch.tag,'turret':turret.tag,'gun':gun.tag,'error':str(exc)});print('MODULE ERROR',errors[-1],flush=True)
                print(f'OK {vehicle.tag}: {len(records)-before} loadouts',flush=True)
            self.report.write_text(json.dumps({'loadouts':records,'parts':list(self.parts.values()),'errors':errors},ensure_ascii=False,indent=2),encoding='utf-8');start=end
        hashes={}
        for part in self.parts.values():
            for texture in part['textures']:
                file=texture['file']
                if file not in hashes:hashes[file]=hashlib.sha256((self.out/'Texture'/file).read_bytes()).hexdigest()
                texture['sha256']=hashes[file]
        self.report.write_text(json.dumps({'loadouts':records,'parts':list(self.parts.values()),'errors':errors},ensure_ascii=False,indent=2),encoding='utf-8')
        self.header(records);return not errors
    def header(self,records):
        fields=['forward','reverse','traverse','trackScale','climb','halfX','halfZ','height','hullY','turretX','turretY','turretZ','yawMin','yawMax','pitchMin','pitchMax','yawRate','pitchRate','reload','viewRange','dispersion']
        out=['#pragma once','#include "VehicleCatalog320.hpp"','struct LoadoutData340 {struct Entry {unsigned vehicle,chassis,turret,gun;float mass,maxLoad,engineMass,enginePower;VehicleSpec320 spec;};',f'static constexpr unsigned Count={len(records)};','static const Entry& get(unsigned i){static const Entry data[]={']
        for r in records:
            strings=','.join(json.dumps(r[k],ensure_ascii=False) for k in ('id','name','mesh'));stats=','.join(f'{r[k]:.8f}f' for k in fields)
            ammo=','.join('{'+','.join([str(a['count']),str(a['damage']),f"{a['pen']:.6f}f",f"{a['speed']:.6f}f",f"{a['gravity']:.6f}f",str(a['kind']),f"{a.get('range',2000):.6f}f"] )+'}' for a in r['ammo'])
            spec='{'+strings+','+','.join(str(r[k]) for k in ('tier','class','hp'))+','+stats+',{'+ammo+'},{'+','.join(f'{v:.6f}f' for v in r['armor'])+'},'+','.join(f'{r[k]:.6f}f' for k in ('acceleration','radioRange','aimTime'))+','+str(r['clipCount'])+','+f"{r['clipInterval']:.6f}f"+'}'
            out.append('{'+','.join(str(r[k]) for k in ('vehicle','chassis','turret','gun'))+','+','.join(f'{r[k]:.6f}f' for k in ('mass','maxLoad','engineMass','enginePower'))+','+spec+'},')
        stock=[next(r['serial'] for r in records if r['vehicle']==v) for v in range(len(self.entries))]
        out+=['};return data[i<Count?i:0];}','static const Entry& stock(unsigned vehicle){static const unsigned ids[]={'+','.join(map(str,stock))+'};return get(ids[vehicle<VehicleCatalog320::Count?vehicle:0]);}','static const Entry* find(unsigned vehicle,unsigned chassis,unsigned turret,unsigned gun){for(unsigned i=0;i<Count;++i){const auto& e=get(i);if(e.vehicle==vehicle&&e.chassis==chassis&&e.turret==turret&&e.gun==gun)return &e;}return nullptr;}','};','']
        write_changed(self.root/'PS3Native/WoTLegacy/Renderer/LoadoutData340.hpp','\n'.join(out))

if __name__=='__main__':raise SystemExit(0 if Loadouts().run() else 1)
