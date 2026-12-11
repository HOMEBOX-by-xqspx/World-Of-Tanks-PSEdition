"""Build a small HUD atlas from the already baked local map. No external assets."""
import re, struct, os, math
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

def prepare(out,garage=False,effects=False):
    out=Path(out)
    tiles={}
    for p in out.glob('*.hbtx'):
        m=re.fullmatch(r'([0-9a-f]{4})([0-9a-f]{4})o\.hbtx',p.name)
        if not m: continue
        x,z=(int(v,16) for v in m.groups()); x=x-65536 if x>=32768 else x; z=z-65536 if z>=32768 else z
        raw=p.read_bytes(); magic,w,h=struct.unpack_from('>4sHH',raw)
        if magic!=b'HBTX' or len(raw)!=8+w*h*3: raise ValueError('Bad map tile '+p.name)
        tiles[x,z]=Image.frombytes('RGB',(w,h),raw[8:])
    if set(tiles)!={(x,z) for x in range(-5,5) for z in range(-5,5)}: raise ValueError('HUD expects original 10x10 Murovanka tiles')
    atlas=Image.new('RGBA',(512,512),(0,0,0,0))
    for (x,z),im in tiles.items():
        x0=(x+5)*256//10; x1=(x+6)*256//10; y0=(4-z)*256//10; y1=(5-z)*256//10
        atlas.paste(im.transpose(Image.Transpose.FLIP_TOP_BOTTOM).resize((x1-x0,y1-y0),Image.Resampling.LANCZOS),(x0,y0))
    d=ImageDraw.Draw(atlas)
    try: font=ImageFont.load_default(size=14)
    except TypeError: font=ImageFont.load_default()
    # 16x20 cells; white glyphs, transparent backgrounds.
    for i in range(95):
        x=256+(i%16)*16; y=(i//16)*20
        d.text((x+2,y+1),chr(i+32),font=font,fill=(240,245,240,255),stroke_width=0)
    # solid palette, sampled at each swatch center
    colors=[(19,25,23,255),(104,117,103,255),(132,208,109,255),(237,98,83,255),(237,205,109,255),(237,244,234,255),(54,68,57,255)]
    for i,c in enumerate(colors): d.rectangle((i*16,272,i*16+15,287),fill=c)
    if garage:
        # Original-style palette and Russian glyphs occupy unused atlas space.
        choices=[Path(os.environ.get('WINDIR','C:/Windows'))/'Fonts/arial.ttf',Path('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf')]
        fontpath=next((x for x in choices if x.is_file()),None)
        if fontpath is None:raise RuntimeError('Stage 27.3 requires Arial or DejaVu Sans installed on the build PC')
        font_ru=ImageFont.truetype(str(fontpath),14)
        for i,c in enumerate([chr(cp) for cp in range(0x410,0x450)]+['Ё','ё']):
            x=256+(i%16)*16;y=320+(i//16)*20
            d.text((x+1,y+1),c,font=font_ru,fill=(240,237,224,255))
        garage_colors=[(28,27,23,255),(48,45,36,255),(88,78,56,255),(159,32,22,255),(205,65,32,255),(211,178,106,255),(107,100,79,255),(56,60,42,255),(227,220,201,255)]
        for i,c in enumerate(garage_colors,7):d.rectangle((i*16,272,i*16+15,287),fill=c)
        # Vertical gradient for the battle button, stretched by the HUD.
        for y in range(64):
            t=y/63;d.line((16,320+y,79,320+y),fill=(int(205-86*t),int(65-43*t),int(31-16*t),255))
    # Three 64x64 alpha tiles share the existing HUD texture in battle profiles.
    if effects:
        for tile in range(3):
            for yy in range(64):
                for xx in range(64):
                    u=(xx-31.5)/31.5; v=(yy-31.5)/31.5
                    r=math.hypot(u,v)
                    noise=.87+.13*math.sin(u*13+v*9)*math.cos(v*17-u*5)
                    a=max(0,1-r)*noise
                    if tile==0: rgb=(70,68,65); alpha=int(175*a**.65)
                    elif tile==1: rgb=(255,int(65+150*a),int(10+65*a)); alpha=int(245*a**.55)
                    else: rgb=(255,int(100+155*a),int(20+190*a)); alpha=int(255*a**.5)
                    if xx in (0,63) or yy in (0,63): alpha=0
                    atlas.putpixel((tile*64+xx,448+yy),(*rgb,alpha))
    path=out/'hud26_a128.hbtx';path.write_bytes(struct.pack('>4sHH',b'HBA4',512,512)+atlas.tobytes())
    return {'atlas_bytes':512*512*4,'map_tiles':len(tiles),'map_size':256}
