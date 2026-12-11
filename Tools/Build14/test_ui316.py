import io
import math
import struct
import zipfile
import zlib
from PIL import Image,ImageDraw,ImageOps
from swf_ui316 import bitmaps
from ui316 import prepare
from original_ui316 import collect
from ui_font316 import glyph
from swf_native316 import fonts

def check(root,tmp):
    report=prepare(root,tmp/'ui');path=tmp/'ui/hud26_a128.hbtx';before=path.read_bytes();atlas=Image.frombytes('RGBA',(2048,1024),before[8:]);assert struct.unpack_from('>4sHH',before)==(b'HBA4',2048,1024)
    prepare(root,tmp/'ui');assert before==path.read_bytes()
    old=(root/'PS3Native/WoTLegacy/Build/RSX312/package_assets/USRDIR/Runtime/hud26_a128.hbtx').read_bytes();base=Image.frombytes('RGBA',(512,512),old[8:]);assert atlas.crop((0,272,256,288)).tobytes()==base.crop((0,272,256,288)).tobytes();assert atlas.crop((0,448,192,512)).tobytes()==base.crop((0,448,192,512)).tobytes()
    masks=Image.new('1',(2048,1024));draw=ImageDraw.Draw(masks);draw.rectangle((0,0,511,511),fill=1)
    def packed(name):
        x,y,w,h=report['sprites'][name]['rect'];return atlas.crop((x,y,x+w,y+h))
    with zipfile.ZipFile(root/'OriginProject/WorldOfTanks/Client_0.8.2/res/packages/gui.pkg') as z:
        assert len(report['map_previews'])==6
        for preview in report['map_previews']:
            expected=ImageOps.fit(Image.open(io.BytesIO(z.read(preview['source']))).convert('RGBA'),(256,160),method=Image.Resampling.LANCZOS)
            raw=(tmp/'ui'/preview['file']).read_bytes();assert raw[:8]==struct.pack('>4sHH',b'HBA4',256,160) and raw[8:]==expected.tobytes()
        originals,_,_,commands,_=collect(z);cache={};boxes=set()
        for name,rec in report['sprites'].items():
            source=rec['source'];x,y,w,h=rec['rect'];box=(x,y,x+w,y+h)
            if box not in boxes:assert not masks.crop(box).getbbox();draw.rectangle((x,y,x+w-1,y+h-1),fill=1);boxes.add(box)
            l,t,r,b=rec['slice'];assert min(l,t,r,b)>=0 and l+r<=w and t+b<=h
            if source.startswith('PS3Native/'):
                image=Image.open(root/source).convert('RGBA').resize((32,32),Image.Resampling.LANCZOS)
            elif name in originals:image=originals[name]
            elif source.endswith('::grey') and name.startswith('Vehicle'):
                image=Image.open(io.BytesIO(z.read(source[:-6]))).convert('RGBA');assert rec['effect']==7
            elif source.endswith('::faded'):
                image=Image.open(io.BytesIO(z.read(source[:-7]))).convert('RGBA');image.putalpha(image.getchannel('A').point(lambda a:round(a*.4)))
            elif 'DefineFont3#' in source:continue
            elif '::bitmap#' in source:
                swf,asset=source.split('::bitmap#')
                if swf not in cache:cache[swf]=bitmaps(z.read(swf))
                image=cache[swf][int(asset)]
            else:image=Image.open(io.BytesIO(z.read(source))).convert('RGBA')
            logical=rec.get('logical',[w,h,0,0]);ox,oy=logical[2:]
            if (w,h)!=image.size or ox or oy:image=image.crop((ox,oy,ox+w,oy+h))
            assert packed(name).tobytes()==image.tobytes(),name
        muted=packed('MutedGlyphs');bright=packed('BrightGlyphs')
        assert muted.getchannel('A').tobytes()==bright.getchannel('A').tobytes()
        assert all(pixel[:3]==(125,125,125) for pixel in muted.getdata())
        assert all(rec['source'].startswith('PS3Native/WoTLegacy/UI/PS3/') for name,rec in report['sprites'].items() if name.startswith('PS3'))
        comp=bitmaps(z.read('gui/flash/ComponentsLib.swf'))
        assert packed('WindowSkin').crop((0,0,56,33)).tobytes()==comp[67].crop((0,0,56,33)).tobytes()
        assert packed('ButtonSkin').crop((0,0,9,4)).tobytes()==comp[250].crop((0,0,9,4)).tobytes()
        f=fonts(z.read('gui/flash/gfxfontlib.swf'));im,advance=glyph(f[5],ord('A'));assert report['font']['body']=='HeliosC' and report['font']['title']=='HeliosCondC Bold';assert abs(advance-f[5]['glyphs'][65]['advance']*14/20480)<.0001
        i=ord('A')-32;assert atlas.crop((256+(i%16)*16,(i//16)*20,272+(i%16)*16,20+(i//16)*20)).tobytes()==im.tobytes()
        for i,cp in enumerate([0xab,0xbb,0xdf,0xe4,0xf6,0x2116,0xe9,0xfb],66):
            im,advance=glyph(f[5],cp)
            if not im.getchannel('A').getbbox():im,advance=glyph(f[3],cp)
            assert im.getchannel('A').getbbox()
            x=256+(i%16)*16;y=320+(i//16)*20
            assert atlas.crop((x,y,x+16,y+20)).tobytes()==im.tobytes()
            assert report['font']['body_ru'][i]==advance
        assert all(c['rect'][0]>=0 and c['rect'][1]>=0 and c['rect'][1]+c['rect'][3]<=230 for c in commands)
    with zipfile.ZipFile(root/'OriginProject/WorldOfTanks/Client_0.8.2/res/packages/11_murovanka.pkg') as z:
        image=Image.open(io.BytesIO(z.read('spaces/11_murovanka/mmap.dds'))).convert('RGBA').resize((256,256),Image.Resampling.LANCZOS);assert image.tobytes()==atlas.crop((0,0,256,256)).tobytes()
    body=struct.pack('<HBHH',7,5,1,1)+zlib.compress(bytes((128,64,32,16)));tag=struct.pack('<H',36*64+63)+struct.pack('<I',len(body))+body;payload=bytes((8,0))+bytes(4)+tag+bytes(2);swf=b'FWS'+bytes((8,))+struct.pack('<I',8+len(payload))+payload;assert bitmaps(swf)[7].getpixel((0,0))==(128,64,32,128)
    for kind in ('battle','results','settings','garage','pause','loading','ammo_empty','vehicle_menu','garage_ms1','garage_t62a','battle_su18','frontend_garage','frontend_fleet','frontend_shop','frontend_warehouse','frontend_research','research_modules','battle_setup','exit_confirm','loading_10v10','teams_chat','frontend_settings','teams_chat_stress','arcade_research_owned','arcade_research_locked','germany_tree','germany_modules','germany_garage','usa_tree','usa_modules','usa_garage','france_tree','france_modules','uk_tree','uk_modules','china_catalogue','china_modules','china_gold_garage'):
        data=(tmp/f'preview_{kind}.bin').read_bytes();n=struct.unpack_from('<I',data)[0];vertices=list(struct.iter_unpack('<5f',data[4:]));assert len(vertices)==n*4;screen=Image.new('RGBA',(1280,720),(55,63,57,255))
        for i in range(n):
            points=vertices[i*4:i*4+4];a,b,c,d=[((v[0]+1)*640,(1-v[1])*360,v[3]*2048,v[4]*1024) for v in points];x=math.floor(min(v[0] for v in (a,b,c,d)));y=math.floor(min(v[1] for v in (a,b,c,d)));w=math.ceil(max(v[0] for v in (a,b,c,d)))-x;h=math.ceil(max(v[1] for v in (a,b,c,d)))-y
            if w<1 or h<1:continue
            det=(b[0]-a[0])*(d[1]-a[1])-(d[0]-a[0])*(b[1]-a[1])
            if abs(det)<1e-6:continue
            if abs(c[2]-a[2])<.01 and abs(c[3]-a[3])<.01:piece=Image.new('RGBA',(w,h),atlas.getpixel((int(a[2]),int(a[3]))))
            else:
                dsx=(d[1]-a[1])/det;dsy=-(d[0]-a[0])/det;dtx=-(b[1]-a[1])/det;dty=(b[0]-a[0])/det
                ux=(b[2]-a[2])*dsx+(d[2]-a[2])*dtx;uy=(b[2]-a[2])*dsy+(d[2]-a[2])*dty;vx=(b[3]-a[3])*dsx+(d[3]-a[3])*dtx;vy=(b[3]-a[3])*dsy+(d[3]-a[3])*dty
                transform=(ux,uy,a[2]+ux*(x-a[0])+uy*(y-a[1]),vx,vy,a[3]+vx*(x-a[0])+vy*(y-a[1]));piece=atlas.transform((w,h),Image.Transform.AFFINE,transform,Image.Resampling.BILINEAR)
            mask=Image.new('L',(w,h));ImageDraw.Draw(mask).polygon([(p[0]-x,p[1]-y) for p in (a,b,c,d)],fill=255);from PIL import ImageChops;piece.putalpha(ImageChops.multiply(piece.getchannel('A'),mask))
            tint=points[0][2]
            if 3.5<tint<5.5:
                red,green,blue,alpha=piece.split();color=(.42,1,.38) if tint<4.5 else (1,.39,.36)
                piece=Image.merge('RGBA',(red.point(lambda v:round(v*color[0])),green.point(lambda v:round(v*color[1])),blue.point(lambda v:round(v*color[2])),alpha))
            if 5.5<tint<6.5:piece=Image.new("RGBA",(w,h),(0,0,0,38))
            if 6.5<tint<7.5:
                alpha=piece.getchannel('A').point(lambda v:round(v*.55));piece=Image.new('RGBA',(w,h),(120,120,120,0));piece.putalpha(alpha)
            screen.alpha_composite(piece,(x,y))
        screen.convert('RGB').save(root/f'Reports/ui316_preview_{kind}.png')
    with (root/'Reports/stage316_host_tests.log').open('a',encoding='utf-8') as log:log.write('PASS original UI symbols/Scale9Grid corners, authored DamagePanel states, embedded Helios fonts/advances, DDS minimap, PNG ammo, packing, alpha and all-scene CPU previews\n')
