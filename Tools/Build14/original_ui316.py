"""Use authored component geometry/states; do not assemble guessed tank parts."""
import math
import struct
import numpy as np
from PIL import Image
from swf_native316 import layout,body,tags,Bits
from swf_ui316 import bitmaps

IDENTITY=[1,0,0,1,0,0]

def loading_fill(raw):
    """Rasterize the original rectangular green gradient, then authored overlays."""
    for tag,data in tags(body(raw)[1]):
        if tag==2 and struct.unpack_from('<H',data)[0]==17:
            bits=Bits(data,2);bounds=bits.rect();p=bits.align()
            assert data[p:p+2]==bytes((1,16))
            bits=Bits(data,p+2);m=bits.matrix();p=bits.align();count=data[p]&15;p+=1
            stops=[(data[p+i*4],tuple(data[p+i*4+1:p+i*4+4])) for i in range(count)]
            assert bounds==[0,0,150,13] and len(stops)==3 and m[0]==m[3]==0
            image=Image.new('RGBA',(150,13))
            for y in range(13):
                ratio=max(0,min(255,((y+.5-m[5])*20/m[1]+16384)*255/32768))
                a,b=next(((a,b) for a,b in zip(stops,stops[1:]) if a[0]<=ratio<=b[0]),(stops[-2],stops[-1]))
                t=(ratio-a[0])/(b[0]-a[0]);color=tuple(round(x+(z-x)*t) for x,z in zip(a[1],b[1]))+(255,)
                for x in range(150):image.putpixel((x,y),color)
            images=bitmaps(raw);image.alpha_composite(images[6]);image.alpha_composite(images[9])
            return image
    raise ValueError('Original ProgressBar gradient#17 missing')
def mul(a,b):
    return [a[0]*b[0]+a[2]*b[1],a[1]*b[0]+a[3]*b[1],a[0]*b[2]+a[2]*b[3],a[1]*b[2]+a[3]*b[3],a[0]*b[4]+a[2]*b[5]+a[4],a[1]*b[4]+a[3]*b[5]+a[5]]
def frame(node,index=0):return node.get('keyframes',{}).get(str(index),node.get('frames',[[]])[min(index,len(node.get('frames',[[]]))-1)])

