"""Bake slope lighting and soften tile borders in package copies only."""
from pathlib import Path
import struct, math, json, collections

def bake(runtime):
    data=(runtime/'murovanka.hbw').read_bytes(); magic,n=struct.unpack_from('>4sI',data)
    if magic!=b'HBW1' or len(data)!=8+n*4364: raise ValueError('Invalid HBW1')
    heights={}; tiles={}
    for k in range(n):
        x,z,*h=struct.unpack_from('>ii1089i',data,8+k*4364)
        name=f'{x&65535:04x}{z&65535:04x}o.hbtx'; p=runtime/name
        raw=p.read_bytes(); m,w,v=struct.unpack_from('>4sHH',raw)
        if m!=b'HBTX' or w!=128 or v!=128 or len(raw)!=8+w*v*3: raise ValueError(f'Invalid terrain texture: {p}')
        tiles[x,z]=bytearray(raw[8:])
        for j in range(33):
            for i in range(33): heights[x*32+i,z*32+j]=h[j*33+i]*.001
    def light(i,j):
        h=heights[i,j]; dx=(heights.get((i+1,j),h)-heights.get((i-1,j),h))/6.25; dz=(heights.get((i,j+1),h)-heights.get((i,j-1),h))/6.25
        return max(.65,min(1.2,.35+.75*(.85+.35*dx-.39*dz)/math.sqrt(1+dx*dx+dz*dz)))
    ls={k:light(*k) for k in heights}
    for (x,z),b in tiles.items():
        for j in range(128):
            v=j*32/127; iy=min(31,int(v)); fy=v-iy
            for i in range(128):
                u=i*32/127; ix=min(31,int(u)); fx=u-ix; a=x*32+ix;c=z*32+iy
                l=(ls[a,c]*(1-fx)+ls[a+1,c]*fx)*(1-fy)+(ls[a,c+1]*(1-fx)+ls[a+1,c+1]*fx)*fy
                k=(j*128+i)*3
                for q in range(3): b[k+q]=min(255,round(b[k+q]*l))
    # Blend up to 6 texels inward from a common boundary; corners share one average.
    edges=collections.defaultdict(list)
    for (x,z),b in tiles.items():
        for j in range(128):
            for i in range(128):
                if i in (0,127) or j in (0,127): edges[x*127+i,z*127+j].append((b,(j*128+i)*3))
    targets={k:tuple(round(sum(b[o+c] for b,o in refs)/len(refs)) for c in range(3)) for k,refs in edges.items() if len(refs)>1}
    for (x,z),b in tiles.items():
        for j in range(128):
            for i in range(128):
                candidates=[]
                for d,key in ((i,(x*127,z*127+j)),(127-i,(x*127+127,z*127+j)),(j,(x*127+i,z*127)),(127-j,(x*127+i,z*127+127))):
                    if d<6 and key in targets: candidates.append((1-d/6,targets[key]))
                if not candidates: continue
                weight=max(a for a,_ in candidates); total=sum(a for a,_ in candidates); k=(j*128+i)*3
                exact=targets.get((x*127+i,z*127+j))
                for c in range(3): b[k+c]=exact[c] if exact is not None else round(b[k+c]*(1-weight)+weight*sum(a*t[c] for a,t in candidates)/total)
        (runtime/f'{x&65535:04x}{z&65535:04x}o.hbtx').write_bytes(struct.pack('>4sHH',b'HBTX',128,128)+b)
    blob=bytearray()
    for y in range(64):
        for x in range(64):
            r=math.hypot((x-31.5)/31.5,(y-31.5)/31.5); a=round(125*max(0,min(1,(1-r)/.55))**2);blob.extend((0,0,0,a))
    (runtime/'blob.hbtx').write_bytes(struct.pack('>4sHH',b'HBTA',64,64)+blob)
    print(json.dumps({'stage':16,'baked_tiles':len(tiles),'shared_edge_pixels':len(targets),'blob_bytes':len(blob)+8}))
