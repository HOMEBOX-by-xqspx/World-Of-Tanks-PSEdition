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

def primitives(b):
    if b[:4]!=b'eN\xa1B': raise ValueError('not primitives')
    end=len(b)-4; p=end-struct.unpack_from('<I',b,end)[0]; limit=p; offset=4; out=[]
    if p<4: raise ValueError('bad directory')
    while p<end:
        size=struct.unpack_from('<I',b,p)[0]; length=struct.unpack_from('<I',b,p+20)[0]; p+=24
        if p+length>end or offset+size>limit: raise ValueError('bad entry')
        name=b[p:p+length].decode('ascii'); data=b[offset:offset+size]; out.append((name,data)); p+=(length+3)&~3; offset+=(size+3)&~3
    if p!=end or offset!=limit: raise ValueError('directory mismatch')
    return out

def inspect(n,b):
    if b[:4]==b'EN\xa1b': return [('decoded.xml',packed(b))]
    if b[:4]==b'eN\xa1B': return [('sections/'+name,data) for name,data in primitives(b)]
    if n.endswith('.cdata'):
        with zipfile.ZipFile(io.BytesIO(b)) as z:
            out=[]
            for i in z.infolist():
                if i.is_dir(): continue
                d=z.read(i); out.append(('sections/'+i.filename,d)); p=d.find(b'\x89PNG\r\n\x1a\n')
                if p>=0: out.append(('images/'+i.filename+'.png',d[p:]))
            return out
    return []

def safe_write(root,name,data):
    path=(root/name).resolve()
    if root.resolve() not in path.parents: raise ValueError('unsafe path')
    path.parent.mkdir(parents=True,exist_ok=True); path.write_bytes(data)

def run(source,output):
    report=[]
    with zipfile.ZipFile(source) as z:
        for i in z.infolist():
            if i.is_dir(): continue
            try:
                parts=inspect(i.filename,z.read(i));
                for name,data in parts: safe_write(output,i.filename+'/'+name,data)
                report.append({'file':i.filename,'outputs':[n for n,d in parts]})
            except Exception as e: report.append({'file':i.filename,'error':str(e)})
    output.mkdir(parents=True,exist_ok=True); (output/'report.json').write_text(json.dumps(report,indent=2),encoding='utf-8'); print('Decoded:',sum(bool(x.get('outputs')) for x in report),'errors:',sum('error' in x for x in report)); return report
if __name__=='__main__': run(pathlib.Path(sys.argv[1]),pathlib.Path(sys.argv[2]))
