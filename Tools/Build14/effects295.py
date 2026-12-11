"""Build a small procedural effects atlas and darkened copies of original tank textures."""
import struct, math
from PIL import Image
from pathlib import Path

def prepare(assets):
    assets=Path(assets)
    atlas=Image.new('RGBA',(256,64))
    for tile in range(3):
        for y in range(64):
            for x in range(64):
                u=(x-31.5)/31.5; v=(y-31.5)/31.5
                r=math.hypot(u,v)
                noise=.87+.13*math.sin(u*13+v*9)*math.cos(v*17-u*5)
                a=max(0,1-r)*noise
                if tile==0: rgb=(70,68,65); alpha=int(175*a**.65)
                elif tile==1: rgb=(255,int(65+150*a),int(10+65*a)); alpha=int(245*a**.55)
                else: rgb=(255,int(100+155*a),int(20+190*a)); alpha=int(255*a**.5)
                if x in (0,63) or y in (0,63): alpha=0
                atlas.putpixel((tile*64+x,y),(*rgb,alpha))
    (assets/'fx295_a001.hbtx').write_bytes(struct.pack('>4sHH',b'HBA4',256,64)+atlas.tobytes())
    total=256*64*4+32*4*20+32*6*2
    for name in ('IS.hbtx','KV_track.hbtx'):
        raw=(assets/name).read_bytes(); magic,w,h=struct.unpack('>4sHH',raw[:8])
        if magic!=b'HBTX' or len(raw)!=8+w*h*3: raise ValueError('Invalid tank texture: '+name)
        im=Image.frombytes('RGB',(w,h),raw[8:]);im.thumbnail((512,512),Image.Resampling.LANCZOS)
        im=im.point([int(i*.38) for i in range(256)]*3)
        (assets/('wreck295_'+name)).write_bytes(struct.pack('>4sHH',b'HBTX',*im.size)+im.tobytes());total+=im.width*im.height*4
    return total
