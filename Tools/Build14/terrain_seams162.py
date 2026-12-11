"""Blend only the outer four texels of copied LOD textures; no GPU changes."""
import struct
from collections import defaultdict

def smooth(runtime):
    raw=(runtime/'murovanka.hbw').read_bytes()
    magic,n=struct.unpack_from('>4sI',raw)
    if magic!=b'HBW1' or len(raw)!=8+n*4364:
        raise ValueError('Invalid height map')
    tiles={}
    for i in range(n):
        x,z=struct.unpack_from('>ii',raw,8+i*4364)
        path=runtime/f'{x&65535:04x}{z&65535:04x}o.hbtx'
        data=path.read_bytes();m,w,h=struct.unpack_from('>4sHH',data)
        if (m,w,h)!=(b'HBTX',128,128) or len(data)!=8+128*128*3:
            raise ValueError(f'Unexpected LOD texture size: {path}')
        tiles[x,z]=(path,data[8:])
    # Shared pixel coordinates, including four-way corners.
    refs=defaultdict(list)
    for (x,z),(_,data) in tiles.items():
        for j in range(128):
            for i in range(128) if j in (0,127) else (0,127):
                k=(j*128+i)*3
                refs[x*127+i,z*127+j].append(data[k:k+3])
    targets={k:tuple(round(sum(v[c] for v in vals)/len(vals)) for c in range(3)) for k,vals in refs.items() if len(vals)>1}
    before=sum(sum(max(v[c] for v in vals)-min(v[c] for v in vals) for c in range(3)) for vals in refs.values() if len(vals)>1)
    for (x,z),(path,src) in tiles.items():
        dst=bytearray(src)
        for j in range(128):
            for i in range(128) if j<4 or j>=124 else (*range(4),*range(124,128)):
                a=x*127+i;b=z*127+j;k=(j*128+i)*3
                exact=targets.get((a,b))
                if exact is not None:
                    dst[k:k+3]=bytes(exact);continue
                near=[(1-d/4,targets[key]) for d,key in ((i,(x*127,b)),(127-i,(x*127+127,b)),(j,(a,z*127)),(127-j,(a,z*127+127))) if d<4 and key in targets]
                if not near:continue
                weight=max(w for w,t in near);total=sum(w for w,t in near)
                for c in range(3):dst[k+c]=round(src[k+c]*(1-weight)+weight*sum(w*t[c] for w,t in near)/total)
        path.write_bytes(struct.pack('>4sHH',b'HBTX',128,128)+dst)
    return {'tiles':n,'shared_border_pixels':len(targets),'border_rgb_difference_sum_before':before,'blend_width_texels':4,'texture_resolution':128,'source_files_unchanged':True}
