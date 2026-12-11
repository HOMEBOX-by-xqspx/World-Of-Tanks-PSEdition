"""Pack selected original GUI/SWF bitmaps alongside the unchanged 512 HUD cells."""
import hashlib
import io
import json
import struct
import zipfile
from pathlib import Path
from PIL import Image, ImageOps
from swf_ui316 import bitmaps

# Original symbols and their Scale9Grid/state metadata are resolved by the loader.
SWF={'SettingsDialog':{'SliderRail':203,'SliderFill':206,'SliderThumb':214},'DamagePanel':{'CrewAlert':341}}
PNG={name:'gui/maps/icons/ammopanel/ammo/'+kind+'.png' for name,kind in [('AP','ARMOR_PIERCING'),('APCR','ARMOR_PIERCING_CR'),('HE','HIGH_EXPLOSIVE'),('NoAP','NO_ARMOR_PIERCING'),('NoAPCR','NO_ARMOR_PIERCING_CR'),('NoHE','NO_HIGH_EXPLOSIVE')]}
PNG['HEAT']='gui/maps/icons/ammopanel/ammo/HOLLOW_CHARGE.png'
PNG['NoHEAT']='gui/maps/icons/ammopanel/ammo/NO_HOLLOW_CHARGE.png'
PNG['TankCard']='gui/maps/icons/vehicle/ussr-IS.png'
PNG['TankContour']='gui/maps/icons/vehicle/contour/ussr-IS.png'
PNG.update({'Credits':'gui/maps/icons/library/CreditsIcon.png','Experience':'gui/maps/icons/library/XpIcon.png','FreeExperience':'gui/maps/icons/library/FreeXpIcon.png','Gold':'gui/maps/icons/library/GoldIcon-1.png'})
for nation in ('all','ussr','germany','usa','france','uk','china'):PNG['Nation'+nation.title()]='gui/maps/icons/filters/nations/'+nation+'.png'

