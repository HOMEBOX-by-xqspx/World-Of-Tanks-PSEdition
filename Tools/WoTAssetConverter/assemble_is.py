import json, sys, zipfile, math
from pathlib import Path
import xml.etree.ElementTree as ET
from decode import packed, primitives
from export_is import read_mesh

def run(source,out):
    out.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(source) as z:
        lookup={n.lower():n for n in z.namelist()}
        def read(n): return z.read(lookup[n.lower()])
        base='vehicles/russian/R01_IS/normal/lod0/'
        parts=['Chassis','Hull','Turret_01','Gun_01']
        trees={p:ET.fromstring(packed(read(base+p+'.visual'))) for p in parts}
        def point(p,n):
            node=next(x for x in trees[p].iter('node') if x.findtext('identifier')==n)
            return tuple(map(float,node.findtext('transform').split()[-3:]))
        def add(a,b): return tuple(x+y for x,y in zip(a,b))
        h=(0,.9,0); t=add(h,point('Hull','HP_turretJoint')); g=add(t,point('Turret_01','HP_gunJoint'))
        offsets=dict(zip(parts,[(0,0,0),h,t,g])); records=[]; mats={}; missing=[]; count=0
        with (out/'IS_assembled.obj').open('w',encoding='ascii') as obj:
            obj.write('# Diagnostic bind-pose preview; Y up, +Z forward\nmtllib IS.mtl\n')
            for p in parts:
                sec=dict(primitives(read(base+p+'.primitives')))
                for rs in trees[p].findall('renderSet'):
                    geo=rs.find('geometry'); k=geo.findtext('vertices'); ik=geo.findtext('primitive'); k=k if k in sec else 'vertices'
                    fmt,vs,uv,idx=read_mesh(sec[k],sec[ik]); flip=rs.findtext('treatAsWorldSpaceObject')=='true'
                    mat=geo.find('primitiveGroup/material'); name=mat.findtext('identifier'); tex=next((q.findtext('Texture') for q in mat.findall('property') if (q.text or '').strip()=='diffuseMap'),None)
                    mats[name]=tex
                    label=p+'_'+k.replace('.','_'); obj.write('o '+label+'\nusemtl '+name+'\n')
                    pos=[add((x,y,-zz if flip else zz),offsets[p]) for x,y,zz in vs]
                    for a in pos: obj.write('v %.9g %.9g %.9g\n'%a)
                    for u,v in uv: obj.write('vt %.9g %.9g\n'%(u,1-v))
                    for j in range(0,len(idx),3):
                        tri=idx[j:j+3]; tri=tri[::-1] if flip else tri
                        obj.write('f '+' '.join(f'{count+x+1}/{count+x+1}' for x in tri)+'\n')
                    count+=len(vs); records.append(dict(part=label,vertices=len(vs),triangles=len(idx)//3,offset=offsets[p],reflected_z=flip,bounds=[[min(a),max(a)] for a in zip(*pos)]))
        with (out/'IS.mtl').open('w',encoding='ascii') as m:
            for name,tex in mats.items():
                m.write('newmtl '+name+'\nKd 0.7 0.7 0.7\n')
                if tex and tex.lower() in lookup:
                    dest=out/'textures'/Path(tex).name; dest.parent.mkdir(exist_ok=True); dest.write_bytes(read(tex)); m.write('map_Kd textures/'+dest.name+'\n')
                elif tex: missing.append(tex)
                m.write('\n')
        # Search other resource archives for the exact missing material path.
        resolved={}
        for pkg in sorted(source.parent.glob('*.pkg')):
            if pkg==source or not missing: continue
            try:
                with zipfile.ZipFile(pkg) as other:
                    names={n.lower():n for n in other.namelist()}
                    for tex in list(set(missing)):
                        if tex.lower() not in names: continue
                        dest=out/'textures'/Path(tex).name
                        dest.parent.mkdir(exist_ok=True); dest.write_bytes(other.read(names[tex.lower()]))
                        resolved[tex]=str(pkg.name)
                        missing=[x for x in missing if x!=tex]
            except (OSError,zipfile.BadZipFile) as e: print('Archive skipped:',pkg.name,e)
        if resolved:
            with (out/'IS.mtl').open('w',encoding='ascii') as m:
                for name,tex in mats.items():
                    m.write('newmtl '+name+'\nKd 0.7 0.7 0.7\n')
                    if tex and (tex.lower() in lookup or tex in resolved): m.write('map_Kd textures/'+Path(tex).name+'\n')
                    m.write('\n')
        report={'resolved_external_textures':resolved,'parts':records,'vertices':count,'triangles':sum(r['triangles'] for r in records),'missing_textures':sorted(set(missing)),'pivots':offsets,'notes':'Static diagnostic preview. Hull offset inferred from original nodes; Z reflection inferred from blend bones. No animated skinning or visual validation.'}
        (out/'assembly_report.json').write_text(json.dumps(report,indent=2),encoding='utf-8'); print('Vertices:',count,'Triangles:',report['triangles'],'Missing textures:',len(set(missing)))
if __name__=='__main__':
    root=Path(__file__).resolve().parents[2]; run(Path(sys.argv[1]) if len(sys.argv)>1 else root/'OriginProject/WorldOfTanks/Client_0.8.2/res/packages/vehicles_russian.pkg',Path(sys.argv[2]) if len(sys.argv)>2 else root/'Reports/is_assembled')
