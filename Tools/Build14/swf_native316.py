"""Read original symbol layouts, Scale9Grid and embedded DefineFont3 outlines.
No ActionScript execution, no external decompiler, no replacement artwork.
"""
import copy
import struct
import zlib

class Bits:
    def __init__(self,b,p=0):self.b=b;self.p=p*8
    def u(self,n):
        value=0
        for _ in range(n):value=(value<<1)|((self.b[self.p//8]>>(7-self.p%8))&1);self.p+=1
        return value
    def s(self,n):
        value=self.u(n);return value-(1<<n) if n and value&(1<<(n-1)) else value
    def align(self):self.p=(self.p+7)//8*8;return self.p//8
    def rect(self):
        n=self.u(5);v=[self.s(n) for _ in range(4)];self.align();return [v[0]/20,v[2]/20,v[1]/20,v[3]/20]
    def matrix(self):
        sx=sy=1.;r0=r1=0.
        if self.u(1):n=self.u(5);sx=self.s(n)/65536;sy=self.s(n)/65536
        if self.u(1):n=self.u(5);r0=self.s(n)/65536;r1=self.s(n)/65536
        n=self.u(5);tx=self.s(n)/20;ty=self.s(n)/20;self.align();return [sx,r1,r0,sy,tx,ty]
    def color(self):
        add=self.u(1);mult=self.u(1);n=self.u(4)
        values=[self.s(n)/256 for _ in range(4)] if mult else [1,1,1,1]
        offsets=[self.s(n) for _ in range(4)] if add else [0,0,0,0]
        self.align();return {'mult':values,'add':offsets}

def tags(raw):
    p=0
    while p+2<=len(raw):
        n=struct.unpack_from('<H',raw,p)[0];p+=2;tag=n>>6;size=n&63
        if size==63:size=struct.unpack_from('<I',raw,p)[0];p+=4
        if p+size>len(raw):raise ValueError('Truncated SWF')
        data=raw[p:p+size];p+=size;yield tag,data
        if tag==0:break

def body(raw):
    if raw[:3]==b'CWS':raw=b'FWS'+raw[3:8]+zlib.decompress(raw[8:])
    if raw[:3]!=b'FWS':raise ValueError('Unsupported SWF signature')
    bits=Bits(raw,8);stage=bits.rect();return stage,raw[bits.align()+4:]

def place(data,previous):
    flags=data[0];depth=struct.unpack_from('<H',data,1)[0];p=3;v=copy.deepcopy(previous.get(depth,{'depth':depth})) if flags&1 else {'depth':depth}
    if flags&2:v['id']=struct.unpack_from('<H',data,p)[0];p+=2
    if flags&4:bits=Bits(data,p);v['matrix']=bits.matrix();p=bits.align()
    if flags&8:bits=Bits(data,p);v['color']=bits.color();p=bits.align()
    if flags&16:v['ratio']=struct.unpack_from('<H',data,p)[0];p+=2
    if flags&32:end=data.index(0,p);v['name']=data[p:end].decode('utf-8','replace');p=end+1
    if flags&64:v['clipDepth']=struct.unpack_from('<H',data,p)[0]
    return depth,v

def layout(raw):
    stage,stream=body(raw);symbols={};exports={};grids={};imports={}
    def timeline(stream):
        current={};frames=[];labels={};frame=0;keyframes={}
        for tag,data in tags(stream):
            if tag==26:depth,node=place(data,current);current[depth]=node
            elif tag==28:current.pop(struct.unpack_from('<H',data)[0],None)
            elif tag==4:
                char,depth=struct.unpack_from('<HH',data);m=Bits(data,4).matrix();current[depth]={'id':char,'depth':depth,'matrix':m}
            elif tag==43:labels[data.split(b'\0')[0].decode('utf-8','replace')]=frame
            elif tag==1:
                ordered=[current[k] for k in sorted(current)]
                if frame<12:frames.append(copy.deepcopy(ordered))
                if frame==0 or frame in labels.values():keyframes[str(frame)]=copy.deepcopy(ordered)
                frame+=1
            elif tag in (57,71):
                end=data.index(0);url=data[:end].decode('utf-8');p=end+1+(2 if tag==71 else 0);n=struct.unpack_from('<H',data,p)[0];p+=2
                for _ in range(n):char=struct.unpack_from('<H',data,p)[0];end=data.index(0,p+2);imports[char]={'file':url,'name':data[p+2:end].decode('utf-8')};p=end+1
            elif tag==39:
                char,count=struct.unpack_from('<HH',data);symbols[char]={'type':'sprite','frame_count':count,**timeline(data[4:])}
            elif tag in (2,22,32,83):
                char=struct.unpack_from('<H',data)[0];bits=Bits(data,2);rect=bits.rect()
                if tag==83:bits.rect();bits.u(8)
                p=bits.align();count=data[p];p+=1
                if count==255:count=struct.unpack_from('<H',data,p)[0];p+=2
                refs=[]
                for _ in range(count):
                    kind=data[p];p+=1
                    if kind==0:p+=4 if tag in (32,83) else 3
                    elif kind in (0x40,0x41,0x42,0x43):refs.append(struct.unpack_from('<H',data,p)[0]);p+=2;bits=Bits(data,p);bits.matrix();p=bits.align()
                    elif kind in (0x10,0x12,0x13):
                        bits=Bits(data,p);bits.matrix();p=bits.align();n=data[p]&15;p+=1+n*(5 if tag in (32,83) else 4)
                        if kind==0x13:p+=2
                    else:raise ValueError('Unsupported fill style '+str(kind))
                symbols[char]={'type':'shape','bounds':rect,'bitmaps':refs}
            elif tag in (20,36):
                char=struct.unpack_from('<H',data)[0];w,h=struct.unpack_from('<HH',data,3);symbols[char]={'type':'bitmap','bounds':[0,0,w,h]}
            elif tag==37:
                char=struct.unpack_from('<H',data)[0];bits=Bits(data,2);symbols[char]={'type':'text','bounds':bits.rect()}
            elif tag==78:char=struct.unpack_from('<H',data)[0];grids[char]=Bits(data,2).rect()
            elif tag==56:
                p=2
                for _ in range(struct.unpack_from('<H',data)[0]):
                    char=struct.unpack_from('<H',data,p)[0];end=data.index(0,p+2);exports[data[p+2:end].decode('utf-8','replace')]=char;p=end+1
        return {'frames':frames,'labels':labels,'keyframes':keyframes}
    root=timeline(stream)
    return {'stage':stage,'exports':exports,'imports':imports,'grids':grids,'symbols':symbols,'root':root}

def contours(raw):
    bits=Bits(raw);fill=bits.u(4);line=bits.u(4);paths=[];path=[];x=y=0
    for _ in range(100000):
        if bits.u(1):
            straight=bits.u(1);n=bits.u(4)+2
            if not path:path=[(x,y)]
            if straight:
                if bits.u(1):x+=bits.s(n);y+=bits.s(n)
                elif bits.u(1):y+=bits.s(n)
                else:x+=bits.s(n)
                path.append((x,y))
            else:
                cx=x+bits.s(n);cy=y+bits.s(n);ax=cx+bits.s(n);ay=cy+bits.s(n)
                for i in range(1,9):t=i/8;path.append(((1-t)**2*x+2*(1-t)*t*cx+t*t*ax,(1-t)**2*y+2*(1-t)*t*cy+t*t*ay))
                x,y=ax,ay
        else:
            flags=bits.u(5)
            if not flags:
                if path:paths.append(path)
                return paths
            if flags&1:
                if path:paths.append(path)
                n=bits.u(5);x=bits.s(n);y=bits.s(n);path=[(x,y)]
            if flags&2:bits.u(fill)
            if flags&4:bits.u(fill)
            if flags&8:bits.u(line)
            if flags&16:raise ValueError('New styles in font glyph')
    raise ValueError('Glyph edge limit')

def fonts(raw):
    _,stream=body(raw);out={}
    for tag,data in tags(stream):
        if tag!=75:continue
        char=struct.unpack_from('<H',data)[0];flags=data[2];length=data[4];name=data[5:5+length].rstrip(b'\0').decode('utf-8');p=5+length;n=struct.unpack_from('<H',data,p)[0];p+=2;start=p;fmt='I' if flags&8 else 'H';step=4 if flags&8 else 2
        offsets=struct.unpack_from('<'+fmt*(n+1),data,p);codes_at=start+offsets[-1];wide=bool(flags&4);codes=struct.unpack_from('<'+('H' if wide else 'B')*n,data,codes_at);p=codes_at+n*(2 if wide else 1)
        if not flags&128:continue
        ascent,descent,leading=struct.unpack_from('<hhh',data,p);p+=6;advances=struct.unpack_from('<'+'h'*n,data,p)
        out[char]={'name':name,'ascent':ascent,'descent':descent,'leading':leading,'glyphs':{code:{'advance':advance,'raw':data[start+offsets[i]:start+offsets[i+1]]} for i,(code,advance) in enumerate(zip(codes,advances))}}
    return out
