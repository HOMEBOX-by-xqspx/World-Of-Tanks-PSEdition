import struct, zipfile, io, json, pathlib, xml.etree.ElementTree as ET, sys

def packed(b):
    if b[:4]!=b'EN\xa1b': raise ValueError('not packed XML')
    p=5; names=[]
    while True:
        e=b.index(0,p)
        if e==p: p+=1; break
        names.append(b[p:e].decode('utf-8')); p=e+1
    def value(t,d,el):
        if t==0: section(d,el)
        elif t==1: el.text=d.decode('utf-8',errors='replace')
        elif t==2: el.text=str(int.from_bytes(d,'little',signed=True))
        elif t==3:
            if len(d)%4: raise ValueError('float size')
            el.text=' '.join(format(x,'.9g') for x in struct.unpack('<'+'f'*(len(d)//4),d))
        elif t==4: el.text='true' if any(d) else 'false'
        else: el.set('packed_type',str(t)); el.text=d.hex()
    def section(d,el):
        count,first=struct.unpack_from('<HI',d); pos=6+6*count; start=0
        if pos>len(d): raise ValueError('bad table')
        entries=[(None,first)]+[struct.unpack_from('<HI',d,6+i*6) for i in range(count)]
        for key,desc in entries:
            end=desc&0xfffffff; t=desc>>28
            if not start<=end<=len(d)-pos: raise ValueError('bad offset')
            target=el if key is None else ET.SubElement(el,names[key])
            value(t,d[pos+start:pos+end],target); start=end
        if pos+start!=len(d): raise ValueError('trailing data')
    root=ET.Element('root'); section(b[p:],root); ET.indent(root); return ET.tostring(root,encoding='utf-8',xml_declaration=True)
