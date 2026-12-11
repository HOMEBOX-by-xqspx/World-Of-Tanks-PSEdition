from pathlib import Path
import zipfile,json,hashlib
ROOT=Path(__file__).resolve().parents[2]
CLIENT=ROOT/'OriginProject/WorldOfTanks/Client_0.8.2'
OUT=ROOT/'Reports/format_samples.zip'
RULES={'11_murovanka.pkg':{'.chunk':3,'.cdata':2,'.settings':2,'.xml':3,'.visual':2,'.primitives':2},'vehicles_russian.pkg':{'.model':8,'.visual':8,'.primitives':5,'.dds':1},'misc.pkg':{'.xml':5}}
def run():
    OUT.parent.mkdir(exist_ok=True)
    report=[]
    with zipfile.ZipFile(OUT,'w',zipfile.ZIP_DEFLATED) as dest:
        for pkg,limits in RULES.items():
            counts={}
            with zipfile.ZipFile(CLIENT/'res/packages'/pkg) as src:
                for item in src.infolist():
                    name=item.filename; ext=Path(name).suffix.lower()
                    if pkg.startswith('vehicles') and not name.startswith('vehicles/russian/R01_IS/'): continue
                    if ext not in limits or counts.get(ext,0)>=limits[ext] or item.file_size>8*1024*1024: continue
                    data=src.read(item); counts[ext]=counts.get(ext,0)+1
                    dest.writestr(pkg+'/'+name,data)
                    report.append({'package':pkg,'path':name,'bytes':len(data),'header':data[:64].hex(),'sha256':hashlib.sha256(data).hexdigest()})
        dest.writestr('manifest.json',json.dumps(report,indent=2))
    print('Created:',OUT,'samples:',len(report))
if __name__=='__main__': run()