def collect(z):
    cache={};images={};assets={};sources={};patches={};commands=[];proof={}
    def load(name):
        if name not in cache:
            raw=z.read('gui/flash/'+name+'.swf');cache[name]=layout(raw);images[name]=bitmaps(raw)
        return cache[name]
    def leaves(file,ident,m=IDENTITY,index=0,seen=0,tint=None,skip=()):
        if seen>30:raise ValueError('Symbol recursion')
        tint=tint or {'mult':[1]*4,'add':[0]*4}
        r=load(file);n=r['symbols'].get(ident,{})
        if n.get('type')=='shape':
            refs=[i for i in n['bitmaps'] if i in images[file]]
            if refs:yield refs[-1],m,n['bounds'],tint
        elif n.get('type')=='sprite':
            for p in frame(n,index):
                if p.get('name') in ('disable_mc','focusIndicator','hit_mc')+tuple(skip):continue
                color=p.get('color',{});
                if color.get('mult',[1]*4)[3]==0 and color.get('add',[0]*4)[3]==0:continue
                if p.get('clipDepth'):continue
                child=p.get('color',{'mult':[1]*4,'add':[0]*4});combined={'mult':[a*b for a,b in zip(tint['mult'],child['mult'])],'add':[a+b*c for a,b,c in zip(tint['add'],tint['mult'],child['add'])]}
                yield from leaves(file,p['id'],mul(m,p.get('matrix',IDENTITY)),seen=seen+1,tint=combined,skip=skip)
    def add_bitmap(name,file,ident,trim=False):
        im=images[file][ident];box=im.getchannel('A').getbbox() if trim else (0,0,im.width,im.height)
        if box is None:box=(0,0,1,1)
        assets[name]=im.crop(box);sources[name]='gui/flash/'+file+'.swf::bitmap#'+str(ident);return box
    def skin(name,file,ident,grid=None,compact=False,control=None,index=0,skip=()):
        r=load(file);layers=list(leaves(file,ident,index=index,skip=skip))
        if not layers:raise ValueError('Missing original bitmap skin '+name)
        bounds=[]
        for image,m,b,color in layers:
            bounds.append((m[0]*b[0]+m[4],m[3]*b[1]+m[5],m[0]*b[2]+m[4],m[3]*b[3]+m[5]))
        x0=min(b[0] for b in bounds);y0=min(b[1] for b in bounds);x1=max(b[2] for b in bounds);y1=max(b[3] for b in bounds)
        im=Image.new('RGBA',(round(x1-x0),round(y1-y0)))
        for (image,m,b,color),box in zip(layers,bounds):
            raw=np.asarray(images[file][image]).astype(np.float64);raw=np.clip(raw*np.array(color['mult'])+np.array(color['add']),0,255).astype(np.uint8)
            piece=Image.fromarray(raw,'RGBA').resize((max(1,round(abs(box[2]-box[0]))),max(1,round(abs(box[3]-box[1])))),Image.Resampling.LANCZOS)
            if m[0]<0:piece=piece.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
            im.alpha_composite(piece,(round(min(box[0],box[2])-x0),round(min(box[1],box[3])-y0)))
        if control:
            cx,cy,cw,ch=control;im=im.crop((round(cx-x0),round(cy-y0),round(cx+cw-x0),round(cy+ch-y0)));x0,y0,x1,y1=cx,cy,cx+cw,cy+ch
        g=grid or r['grids'].get(ident);insets=[0,0,0,0]
        if g:insets=[round(g[0]-x0),round(g[1]-y0),round(x1-g[2]),round(y1-g[3])]
        if compact and g:
            l,t,rr,bb=insets;xs=[0,l,im.width-rr,im.width];ys=[0,t,im.height-bb,im.height];dx=[0,l,l+8,l+8+rr];dy=[0,t,t+8,t+8+bb];small=Image.new('RGBA',(dx[-1],dy[-1]))
            for row in range(3):
                for col in range(3):small.paste(im.crop((xs[col],ys[row],xs[col+1],ys[row+1])).resize((dx[col+1]-dx[col],dy[row+1]-dy[row]),Image.Resampling.LANCZOS),(dx[col],dy[row]))
            im=small
        assets[name]=im;sources[name]='gui/flash/'+file+'.swf::symbol#'+str(ident);patches[name]=insets;proof[name]={'symbol':ident,'file':file,'bounds':[x0,y0,x1,y1],'scale9grid':g,'compact_center':compact,'layers':[p[0] for p in layers]}

    tree=load('techtree/NodesLib')
    skip=('navContainer','vIconLoader','typeAndLevel','nameAndXp','hitArea','button','typeIcon','levelIcon','flag')
    for ident,prefix,box in [(209,'Tree',[0,0,128,36]),(169,'Module',[19,0,61,61])]:
        for state,label in [('Locked','locked_up'),('Research','next2unlock_up'),('Buy','next4buy_up'),('Owned','inventory_up')]:
            skin(prefix+state,'techtree/NodesLib',ident,control=box,index=tree['symbols'][ident]['labels'][label],skip=skip)
    for name,ident in [('ResearchRoot',45),('ModuleGun',139),('ModuleTurret',142),('ModuleEngine',145),('ModuleChassis',148),('ModuleRadio',151)]:add_bitmap(name,'techtree/NodesLib',ident)
    comp=load('ComponentsLib');e=comp['exports']
    skin('WindowSkin','ComponentsLib',e['Window_BG'],compact=True,index=9)
    skin('ResultsBack','ComponentsLib',e['Window_BGForm'],compact=True)
    for name,export in [('ButtonSkin','ButtonBlack'),('MenuButton','LobbyMenuButton')]:skin(name,'ComponentsLib',e[export])
    skin('CheckOff','ComponentsLib',e['CheckBox']);skin('CheckOn','ComponentsLib',e['CheckBox'],index=comp['symbols'][e['CheckBox']]['labels']['selected_up'])
    # The checkbox Scale9Grid includes its dynamic label. Only its fixed 20px
    # indicator is baked here; it must never inherit the label's stretch grid.
    patches['CheckOff']=patches['CheckOn']=[0,0,0,0]
    skin('RedButton','ComponentsLib',e['RedButton'],control=[0,0,154,46])
    skin('RedButtonOver','ComponentsLib',e['RedButton'],control=[0,0,154,46],index=comp['symbols'][e['RedButton']]['labels']['over'])
    # Exact original hover background, obtained from the button timeline.
    button=comp['symbols'][e['ButtonBlack']];skin('ButtonOver','ComponentsLib',e['ButtonBlack'],index=button['labels']['over'])
    add_bitmap('HealthBack','ComponentsLib',672);patches['HealthBack']=[8,6,8,8]
    load('battle');add_bitmap('HealthFill','battle',375);add_bitmap('HealthBad','battle',382)
    load('ProgressBar');add_bitmap('LoadingBack','ProgressBar',4);patches['LoadingBack']=[8,6,8,8]
    assets['LoadingFill']=loading_fill(z.read('gui/flash/ProgressBar.swf'));sources['LoadingFill']='gui/flash/ProgressBar.swf::gradient#17'
    header=load('header');skin('HeaderSkin','header',79,compact=True)
    load('logos');add_bitmap('HeaderLogo','logos',14)
    load('hangar');add_bitmap('Carousel','hangar',4);add_bitmap('CarouselSelected','hangar',6)
    shell=load('BattleShellCooldownButton');add_bitmap('ShellSlot','BattleShellCooldownButton',4);add_bitmap('ShellSelected','BattleShellCooldownButton',11)
    dp=load('DamagePanel');groups={'engine':1,'gun':2,'leftTrack':3,'rightTrack':3,'chassis':3}
    def visit(ident,m=IDENTITY,group=0,state=0,turret=False,depth=0):
        if depth>30:raise ValueError('DP recursion')
        n=dp['symbols'].get(ident,{})
        if n.get('type')=='shape':
            for bitmap in [i for i in n['bitmaps'] if i in images['DamagePanel']][-1:]:
                name='Dp'+str(bitmap);crop=add_bitmap(name,'DamagePanel',bitmap,True);im=images['DamagePanel'][bitmap];b=n['bounds'];sx=(b[2]-b[0])/im.width;sy=(b[3]-b[1])/im.height
                x=b[0]+crop[0]*sx;y=b[1]+crop[1]*sy;w=(crop[2]-crop[0])*sx;h=(crop[3]-crop[1])*sy
                xx=m[0]*x+m[4];yy=m[3]*y+m[5];ww=m[0]*w;hh=m[3]*h
                commands.append({'sprite':name,'rect':[min(xx,xx+ww),min(yy,yy+hh),abs(ww),abs(hh)],'group':group,'state':state,'flip':ww<0,'turret':turret})
        elif n.get('type')=='sprite':
            labels=n['labels'];target=labels.get('normal',0)
            if state:target=labels.get('destroyed' if state==2 else 'critical',labels.get('destroyed',target))
            for p in frame(n,target):
                name=p.get('name','');child_matrix=mul(m,p.get('matrix',IDENTITY))
                if name in ('fireIcon','lockChassisIcon','crewContainer','cruiseCtrl','repairMc','focusIndicator','hit_mc'):continue
                color=p.get('color',{})
                if color.get('mult',[1]*4)[3]==0 and color.get('add',[0]*4)[3]==0:continue
                if p.get('clipDepth'):continue
                if group==0 and name in groups:
                    for condition in range(3):visit(p['id'],child_matrix,groups[name],condition,turret or name=='turret',depth+1)
                else:visit(p['id'],child_matrix,group,state,turret or name=='turret',depth+1)
    visit(dp['exports']['DamagePanel'])
    # Crew container is centered at its authored (116,202); IS has four roles.
    for i,role in enumerate(('commander','gunner','driver','loader')):
        for state in range(3):visit(dp['exports']['tankmen_'+role],[.7,0,0,.7,116+(i-1.5)*25-11.55,202],4,state)
    proof['DamagePanel']={'root':dp['exports']['DamagePanel'],'authored_size':[232,230],'commands':commands,'crew_anchor':[116,202],'roles':['commander','gunner','driver','loader']}
    return assets,sources,patches,commands,proof
