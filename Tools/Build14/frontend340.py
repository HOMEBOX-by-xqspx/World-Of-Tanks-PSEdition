"""Original USSR research graph, prices and user-authored bot dialogue cache."""
from pathlib import Path
import base64, gettext, hashlib, json, shutil, zipfile
import xml.etree.ElementTree as ET
from vehicles320 import ROOT, xml

KINDS={'vehicle':0,'chassis':1,'turret':2,'gun':3,'engine':4,'radio':5}

def workbook(path):
    ns={'s':'http://schemas.openxmlformats.org/spreadsheetml/2006/main'}
    with zipfile.ZipFile(path) as z:
        shared=[]
        if 'xl/sharedStrings.xml' in z.namelist():shared=[''.join(n.itertext()) for n in ET.fromstring(z.read('xl/sharedStrings.xml')).findall('s:si',ns)]
        rows=[]
        for row in ET.fromstring(z.read('xl/worksheets/sheet1.xml')).findall('s:sheetData/s:row',ns):
            cells={}
            for cell in row.findall('s:c',ns):
                value=cell.findtext('s:v','',ns)
                if cell.get('t')=='s':value=shared[int(value)]
                elif cell.get('t')=='inlineStr':value=''.join(cell.find('s:is',ns).itertext())
                cells[''.join(c for c in cell.get('r') if c.isalpha())]=value
            rows.append(cells)
    return rows[1:]

