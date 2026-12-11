import io,json,struct,zipfile,sys,re
from pathlib import Path
from decode import packed

def run(source,out):
    out.mkdir(parents=True,exist_ok=True)
    records=[]; errors=[]
    with zipfile.ZipFile(source) as z:
        lookup={n.lower():n for n in z.namelist()}
        names=sorted(n for n in z.namelist() if n.lower().endswith('.cdata'))
        with zipfile.ZipFile(out/'terrain_samples.zip','w',zipfile.ZIP_DEFLATED) as samples:
            for i,n in enumerate(names):
                try:
                    raw=z.read(n)
                    with zipfile.ZipFile(io.BytesIO(raw)) as c:
                        b=c.read('terrain2/heights'); magic,w,h,unused,version,lo,hi,extra=struct.unpack_from('<4sIIIIfff',b)
                        p=b.find(b'\x89PNG\r\n\x1a\n'); assert magic==b'hmp\0' and p>=0
                        pw,ph,depth,ctype=struct.unpack_from('>IIBB',b,p+16); assert (w,h)==(pw,ph)
                        rec=dict(file=n,width=w,height=h,version=version,header_min=lo,header_max=hi,extra=extra,png_offset=p,png_depth=depth,png_color_type=ctype,sections=c.namelist())
                        records.append(rec)
                        # Include representative tiles, including high relief; no full map upload.
                        if i in {0,len(names)//4,len(names)//2,3*len(names)//4,len(names)-1}:
                            samples.writestr(n,raw)
                            chunk=n[:-6]+'.chunk'
                            if chunk.lower() in lookup: samples.writestr(chunk,z.read(lookup[chunk.lower()]))
                except Exception as e: errors.append(dict(file=n,error=str(e)))
            for n in z.namelist():
                if n.lower().endswith(('space.settings','flora.xml')): samples.writestr(n,z.read(n))
            (out/'terrain_report.json').write_text(json.dumps(dict(tiles=len(names),readable=len(records),records=records,errors=errors),indent=2),encoding='utf-8')
            samples.write(out/'terrain_report.json','terrain_report.json')
    print('Tiles:',len(names),'Readable:',len(records),'Errors:',len(errors))
    return records
if __name__=='__main__':
    root=Path(__file__).resolve().parents[2]
    run(Path(sys.argv[1]) if len(sys.argv)>1 else root/'OriginProject/WorldOfTanks/Client_0.8.2/res/packages/11_murovanka.pkg',Path(sys.argv[2]) if len(sys.argv)>2 else root/'Reports/terrain_probe')
