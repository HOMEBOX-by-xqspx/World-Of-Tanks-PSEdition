"""Bounded extraction of original SWF lossless bitmap assets, without executing AS."""
import struct
import zlib
import numpy as np
from PIL import Image

def bitmaps(raw):
    if raw[:3]==b'CWS':raw=b'FWS'+raw[3:8]+zlib.decompress(raw[8:])
    if raw[:3]!=b'FWS' or len(raw)!=struct.unpack_from('<I',raw,4)[0]:raise ValueError('Invalid/unhandled SWF')
    bits=raw[8]>>3;p=8+(5+4*bits+7)//8+4;out={}
    while p+2<=len(raw):
        header=struct.unpack_from('<H',raw,p)[0];p+=2;tag=header>>6;size=header&63
        if size==63:size=struct.unpack_from('<I',raw,p)[0];p+=4
        if p+size>len(raw):raise ValueError('Truncated SWF tag')
        data=raw[p:p+size];p+=size
        if tag==0:break
        if tag not in (20,36) or len(data)<7 or data[2]!=5:continue
        asset=struct.unpack_from('<H',data)[0];w,h=struct.unpack_from('<HH',data,3)
        if not (0<w<=2048 and 0<h<=2048):raise ValueError('Bitmap dimensions out of bounds')
        pixels=zlib.decompress(data[7:]);
        if len(pixels)!=w*h*4:raise ValueError('Invalid lossless bitmap length')
        a=np.frombuffer(pixels,dtype=np.uint8).reshape(h,w,4).astype(np.uint32)
        alpha=a[:,:,0] if tag==36 else np.full((h,w),255,dtype=np.uint32)
        rgb=a[:,:,1:4]
        if tag==36:rgb=np.minimum(255,(rgb*255+alpha[:,:,None]//2)//np.maximum(alpha[:,:,None],1))
        rgba=np.concatenate((rgb,alpha[:,:,None]),axis=2).astype(np.uint8)
        out[asset]=Image.fromarray(rgba,'RGBA')
    return out
