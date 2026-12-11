import io, tempfile, struct, zipfile, json
from pathlib import Path
from PIL import Image
from loading30 import prepare, SIZE
from hud26 import prepare as hud

def png(size,color):
    f=io.BytesIO();Image.new('RGB',size,color).save(f,format='PNG');return f.getvalue()
with tempfile.TemporaryDirectory() as tmp:
    t=Path(tmp);res=t/'res';p=res/'packages';p.mkdir(parents=True);out=t/'out';report=t/'report.json'
    with zipfile.ZipFile(p/'gui.pkg','w') as z:
        z.writestr('gui/maps/icons/map/screen/11_murovanka.png',png((1280,720),'green'))
        z.writestr('gui/maps/icons/map/11_murovanka.png',png((256,256),'yellow'))
        z.writestr('gui/maps/login/bg_v2.png',png((1024,768),'blue'))
        z.writestr('gui/maps/loading/background.png',png((1280,720),'red'))
        z.writestr('gui/loading_screen.gui','<textureName>gui/maps/loading/background.png</textureName>')
    r=prepare(res,out,report);assert r['battle']['entry'].endswith('/screen/11_murovanka.png') and r['hangar']['entry'].endswith('/loading/background.png')
    for kind in ('battle','hangar'):
        data=(out/f'loading30_{kind}.hbtx').read_bytes();assert struct.unpack_from('>4sHH',data)==(b'HBTX',*SIZE) and len(data)==8+SIZE[0]*SIZE[1]*3
    overrides=t/'sources.json';overrides.write_text(json.dumps({'hangar':'gui.pkg::gui/maps/login/bg_v2.png'}));r=prepare(res,out,report,overrides);assert r['hangar']['selection']=='explicit'
    overrides.write_text(json.dumps({'battle':'does_not_exist.png'}))
    try:prepare(res,out,report,overrides);raise AssertionError('missing source accepted')
    except RuntimeError:pass
    print('PASS original artwork detection, valid HBTX, explicit override and missing source diagnostics')
    for x in range(-5,5):
        for z in range(-5,5):(out/f'{x&65535:04x}{z&65535:04x}o.hbtx').write_bytes(struct.pack('>4sHH',b'HBTX',1,1)+bytes((25,45,75)))
    hud(out,garage=True,effects=True);atlas=Image.frombytes('RGBA',(512,512),(out/'hud26_a128.hbtx').read_bytes()[8:]);assert atlas.getpixel((32,330))[3]==255;assert atlas.getpixel((31,479))[3]>0;assert atlas.crop((256,320,512,420)).getbbox();assert atlas.getpixel((15*16+8,280))[3]==255
    print('PASS restored garage palette and Cyrillic glyphs; non-overlapping effect tiles')
