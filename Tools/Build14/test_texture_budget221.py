import sys,tempfile,io,struct
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from world22 import Batches
from PIL import Image
import numpy as np
class Assets:
    def get(self,ref):
        i=int(ref.split('.')[0]);b=io.BytesIO();Image.new('RGBA',(1024,512),(i%256,100,200,97)).save(b,'PNG');return b.getvalue()
with tempfile.TemporaryDirectory() as td:
    out=Path(td);b=Batches(out,Assets());m=np.eye(4,3,dtype=np.float32)
    v=np.array([[0,0,0,0,0],[1,0,0,1,0],[0,1,0,0,1]],np.float32);ix=np.array([0,1,2],np.uint16)
    for k in range(140):b.add(4,0,0,[(v,ix,(f'{k}.png',128 if k%4==0 else 0))],m)
    b.texture(('999.png',128)) # deliberately unused
    b.add(6,0,0,[(v,ix,'@sky')],m)
    r=b.fit_textures();assert r['before_bytes']>r['budget_bytes'] and r['after_bytes']<=r['budget_bytes'];assert r['unique_textures']==141;assert len(list(out.glob('*.hbtx')))==141
    actual=0
    for name,e in r['textures'].items():
        raw=(out/name).read_bytes();magic,w,h=struct.unpack_from('>4sHH',raw);actual+=w*h*4;assert [w,h]==e['size'];assert len(raw)==8+w*h*(4 if magic==b'HBA4' else 3)
        if e['alpha_reference']:assert magic==b'HBA4' and set(raw[11::4])=={97}
    assert actual==r['after_bytes'];assert b.write()==(141,141)
    print('PASS 141 used textures, alpha channel, actual VRAM, unused texture cleanup, geometry retained')
