"""Render complete runtime UI compositions for user annotations, not loose assets."""
import argparse, csv, hashlib, html, json, math, re, struct
from pathlib import Path
from urllib.parse import quote
from PIL import Image, ImageDraw, ImageChops

ROOT=Path(__file__).resolve().parents[2]
ASSETS=ROOT/'PS3Native/WoTLegacy/Build/RSX316/package_assets/USRDIR'
MAPS=['11_murovanka','05_prohorovka','02_malinovka','04_himmelsdorf','34_redshire','23_westfeld']

def image(path):
    raw=path.read_bytes();magic,w,h=struct.unpack_from('>4sHH',raw)
    mode={b'HBA4':'RGBA',b'HBTX':'RGB'}[magic]
    assert len(raw)==8+w*h*len(mode)
    return Image.frombytes(mode,(w,h),raw[8:]).convert('RGBA')

def compose(data,atlas,background=None):
    count=struct.unpack_from('<I',data)[0];vertices=list(struct.iter_unpack('<5f',data[4:]));assert len(vertices)==count*4
    screen=Image.new('RGBA',(1280,720),(47,52,55,255))
    for i in range(count):
        if i==0 and background is not None:
            screen.alpha_composite(background.resize((1280,720),Image.Resampling.BILINEAR));continue
        points=vertices[i*4:i*4+4]
        a,b,c,d=[((v[0]+1)*640,(1-v[1])*360,v[3]*2048,v[4]*1024) for v in points]
        x=math.floor(min(v[0] for v in (a,b,c,d)));y=math.floor(min(v[1] for v in (a,b,c,d)))
        w=math.ceil(max(v[0] for v in (a,b,c,d)))-x;h=math.ceil(max(v[1] for v in (a,b,c,d)))-y
        if w<1 or h<1:continue
        assert w<4096 and h<4096
        det=(b[0]-a[0])*(d[1]-a[1])-(d[0]-a[0])*(b[1]-a[1])
        if abs(det)<1e-6:continue
        if abs(c[2]-a[2])<.01 and abs(c[3]-a[3])<.01:
            piece=Image.new('RGBA',(w,h),atlas.getpixel((int(a[2]),int(a[3]))))
        else:
            dsx=(d[1]-a[1])/det;dsy=-(d[0]-a[0])/det;dtx=-(b[1]-a[1])/det;dty=(b[0]-a[0])/det
            ux=(b[2]-a[2])*dsx+(d[2]-a[2])*dtx;uy=(b[2]-a[2])*dsy+(d[2]-a[2])*dty
            vx=(b[3]-a[3])*dsx+(d[3]-a[3])*dtx;vy=(b[3]-a[3])*dsy+(d[3]-a[3])*dty
            matrix=(ux,uy,a[2]+ux*(x-a[0])+uy*(y-a[1]),vx,vy,a[3]+vx*(x-a[0])+vy*(y-a[1]))
            # Pillow premultiplies the entire RGBA source before resampling.
            # Crop to the sampled tile (with a bilinear margin) first.
            sl=max(0,math.floor(min(p[2] for p in (a,b,c,d)))-2);st=max(0,math.floor(min(p[3] for p in (a,b,c,d)))-2)
            sr=min(atlas.width,math.ceil(max(p[2] for p in (a,b,c,d)))+2);sb=min(atlas.height,math.ceil(max(p[3] for p in (a,b,c,d)))+2)
            local=atlas.crop((sl,st,sr,sb));matrix=(matrix[0],matrix[1],matrix[2]-sl,matrix[3],matrix[4],matrix[5]-st)
            piece=local.transform((w,h),Image.Transform.AFFINE,matrix,Image.Resampling.BILINEAR)
        mask=Image.new('L',(w,h));ImageDraw.Draw(mask).polygon([(p[0]-x,p[1]-y) for p in (a,b,c,d)],fill=255)
        piece.putalpha(ImageChops.multiply(piece.getchannel('A'),mask));tint=points[0][2]
        if 3.5<tint<5.5:
            r,g,b,alpha=piece.split();color=(.42,1,.38) if tint<4.5 else (1,.39,.36)
            piece=Image.merge('RGBA',(r.point(lambda v:round(v*color[0])),g.point(lambda v:round(v*color[1])),b.point(lambda v:round(v*color[2])),alpha))
        if 5.5<tint<6.5:piece=Image.new('RGBA',(w,h),(0,0,0,38))
        if 6.5<tint<7.5:
            alpha=piece.getchannel('A').point(lambda v:round(v*.55));piece=Image.new('RGBA',(w,h),(120,120,120,0));piece.putalpha(alpha)
        screen.alpha_composite(piece,(x,y))
    return screen.convert('RGB')

