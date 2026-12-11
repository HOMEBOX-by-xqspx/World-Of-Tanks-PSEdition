"""Original VLO water, clipped to prepared terrain; no terrain/object recook."""
import hashlib, io, json, math, struct, zipfile
from pathlib import Path
import numpy as np
from PIL import Image
from world22 import xml, Assets
from maps356 import MAPS, RES, OUT, ROOT

REPORT=ROOT/'Reports/water361_conversion.json'

def digest(data):return hashlib.sha256(data).hexdigest()

def clip(poly, distance):
    result=[]
    for a,b in zip(poly,poly[1:]+poly[:1]):
        da,db=distance(a),distance(b)
        if da>=0:result.append(a)
        if (da>=0)!=(db>=0):
            t=da/(da-db);result.append(tuple(x+(y-x)*t for x,y in zip(a,b)))
    return result

def surface(height, waters):
    magic,n=struct.unpack_from('>4sI',height);assert magic==b'HBW1'
    tiles=[];at=8
    for _ in range(n):
        x,z=struct.unpack_from('>ii',height,at);at+=8
        h=np.frombuffer(height,'>i4',1089,at).reshape(33,33)*.001;at+=1089*4;tiles.append((x,z,h))
    assert at==len(height)
    batches=[]
    for tx,tz,h in tiles:
        vertices=[]
        for water in waters:
            wx,level,wz=water['position'];sx,_,sz=water['size'];angle=water['orientation'];c,s=math.cos(angle),math.sin(angle)
            planes=[lambda p:level-p[1]-.01,
                    lambda p:sx*.5+(p[0]-wx)*c-(p[2]-wz)*s,
                    lambda p:sx*.5-(p[0]-wx)*c+(p[2]-wz)*s,
                    lambda p:sz*.5+(p[0]-wx)*s+(p[2]-wz)*c,
                    lambda p:sz*.5-(p[0]-wx)*s-(p[2]-wz)*c]
            for j in range(16):
                for i in range(16):
                    corners=[(tx*100+xx*6.25,float(h[zz*2,xx*2]),tz*100+zz*6.25) for xx,zz in [(i,j),(i+1,j),(i,j+1),(i+1,j+1)]]
                    for indices in [(0,2,1),(1,2,3)]:
                        poly=[corners[k] for k in indices]
                        for plane in planes:
                            if not poly:break
                            poly=clip(poly,plane)
                        for k in range(1,len(poly)-1):
                            for x,_,z in [poly[0],poly[k],poly[k+1]]:vertices.append((x,level+.015,z,x/24,z/24))
        if vertices:
            assert len(vertices)<=65535
            batches.append((tx,tz,vertices))
    out=bytearray(struct.pack('>4sI',b'HWT1',len(batches)))
    for tx,tz,vertices in batches:
        out.extend(struct.pack('>iiI',tx,tz,len(vertices)))
        out.extend(np.asarray(vertices,dtype='>f4').tobytes())
    assert len(out)<4*1024*1024
    return bytes(out),sum(len(v) for _,_,v in batches)

def prepare():
    previous=json.loads(REPORT.read_text(encoding='utf-8')) if REPORT.exists() else {'maps':[]}
    old={m['id']:m for m in previous['maps']};records=[];asset=None
    script=digest(Path(__file__).read_bytes())
    for key,_ in MAPS:
        source=RES/'packages'/f'{key}.pkg';folder='' if key==MAPS[0][0] else key+'/'
        height=(OUT/'Map'/folder/'murovanka.hbw').read_bytes();waters=[];sources=[];model_count=0;types={}
        with zipfile.ZipFile(source) as z:
            for name in z.namelist():
                if name.lower().endswith('o.chunk'):
                    model_count+=len(xml(z.read(name)).findall('model'))
                if not name.lower().endswith('.vlo'):continue
                raw=z.read(name);root=xml(raw);sources.append({'path':name,'sha256':digest(raw)})
                for node in root:
                    if node.tag=='editorOnly':continue
                    types[node.tag]=types.get(node.tag,0)+1
                    if node.tag!='water':continue
                    values=lambda tag,default:[float(x) for x in node.findtext(tag,default).split()]
                    water={'position':values('position','0 0 0'),'size':values('size','0 0 0'),'orientation':float(node.findtext('orientation','0')),'deep':values('deepColour','.3 .4 .5 1'),'reflection':values('reflectionTint','.8 .8 .8 1'),'wave':node.findtext('waveTexture')}
                    assert len(water['position'])==len(water['size'])==3 and min(water['size'][::2])>0
                    waters.append(water)
        signature=digest(json.dumps([script,digest(height),sources,waters],sort_keys=True).encode())
        record=old.get(key)
        if record and record['signature']==signature and all((OUT/p).is_file() and digest((OUT/p).read_bytes())==h for p,h in record['files'].items()):
            records.append(record);continue
        data,vertices=surface(height,waters);files={};path=OUT/'Data'/folder/'water361.hwt';path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(data);files[path.relative_to(OUT).as_posix()]=digest(data)
        if vertices:
            if asset is None:asset=Assets(RES,source)
            wave=waters[0]['wave']+'000.dds';normal=Image.open(io.BytesIO(asset.get(wave))).convert('RGB').resize((128,128),Image.Resampling.BILINEAR)
            a=np.asarray(normal,dtype=np.float32)/255;deep=np.array(waters[0]['deep'][:3]);reflection=np.array(waters[0]['reflection'][:3])
            colour=np.clip(deep*.65+reflection*.25+np.array([.02,.04,.06]),0,1)
            rgba=np.empty((128,128,4),np.uint8);rgba[:,:,:3]=np.uint8(np.clip(colour[None,None,:]*(.9+.2*a[:,:,:1]),0,1)*255);rgba[:,:,3]=225
            texture=struct.pack('>4sHH',b'HBA4',128,128)+rgba.tobytes();path=OUT/'Texture'/folder/'water361_a001.hbtx';path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(texture);files[path.relative_to(OUT).as_posix()]=digest(texture)
        records.append({'id':key,'signature':signature,'sources':sources,'water_surfaces':len(waters),'vlo_types':types,'original_model_placements':model_count,'vertices':vertices,'triangles':vertices//3,'geometry_bytes':vertices*22,'texture_gpu_bytes':65536 if vertices else 0,'files':files})
        print('water361',key,'surfaces',len(waters),'triangles',vertices//3,flush=True)
    if asset:asset.close()
    result={'maps':records,'method':'original VLO rectangles and levels; shoreline clipped to prepared terrain triangles; original normal000 DDS tint; no reflection target','originals_unchanged':True}
    REPORT.write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    return result

if __name__=='__main__':prepare()
