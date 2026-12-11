"""Export the authored 0.8.2 USSR tech tree, including connector pins."""
import base64,json,zipfile
from vehicles320 import xml

def nation_layout(root,nation):
    roster=json.loads((root/'Reports/vehicles320_conversion.json').read_text(encoding='utf-8'))['vehicles']
    ids={v['id']:v['index'] for v in roster if v.get('nation','ussr')==nation}
    if nation=='china':
        # 0.8.2 has premium Chinese entries only, no authored Chinese tech tree.
        records=[v for v in roster if v.get('nation')==nation]
        nodes=[{'id':v['index'],'tag':v['id'],'row':i+1,'column':2,'x':200.,'y':100.+i*94.} for i,v in enumerate(records)]
        return {'source':'native premium catalogue; no china-tree.xml in 0.8.2','nodes':nodes,'links':[],'segments':[],'hidden_roster':[],'authored_tree':False}
    with zipfile.ZipFile(root/'OriginProject/WorldOfTanks/Client_0.8.2/res/packages/gui.pkg') as z:
        tree=xml(z.read('gui/flash/techtree/'+nation+'-tree.xml'))
        shared=xml(z.read('gui/flash/techtree/tree-shared.xml'))
    def value(e):return base64.b64encode(bytes.fromhex(e.text)).decode('ascii') if e.get('packed_type')=='5' else e.text.strip()
    def point(e):return list(map(float,e.text.split()))
    grid=shared.find('grids/grid'); nodes=[];positions={};segments=[];links=[]
    for e in tree.find('nodes'):
        row=int(e.findtext('row'));col=int(e.findtext('column'))
        if col==1:
            x,y=point(grid.find('root/start'));y+=(row-1)*float(grid.findtext('root/step'))
        else:
            x=float(grid.findtext('horizontal/start'))+(col-2)*float(grid.findtext('horizontal/step'))
            y=float(grid.findtext('vertical/start'))+(row-1)*float(grid.findtext('vertical/step'))
        positions[e.tag]=(x,y);nodes.append({'id':ids[e.tag],'tag':e.tag,'row':row,'column':col,'x':x,'y':y})
    for e in tree.find('nodes'):
        for target in e.findall('lines/*'):
            kind=value(target.find('line')) if target.find('line') is not None else shared.findtext('default-line/line')
            template=shared.find('lines/'+kind)
            op=target.findtext('outPin',template.findtext('default/outPin',shared.findtext('default-line/outPin')))
            ip=target.findtext('inPin',template.findtext('default/inPin',shared.findtext('default-line/inPin')))
            sx,sy=positions[e.tag];tx,ty=positions[target.tag]
            a=point(template.find('outPin/'+op));b=point(template.find('inPin/'+ip))
            points=[[sx+a[0],sy+a[1]]]
            points += [[sx+p[0],sy+p[1]] for p in map(point,template.findall('viaPin/'+op+'/'+ip+'/pin'))]
            points.append([tx+b[0],ty+b[1]])
            # The original MS-1 root renderer is wider/taller than a regular node.
            if int(e.findtext('column'))==1:points=[[sx+176,sy+59],[sx+182,sy+59],[sx+182,ty+b[1]],points[-1]]
            links.append({'from':ids[e.tag],'to':ids[target.tag],'line':kind,'points':points})
            segments += [[ids[e.tag],ids[target.tag],*a,*b] for a,b in zip(points,points[1:])]
    return {'source':'gui.pkg::gui/flash/techtree/'+nation+'-tree.xml','nodes':nodes,'links':links,'segments':segments,'hidden_roster':[v['id'] for v in roster if v.get('nation','ussr')==nation and v['id'] not in positions]}

def prepare(root):
    layouts={n:nation_layout(root,n) for n in ('ussr','germany','usa','france','uk','china')}
    out=['#pragma once','// Authored techtree XML from gui.pkg, native root port adaptation.','struct ResearchLayout352 {','struct Node {unsigned id,row,col;float x,y;};','struct Segment {unsigned from,to;float x,y,tx,ty;};']
    for nation,r in layouts.items():
        suffix=nation.title()
        out += ['static const Node* nodes'+suffix+'(unsigned& count){static const Node a[]={']
        out += ['{%d,%d,%d,%sf,%sf},'%(n['id'],n['row'],n['column'],float(n['x']),float(n['y'])) for n in r['nodes']]
        out += ['};count=sizeof(a)/sizeof(a[0]);return a;}']
        if not r['segments']:
            out += ['static const Segment* segments'+suffix+'(unsigned& count){count=0;return nullptr;}'];continue
        out += ['static const Segment* segments'+suffix+'(unsigned& count){static const Segment a[]={']
        out += ['{%d,%d,%sf,%sf,%sf,%sf},'%(s[0],s[1],*map(float,s[2:])) for s in r['segments']]
        out += ['};count=sizeof(a)/sizeof(a[0]);return a;}']
    out += ['static const Node* nodes(unsigned& count,unsigned nation=1){return nation==6?nodesChina(count):nation==5?nodesUk(count):nation==4?nodesFrance(count):nation==3?nodesUsa(count):nation==2?nodesGermany(count):nodesUssr(count);}', 'static const Segment* segments(unsigned& count,unsigned nation=1){return nation==6?segmentsChina(count):nation==5?segmentsUk(count):nation==4?segmentsFrance(count):nation==3?segmentsUsa(count):nation==2?segmentsGermany(count):segmentsUssr(count);}','};','']
    dest=root/'PS3Native/WoTLegacy/Renderer/ResearchLayout352.hpp';data='\n'.join(out)
    if not dest.exists() or dest.read_text()!=data:dest.write_text(data)
    for r in layouts.values():r.pop('segments')
    report=dict(layouts['ussr'],nations=layouts)
    (root/'Reports/research352_layout.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    return report
