"""Prepack RGB terrain into big-endian ARGB8 for native RSX uploads."""
import re, struct
from pathlib import Path
import numpy as np


def pack_rgb(raw):
    if len(raw)<8: raise ValueError('short terrain header')
    magic,w,h=struct.unpack_from('>4sHH',raw)
    if magic!=b'HBTX' or w!=h or w not in (128,256,512) or len(raw)!=8+w*h*3:
        raise ValueError('invalid terrain RGB')
    rgb=np.frombuffer(raw,dtype=np.uint8,offset=8).reshape(-1,3)
    argb=np.empty((len(rgb),4),dtype=np.uint8)
    argb[:,0]=255;argb[:,1:]=rgb
    return struct.pack('>4sHH',b'HBAR',w,h)+argb.tobytes()


def prepare(out,tiles):
    out=Path(out)
    names=sorted(p for p in out.glob('*.hbtx') if re.fullmatch(r'[0-9a-f]{8}o(?:_128|_256)?\.hbtx',p.name))
    if len(names)!=3*tiles: raise ValueError(f'expected {3*tiles} terrain files, got {len(names)}')
    total=0
    for p in names:
        raw=p.read_bytes(); packed=pack_rgb(raw)
        p.with_suffix('.hbar').write_bytes(packed);total+=len(packed)
        p.unlink() # package copy only; source runtime never modified
    return {'files':len(names),'disk_bytes':total,'format':'HBAR big-endian ARGB8, 512/256/128; 64 remains HBTX'}
