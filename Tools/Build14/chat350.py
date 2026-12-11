"""Export the user workbook; XLSX is never a runtime dependency."""
from pathlib import Path
import hashlib,json,shutil,zipfile
import xml.etree.ElementTree as ET

EVENTS=['battle_start','enemy_spotted','shot_miss','shot_bounce','shot_penetration','damage_received','track_damaged','enemy_destroyed','self_destroyed','win','loss','random']
FILENAME='WoTLegacyPS3_Chat200_Nicks100_RU_EN.xlsx'

def sheets(path):
    ns={'s':'http://schemas.openxmlformats.org/spreadsheetml/2006/main'}
    with zipfile.ZipFile(path) as z:
        shared=[''.join(n.itertext()) for n in ET.fromstring(z.read('xl/sharedStrings.xml')).findall('s:si',ns)] if 'xl/sharedStrings.xml' in z.namelist() else []
        result=[]
        for i in range(1,4):
            rows=[]
            for row in ET.fromstring(z.read(f'xl/worksheets/sheet{i}.xml')).findall('s:sheetData/s:row',ns):
                cells={}
                for cell in row.findall('s:c',ns):
                    value=cell.findtext('s:v','',ns)
                    if cell.get('t')=='s':value=shared[int(value)]
                    elif cell.get('t')=='inlineStr':value=''.join(cell.find('s:is',ns).itertext())
                    cells[''.join(c for c in cell.get('r') if c.isalpha())]=value
                rows.append(cells)
            result.append(rows[1:])
    return result

def changed(path,text):
    if not path.exists() or path.read_text(encoding='utf-8')!=text:path.write_text(text,encoding='utf-8')

def prepare(root):
    root=Path(root);cache=root/'PS3Native/WoTLegacy/UI/BotChat'/FILENAME;supplied=root/'test'/FILENAME
    cache.parent.mkdir(parents=True,exist_ok=True)
    if supplied.exists() and (not cache.exists() or supplied.read_bytes()!=cache.read_bytes()):shutil.copyfile(supplied,cache)
    rows,nickrows,settings=sheets(cache);names=[r['B'] for r in nickrows]
    assert len(rows)==200 and [r['A'] for r in rows]==[f'MSG_{i:03d}' for i in range(1,201)]
    assert len(names)==100 and len(set(names))==100 and all(0<len(n)<=24 and n.isascii() for n in names)
    assert all(r['B'] in EVENTS and r['C'] in ('Командный','Общий') and r['E'] in ('0','1') and r['F'] and r['G'] for r in rows)
    assert {r['B'] for r in rows}==set(EVENTS)
    config={r['A']:r.get('B','') for r in settings}
    assert float(config['event_probability'])==.5
    out=['#pragma once','#include "ChatEvents350.hpp"','struct BotChatData350 {','struct Line {unsigned event;bool team,profanity,toxic;const char* id;const char* text;const char* text_en;};','static constexpr unsigned Count=200;','static const Line& get(unsigned i){static const Line data[]={']
    for r in rows:
        values=[str(EVENTS.index(r['B'])),str(r['C']=='Командный').lower(),str(r['E']=='1').lower(),str(r['D']=='Токсичная').lower()]+[json.dumps(r[k],ensure_ascii=False) for k in ('A','F','G')]
        out.append('{'+','.join(values)+'},')
    out+=['};return data[i<Count?i:0];}','static const char* event(unsigned i){static const char* const names[]={'+','.join(json.dumps(e) for e in EVENTS)+'};return names[i<ChatEvents350::Count?i:0];}']
    keys={'random_check_min_sec':'RandomMin','random_check_max_sec':'RandomMax','global_cooldown_sec':'GlobalCooldown','bot_cooldown_sec':'BotCooldown','event_cooldown_sec':'EventCooldown','max_messages_per_battle':'MaxMessages','send_delay_min_sec':'DelayMin','send_delay_max_sec':'DelayMax','recent_history_size':'HistorySize'}
    for key,ident in keys.items():out.append(f'static constexpr float {ident}={float(config[key]):.6f}f;')
    out+=['static constexpr bool DefaultProfanity='+str(config['profanity_enabled']=='1').lower()+';','static constexpr bool DefaultToxicity='+str(config['toxicity_enabled']=='1').lower()+';','};','']
    changed(root/'PS3Native/WoTLegacy/Renderer/BotChatData350.hpp','\n'.join(out))
    header='#pragma once\n// User XLSX nicknames, shared by RU/EN.\nstruct BotNames316 {static constexpr unsigned Count=100;static const char* name(unsigned i){static const char* const names[]={'+','.join(json.dumps(n) for n in names)+'};return names[i%Count];}};\n'
    changed(root/'PS3Native/WoTLegacy/Renderer/BotNames316.hpp',header)
    record={'source':cache.relative_to(root).as_posix(),'sha256':hashlib.sha256(cache.read_bytes()).hexdigest(),'rows':rows,'events':EVENTS,'settings':config,'names':names,'runtime':'compiled UTF-8 C++ tables'}
    (root/'Reports/chat350_sources.json').write_text(json.dumps(record,ensure_ascii=False,indent=2),encoding='utf-8')
    return record