def prepare(root=ROOT):
    root=Path(root);res=root/'OriginProject/WorldOfTanks/Client_0.8.2/res'
    roster=json.loads((root/'Reports/vehicles320_conversion.json').read_text(encoding='utf-8'))['vehicles']
    contexts={}
    for nat in ('ussr','germany','usa','france','uk','china'):
        base=res/'scripts/item_defs/vehicles'/nat
        contexts[nat]=(xml((base/'list.xml').read_bytes()),gettext.GNUTranslations((res/'text/lc_messages'/(('gb' if nat=='uk' else nat)+'_vehicles.mo')).open('rb')),{kind:xml((base/'components'/(kind+'.xml')).read_bytes()).find('shared') for kind in ('guns','engines','radios')},base)
    nodes=[];index={};uses={};elements={};edges=[];stock=[]
    def add(kind,tag,owner,element,fallback=None):
        key=(nation,kind,tag,owner if kind in ('chassis','turret') else -1)
        if key in index:return index[key]
        ident=len(nodes);index[key]=ident
        source=element if element is not None and element.find('price') is not None else fallback
        price=source.find('price') if source is not None else None
        label=source.findtext('userString',tag) if source is not None else tag
        name=trans.gettext(label.split(':')[-1]).replace('\n',' ')
        nodes.append({'nation':nation,'node':ident,'kind':KINDS[kind],'tag':tag,'owner':owner,'name':name,'price':int(float(price.text or '0')) if price is not None else 0,'gold':price is not None and price.find('gold') is not None,'power':float(source.findtext('power','0')) if source is not None else 0,'weight':float(source.findtext('weight','0')) if source is not None else 0,'range':float(source.findtext('distance','0')) if source is not None else 0})
        elements[key]=element;return ident
    for i,v in enumerate(roster):
        nation=v.get('nation','ussr');listing,trans,shared,base=contexts[nation];add('vehicle',v['id'],i,listing.find(v['id']))
    for i,v in enumerate(roster):
        nation=v.get('nation','ussr');listing,trans,shared,base=contexts[nation]
        doc=xml((base/(v['id']+'.xml')).read_bytes());local={};initial=[]
        for kind,container in [('chassis','chassis'),('turret','turrets0'),('engine','engines'),('radio','radios')]:
            for j,n in enumerate(doc.find(container)):
                other=shared.get(container)
                fallback=other.find(n.tag) if other is not None else None
                ident=add(kind,n.tag,i,n,fallback);local[(kind,n.tag)]=ident
                if j==0:initial.append(ident)
                uses.setdefault(ident,set()).add(i)
        for ti,turret in enumerate(doc.find('turrets0')):
            for gi,n in enumerate(turret.find('guns')):
                ident=add('gun',n.tag,i,n,shared['guns'].find(n.tag));local[('gun',n.tag)]=ident;uses.setdefault(ident,set()).add(i)
                if ti==0 and gi==0:initial.append(ident)
        stock.append(initial)
        parents={child:parent for parent in doc.iter() for child in parent}
        for unlocks in doc.iter('unlocks'):
            parent=parents[unlocks];kind=next((k for k in ('chassis','turret','gun','engine','radio') if (k,parent.tag) in local),None)
            if kind is None:raise ValueError('Unknown unlock parent '+v['id']+' '+parent.tag)
            source=local[(kind,parent.tag)]
            for target in unlocks:
                if target.tag not in KINDS:raise ValueError('Unknown unlock kind '+target.tag)
                tag=(target.text or '').strip()
                if target.get('packed_type')=='5':tag=base64.b64encode(bytes.fromhex(tag)).decode('ascii')
                dest=next((x['node'] for x in nodes if x['kind']==0 and x['nation']==nation and x['tag']==tag),None) if target.tag=='vehicle' else local.get((target.tag,tag))
                if dest is None:
                    # Some historical unlocks point to a module absent from this hull's fit list.
                    edges.append({'from':source,'to':-1,'xp':int(float(target.findtext('cost'))),'vehicle':i,'missing':target.tag+':'+tag});continue
                edges.append({'from':source,'to':dest,'xp':int(float(target.findtext('cost'))),'vehicle':i})
    report={'nodes':nodes,'edges':edges,'stock':stock,'vehicle_count':len(roster),'module_count':len(nodes)-len(roster),'uses':{str(k):sorted(v) for k,v in uses.items()}}
    (root/'Reports/research340_sources.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    renderer=root/'PS3Native/WoTLegacy/Renderer'
    out=['#pragma once','#include <cstdint>','struct ResearchData340 {','struct Node {unsigned kind,owner,price;bool gold;const char* tag;const char* name;float power,weight,range;};','struct Edge {unsigned from,to,xp,vehicle;};',f'static constexpr unsigned Count={len(nodes)},VehicleCount={len(roster)};','static const Node& node(unsigned i){static const Node data[]={']
    for n in nodes:out.append('{'+','.join([str(n['kind']),str(n['owner']),str(n['price']),str(n['gold']).lower(),json.dumps(n['tag'],ensure_ascii=False),json.dumps(n['name'],ensure_ascii=False),f"{n['power']:.6f}f",f"{n['weight']:.6f}f",f"{n['range']:.6f}f"])+'},')
    out+=['};return data[i<Count?i:0];}','static const Edge* edges(unsigned& count){static const Edge data[]={']
    for e in edges:
        if e['to']>=0:out.append('{'+','.join(str(e[k]) for k in ('from','to','xp','vehicle'))+'},')
    out+=['};count=sizeof(data)/sizeof(data[0]);return data;}',f'static unsigned stock(unsigned vehicle,unsigned slot){{static const unsigned data[{len(roster)}][5]={{']
    for row in stock:out.append('{'+','.join(map(str,row))+'},')
    out+=['};return data[vehicle<VehicleCount?vehicle:0][slot<5?slot:0];}','static bool fits(unsigned node,unsigned vehicle){switch(node){']
    for n,vs in uses.items():out.append('case '+str(n)+':return '+'||'.join('vehicle=='+str(v) for v in sorted(vs))+';')
    out+=['default:return node<VehicleCount&&node==vehicle;}}','};','']
    write_changed(renderer/'ResearchData340.hpp','\n'.join(out))
    from research352 import prepare as prepare_research
    prepare_research(root)
    from chat350 import prepare as prepare_chat
    chat=prepare_chat(root)
    return {'research_nodes':len(nodes),'research_edges':sum(e['to']>=0 for e in edges),'missing_links':[e for e in edges if e['to']<0],'chat_lines':len(chat['rows'])}


def write_changed(path,data):
    if not path.exists() or path.read_text(encoding='utf-8')!=data:path.write_text(data,encoding='utf-8')

if __name__=='__main__':print(json.dumps(prepare(),ensure_ascii=False))
