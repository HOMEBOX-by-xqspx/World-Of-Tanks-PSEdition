"""Rasterize the client's own Helios font outlines; preserve original advances."""
from PIL import Image,ImageDraw,ImageChops
from swf_native316 import fonts,contours

EXTRA=[0xab,0xbb,0xdf,0xe4,0xf6,0x2116,0xe9,0xfb]
ASCII=list(range(32,127));RU=list(range(0x410,0x450))+[0x401,0x451]+EXTRA

def glyph(font,cp,size=14,color=(196,193,172)):
    data=font['glyphs'].get(cp)
    if data is None:raise ValueError(f'Missing original glyph U+{cp:04x}')
    scale=size/20480;super_sample=4;mask=Image.new('1',(64,80))
    for contour in contours(data['raw']):
        if len(contour)<3:continue
        layer=Image.new('1',mask.size);ImageDraw.Draw(layer).polygon([((1+x*scale)*super_sample,(15+y*scale)*super_sample) for x,y in contour],fill=1);mask=ImageChops.logical_xor(mask,layer)
    alpha=mask.convert('L').resize((16,20),Image.Resampling.LANCZOS);im=Image.new('RGBA',(16,20),(*color,0));im.putalpha(alpha)
    return im,max(2,round(data['advance']*scale,4))

def prepare(raw,atlas):
    original=fonts(raw);body=original[5];title=original[4];body_ascii=[];body_ru=[];title_adv=[];title_sheet=Image.new('RGBA',(256,220));bright_sheet=Image.new('RGBA',(256,220))
    def original_glyph(face,cp,color=(196,193,172)):
        im,advance=glyph(face,cp,color=color)
        if cp in EXTRA and not im.getchannel('A').getbbox():im,advance=glyph(original[3],cp,color=color)
        return im,advance
    for i,cp in enumerate(ASCII):
        im,advance=original_glyph(body,cp);body_ascii.append(advance);atlas.paste(im,(256+(i%16)*16,(i//16)*20))
    for i,cp in enumerate(RU):
        im,advance=original_glyph(body,cp);body_ru.append(advance);atlas.paste(im,(256+(i%16)*16,320+(i//16)*20))
    for i,cp in enumerate(ASCII+RU):
        im,advance=original_glyph(title,cp,color=(245,244,224));title_adv.append(advance);title_sheet.paste(im,((i%16)*16,(i//16)*20));im,_=original_glyph(body,cp,color=(245,244,224));bright_sheet.paste(im,((i%16)*16,(i//16)*20))
    return title_sheet,bright_sheet,{'body':body['name'],'title':title['name'],'fallback':'Original Tahoma #3 only for blank Helios extra glyphs','body_ascii':body_ascii,'body_ru':body_ru,'title_advance':title_adv,'size':14,'source':'gui/flash/gfxfontlib.swf::DefineFont3#5,#4'}