def run(out):
    out=Path(out);out.mkdir(parents=True,exist_ok=True);quads=ROOT/'Temp/ui_review356/quads'
    atlas=image(ASSETS/'Texture/hud26_a128.hbtx');records=[];last_map=None
    with (quads/'screens.tsv').open(encoding='utf-8') as f:rows=list(csv.reader(f,delimiter='\t'))
    for i,(file,category,title,kind,map_id) in enumerate(rows,1):
        map_id=int(map_id);background=None
        if kind=='map_setup':
            atlas.paste(image(ASSETS/'Texture'/f'map357_{map_id}_a001.hbtx'),(0,0));last_map=None
        if kind=='battle' and last_map!=map_id:
            minimap=ASSETS/'Texture'/('' if map_id==0 else MAPS[map_id])/'minimap356_a001.hbtx'
            atlas.paste(image(minimap),(0,0));last_map=map_id
        if kind in ['loading','loading_hangar']:
            background=image(ASSETS/'Texture'/('' if kind=='loading_hangar' or map_id==0 else MAPS[map_id])/('loading30_hangar.hbtx' if kind=='loading_hangar' else 'loading30_battle.hbtx'))
        name=f'{i:03d}_'+re.sub(r'[<>:"/\\|?*\x00-\x1f]','_',title)+'.png'
        path=out/category/name;path.parent.mkdir(exist_ok=True)
        compose((quads/file).read_bytes(),atlas,background).save(path)
        records.append({'number':i,'title':title,'category':category,'file':path.relative_to(out).as_posix(),'composition_sha256':hashlib.sha256((quads/file).read_bytes()).hexdigest(),'background':'original loading artwork' if background else 'neutral background; no 3D world','size':[1280,720]})
        if i%10==0:print(f'UI review {i}/{len(rows)}',flush=True)
    (out/'00_Описание.txt').write_text('Полные экраны UI текущего RSX316 / Maps356.\n\nОткройте 00_Галерея.html или PNG в папках. Все изображения 1280×720.\nОтдельных иконок/кнопок нет: каждый PNG показывает собранный интерфейс.\nКоординаты, оригинальные спрайты, шрифты, цвета и состояния взяты из текущего кода игры.\nЗагрузочные экраны показаны с оригинальными фонами каждой карты.\nОстальные экраны — CPU-предпросмотр UI на нейтральном фоне, без 3D-сцены; это не захват с PS3.\nЧисла, сообщения, повреждения и результаты боя — демонстрационные данные.\n\nДля правок можно рисовать на копии PNG и указать номер файла.\nЭкспорт изображений не записывает игровые сохранения и не меняет папку test.\n',encoding='utf-8')
    groups=[]
    for category in dict.fromkeys(r['category'] for r in records):
        cards=[]
        for r in records:
            if r['category']!=category:continue
            link=quote(r['file']);label=html.escape(f"{r['number']:03d} — {r['title']}")
            cards.append(f'<a class="card" href="{link}" target="_blank"><img loading="lazy" src="{link}" alt="{label}"><span>{label}</span></a>')
        groups.append(f'<section><h2>{html.escape(category[3:].replace("_"," "))}</h2><div class="grid">'+''.join(cards)+'</div></section>')
    page='''<!doctype html><html lang="ru"><meta charset="utf-8"><title>RSX316 — полные экраны UI</title><style>body{margin:28px;background:#202326;color:#eee;font:16px system-ui,sans-serif}h1{font-size:26px}p{max-width:1100px;line-height:1.5;color:#bcc4cb}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(360px,1fr));gap:18px}.card{display:block;color:#eee;text-decoration:none;background:#30363b;border:1px solid #49515a;border-radius:7px;overflow:hidden}.card img{display:block;width:100%;aspect-ratio:16/9}.card span{display:block;padding:12px}section{margin-top:35px}.card:hover{border-color:#ebc378}</style><h1>RSX316 — собранные экраны интерфейса</h1><p>Нажмите на экран, чтобы открыть PNG 1280×720 и отметить правки. Это интерфейс из текущего кода игры: загрузка с оригинальным фоном; остальные экраны показаны без 3D-сцены на нейтральном фоне. Данные боя демонстрационные.</p>'''+''.join(groups)+'</html>'
    (out/'00_Галерея.html').write_text(page,encoding='utf-8')
    (out/'00_Список_экранов.json').write_text(json.dumps(records,ensure_ascii=False,indent=2),encoding='utf-8')
    assert len(records)==len(list(out.glob('*/*.png')))
    print(f'PASS {len(records)} complete UI screens, 1280x720: {out}',flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--out',type=Path,default=ROOT/'UI_Review_RSX316');run(p.parse_args().out)