def prepare(root,out):
    root,out=Path(root),Path(out);source=root/'PS3Native/WoTLegacy/Build/RSX312/package_assets/USRDIR/Runtime/hud26_a128.hbtx'
    # Always start with the immutable 512 atlas, never re-scale an existing 1024 one.
    raw=source.read_bytes()
    if len(raw)!=8+512*512*4 or struct.unpack_from('>4sHH',raw)!=(b'HBA4',512,512):raise ValueError('Missing RSX312 HUD base')
    atlas=Image.new('RGBA',(2048,1024));atlas.paste(Image.frombytes('RGBA',(512,512),raw[8:]),(0,0));assets={};sources={}
    with zipfile.ZipFile(root/'OriginProject/WorldOfTanks/Client_0.8.2/res/packages/11_murovanka.pkg') as z:
        minimap=Image.open(io.BytesIO(z.read('spaces/11_murovanka/mmap.dds'))).convert('RGBA').resize((256,256),Image.Resampling.LANCZOS)
        atlas.paste(minimap,(0,0))
    with zipfile.ZipFile(root/'OriginProject/WorldOfTanks/Client_0.8.2/res/packages/gui.pkg') as z:
        entries={n.lower():n for n in z.namelist()};map_previews=[]
        for index,key in enumerate(['11_murovanka','05_prohorovka','02_malinovka','04_himmelsdorf','34_redshire','23_westfeld']):
            source=entries['gui/maps/icons/map/screen/'+key+'.png'];preview=ImageOps.fit(Image.open(io.BytesIO(z.read(source))).convert('RGBA'),(256,160),method=Image.Resampling.LANCZOS)
            out.mkdir(parents=True,exist_ok=True);name=f'map357_{index}_a001.hbtx';raw=struct.pack('>4sHH',b'HBA4',256,160)+preview.tobytes();(out/name).write_bytes(raw)
            map_previews.append({'file':name,'source':source,'size':[256,160],'sha256':hashlib.sha256(raw).hexdigest()})
        from original_ui316 import collect
        from ui_font316 import prepare as prepare_fonts
        originals,original_sources,patches,damage,proof=collect(z);assets.update(originals);sources.update(original_sources)
        title,bright,font=prepare_fonts(z.read('gui/flash/gfxfontlib.swf'),atlas);assets['TitleGlyphs']=title;assets['BrightGlyphs']=bright;sources['TitleGlyphs']=sources['BrightGlyphs']=font['source']
        for swf,mapping in SWF.items():
            path='gui/flash/'+swf+'.swf';images=bitmaps(z.read(path))
            for name,char_id in mapping.items():assets[name]=images[char_id];sources[name]=path+f'::bitmap#{char_id}'
        for name,path in PNG.items():assets[name]=Image.open(io.BytesIO(z.read(path))).convert('RGBA');sources[name]=path
        roster=json.loads((root/'Reports/vehicles320_conversion.json').read_text(encoding='utf-8'))['vehicles']
        archive_names={n.lower():n for n in z.namelist()}
        def original_vehicle_icon(v,kind):
            wanted=('gui/maps/icons/vehicle/'+kind+v.get('nation','ussr')+'-'+v['id']+'.png').lower()
            if wanted in archive_names:return archive_names[wanted]
            if v.get('nation')=='china' and v['id']=='Ch01_Type59_Gold':return archive_names[wanted.replace('ch01_type59_gold','ch01_type59')]
            if v.get('nation')=='usa' and v['id']=='T23':return 'gui/maps/icons/vehicle/contour/unknown.png'
            raise ValueError('Missing original vehicle icon '+wanted)
        for v in roster:
            for kind,prefix in [('small/','ResearchSmall'),('','ResearchLarge')]:
                if not kind and v['id'] not in ('MS-1','Ltraktor','T1_Cunningham','RenaultFT','GB01_Medium_Mark_I'):continue
                path=original_vehicle_icon(v,kind)
                assets[prefix+'%02d'%v['index']]=Image.open(io.BytesIO(z.read(path))).convert('RGBA');sources[prefix+'%02d'%v['index']]=path
            name='Vehicle%02d'%v['index'];path=original_vehicle_icon(v,'contour/')
            im=Image.open(io.BytesIO(z.read(path))).convert('RGBA');assets[name]=im;sources[name]=path
            assets[name+'Dead']=im.copy();sources[name+'Dead']=path+'::grey'

    faded=assets['TankContour'].copy();faded.putalpha(faded.getchannel('A').point(lambda a:round(a*.4)))
    assets['TankContourDead']=faded;sources['TankContourDead']=sources['TankContour']+'::faded'
    # Same embedded Helios outlines for eliminated roster rows, with a grey tint.
    muted=assets['BrightGlyphs'].copy()
    grey=Image.new('RGBA',muted.size,(125,125,125,255));grey.putalpha(muted.getchannel('A'))
    assets['MutedGlyphs']=grey;sources['MutedGlyphs']=sources['BrightGlyphs']+'::grey'
    # Only used artwork from the user's replacement pack; no legacy TGA overlay.
    controller={
        'PS3Cross':'Main Buttons/Button - PS Cross 1.png',
        'PS3Square':'Main Buttons/Button - PS Square 1.png',
        'PS3Triangle':'Main Buttons/Button - PS Triangle 1.png',
        'PS3Dpad':'Directional Arrows/Button - PS Directional Arrows.png',
        'PS3DpadLeft':'Directional Arrows/Button - PS Directional Arrows Left.png',
        'PS3DpadUp':'Directional Arrows/Button - PS Directional Arrows Up.png',
        'PS3DpadRight':'Directional Arrows/Button - PS Directional Arrows Right.png',
        'PS3LeftStick':'Analogue L Inputs/Button - PS Analogue L.png',
        'PS3RightStick':'Analogue R Inputs/Button - PS Analogue R.png',
        'PS3L1':'R and L Inputs/Button - PS L1.png',
        'PS3R1':'R and L Inputs/Button - PS R1.png',
        'PS3L2':'R and L Inputs/Button - PS L2.png',
        'PS3R2':'R and L Inputs/Button - PS R2.png',
    }
    for name,relative in controller.items():
        path=root/'PS3Native/WoTLegacy/UI/PS3'/relative
        assets[name]=Image.open(path).convert('RGBA').resize((32,32),Image.Resampling.LANCZOS)
        sources[name]=path.relative_to(root).as_posix()
    from PIL import ImageDraw
    painter=ImageDraw.Draw(atlas)
    for i,color in enumerate([(96,238,65,255),(255,70,48,255),(255,215,80,255)],16):painter.rectangle((i*16,272,i*16+15,287),fill=color)
    free=[(512,0,1536,512),(0,512,2048,512)];placed={};unique={};logical={}
    for name,im in sorted(assets.items(),key=lambda kv:(-kv[1].width*kv[1].height,-max(kv[1].size))):
        original_size=im.size;box=im.getchannel('A').getbbox() if name.startswith(('Vehicle','ResearchSmall','ResearchLarge')) else None
        if not box:box=(0,0,im.width,im.height)
        logical[name]=(*original_size,box[0],box[1]);im=im.crop(box)
        key=(im.size,hashlib.sha256(im.tobytes()).digest())
        if key in unique:placed[name]=unique[key];continue
        w,h=im.width+4,im.height+4;choices=[(min(fw-w,fh-h),max(fw-w,fh-h),i) for i,(_,_,fw,fh) in enumerate(free) if w<=fw and h<=fh]
        if not choices:raise ValueError('Original GUI atlas full: '+name)
        _,_,i=min(choices);x,y,_,_=free[i];atlas.paste(im,(x+2,y+2));placed[name]=(x+2,y+2,im.width,im.height);unique[key]=placed[name]
        split=[]
        for fx,fy,fw,fh in free:
            if x>=fx+fw or x+w<=fx or y>=fy+fh or y+h<=fy:split.append((fx,fy,fw,fh));continue
            if x>fx:split.append((fx,fy,x-fx,fh))
            if x+w<fx+fw:split.append((x+w,fy,fx+fw-x-w,fh))
            if y>fy:split.append((fx,fy,fw,y-fy))
            if y+h<fy+fh:split.append((fx,y+h,fw,fy+fh-y-h))
        free=[r for j,r in enumerate(split) if not any(k!=j and q[0]<=r[0] and q[1]<=r[1] and q[0]+q[2]>=r[0]+r[2] and q[1]+q[3]>=r[1]+r[3] and (k<j or q!=r) for k,q in enumerate(split))]
    out.mkdir(parents=True,exist_ok=True);dest=out/'hud26_a128.hbtx';dest.write_bytes(struct.pack('>4sHH',b'HBA4',2048,1024)+atlas.tobytes())
    names=sorted(placed);header=['#pragma once','// Generated by ui316.py from original client bitmaps.','struct UiAtlas316 {',' enum Id {'+','.join(names)+',Count};',' struct Cell {float x,y,w,h,l,t,r,b,ox,oy,pw,ph,effect;};',' static Cell cell(Id id){static constexpr Cell c[]={']
    header += ['  {'+','.join(str(v) for v in (*placed[name][:2],*logical[name][:2],*patches.get(name,[0,0,0,0]),*logical[name][2:],*placed[name][2:],7 if name.startswith('Vehicle') and name.endswith('Dead') else 0))+'}, // '+name for name in names]
    header += [' };return c[id];}','};','']
    path=root/'PS3Native/WoTLegacy/Renderer/UiAtlas316.hpp';data='\n'.join(header)
    if not path.exists() or path.read_text()!=data:path.write_text(data)
    research_header=['#pragma once','#include \"UiAtlas316.hpp\"','struct ResearchIcons352 {static UiAtlas316::Id get(unsigned i,bool large=false){static const UiAtlas316::Id small[]={'+','.join('UiAtlas316::ResearchSmall%02d'%v['index'] for v in roster)+'};static const UiAtlas316::Id big[]={'+','.join('UiAtlas316::ResearchLarge%02d'%v['index'] if v['id'] in ('MS-1','Ltraktor','T1_Cunningham','RenaultFT','GB01_Medium_Mark_I') else 'UiAtlas316::ResearchSmall%02d'%v['index'] for v in roster)+'};return large?big[i<253?i:0]:small[i<253?i:0];}};']
    (root/'PS3Native/WoTLegacy/Renderer/ResearchIcons352.hpp').write_text('\n'.join(research_header))
    icon_header=['#pragma once','#include "VehicleCatalog320.hpp"','#include "UiAtlas316.hpp"','#include <cstring>','struct VehicleIcons320 {static UiAtlas316::Id get(const VehicleSpec320* v,bool dead=false){unsigned i=0;if(v)for(;i<VehicleCatalog320::Count;++i)if(!std::strcmp(v->id,VehicleCatalog320::get(i).id))break;if(i>=VehicleCatalog320::Count)i=0;static const UiAtlas316::Id live[]={'+','.join('UiAtlas316::Vehicle%02d'%v['index'] for v in roster)+'};static const UiAtlas316::Id grey[]={'+','.join('UiAtlas316::Vehicle%02dDead'%v['index'] for v in roster)+'};return dead?grey[i]:live[i];}};','']
    (root/'PS3Native/WoTLegacy/Renderer/VehicleIcons320.hpp').write_text('\n'.join(icon_header))
    font_header=['#pragma once','struct UiFont316 {',' static int index(unsigned cp){if(cp>=32&&cp<=126)return int(cp-32);if(cp>=0x410&&cp<=0x44f)return 95+int(cp-0x410);if(cp==0x401)return 159;if(cp==0x451)return 160;switch(cp){case 0xab:return 161;case 0xbb:return 162;case 0xdf:return 163;case 0xe4:return 164;case 0xf6:return 165;case 0x2116:return 166;case 0xe9:return 167;case 0xfb:return 168;}return 0;}',' static float advance(unsigned cp,bool title=false){static constexpr float body[]={'+','.join(f'{v:.4f}f' for v in font['body_ascii']+font['body_ru'])+'};static constexpr float heading[]={'+','.join(f'{v:.4f}f' for v in font['title_advance'])+'};return title?heading[index(cp)]:body[index(cp)];}','};','']
    path=root/'PS3Native/WoTLegacy/Renderer/UiFont316.hpp';data='\n'.join(font_header)
    if not path.exists() or path.read_text()!=data:path.write_text(data)
    damage_header=['#pragma once','struct UiDamage316 {',' struct Command {UiAtlas316::Id id;float x,y,w,h;unsigned group,state;bool flip,turret;};',' static const Command* commands(unsigned& count){static const Command c[]={']
    for cmd in damage:
        values=','.join(f'{v:.4f}f' for v in cmd['rect']);damage_header.append('{UiAtlas316::'+cmd['sprite']+','+values+','+str(cmd['group'])+','+str(cmd['state'])+','+str(cmd['flip']).lower()+','+str(cmd['turret']).lower()+'},')
    damage_header+=['};count=sizeof(c)/sizeof(c[0]);return c;}','};','']
    path=root/'PS3Native/WoTLegacy/Renderer/UiDamage316.hpp';data='\n'.join(damage_header)
    if not path.exists() or path.read_text()!=data:path.write_text(data)
    (root/'Reports/ui316_skin_proof.json').write_text(json.dumps(proof,indent=2),encoding='utf-8')
    report={'map_previews':map_previews,'archive':'gui.pkg','atlas_size':[2048,1024],'extra_gpu_bytes':7*1024*1024,'minimap':'11_murovanka.pkg::spaces/11_murovanka/mmap.dds','sprites':{n:{'source':sources[n],'rect':list(placed[n]),'logical':list(logical[n]),'effect':7 if n.startswith('Vehicle') and n.endswith('Dead') else 0,'slice':patches.get(n,[0,0,0,0])} for n in names},'font':font,'damage_layout_source':'DamagePanel.swf::DamagePanel#359, TankIndicator#219; authored matrices and timeline states','nine_slice_source':'ComponentsLib.swf DefineScalingGrid + header.swf grids','destination':str(dest)}
    (root/'Reports/ui316_conversion.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    atlas.save(root/'Temp/ui316_atlas.png')
    return report
