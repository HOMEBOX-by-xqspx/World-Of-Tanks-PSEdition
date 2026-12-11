"""Verify grouped Stage31 artifacts without rebuilding or modifying assets."""
import ast
import hashlib
import json
import re
import struct
import sys
from pathlib import Path
from runtime_layout316 import category

ROOT=Path(__file__).resolve().parents[2]
BUILD=ROOT/'PS3Native/WoTLegacy/Build'
PROFILE=int(sys.argv[1]) if len(sys.argv)>1 else 311
assert PROFILE in (311,312,316)
PREVIOUS=312 if PROFILE==316 else 311 if PROFILE==312 else 300
CURRENT=BUILD/f'RSX{PROFILE}'

_digests={}
def digest(path):
    # Stock/loadout manifests reference shared files repeatedly. Hash each
    # unchanged file once during this read-only verification invocation.
    path=Path(path);stamp=path.stat();key=(path.resolve(),stamp.st_size,stamp.st_mtime_ns)
    if key not in _digests:
        with path.open('rb') as f:value=hashlib.file_digest(f,'sha256').hexdigest()
        after=path.stat();assert (after.st_size,after.st_mtime_ns)==(stamp.st_size,stamp.st_mtime_ns),path
        _digests[key]=value
    return _digests[key]

def sfo(path):
    b=path.read_bytes();assert b[:4]==b'\x00PSF'
    key,data,count=struct.unpack_from('<III',b,8);values={}
    for i in range(count):
        off,fmt,length,_,value=struct.unpack_from('<HHIII',b,20+i*16)
        name=b[key+off:b.index(0,key+off)].decode('utf-8')
        values[name]=b[data+value:data+value+length].rstrip(b'\0').decode('utf-8') if fmt==0x204 else struct.unpack_from('<I',b,data+value)[0] if fmt==0x404 else None
    return values

for p in ('build.py','settings311.py','controls312.py','swf_ui316.py','battle316.py','sounds316.py','ui316.py','test_ui316.py','test_settings311.py','check_release311.py'):
    ast.parse((ROOT/'Tools/Build14'/p).read_text(encoding='utf-8'))
baseline=json.loads((ROOT/'Reports/stage301_baseline.json').read_text(encoding='utf-8'))['pkg']
assert digest(ROOT/baseline['path'])==baseline['sha256']
if PROFILE in (312,316):
    checkpoint=json.loads((ROOT/f'Reports/stage{PROFILE}_checkpoint.json').read_text())
    assert digest(BUILD/f'RSX{PREVIOUS}/wot_rsx{PREVIOUS}.gnpdrm.pkg')==checkpoint[f'rsx{PREVIOUS}_pkg_sha256']
launch=(ROOT/f'Reports/stage{PROFILE}_launch.log').read_text(errors='replace');assert 'exit code: 0.' in launch
host=(ROOT/f'Reports/stage{PROFILE}_host_tests.log').read_text(errors='replace')
assert 'Assertion failed' not in host and 'PASS settings endian' in host and 'PASS original icon alpha' in host
pkg=CURRENT/f'wot_rsx{PROFILE}.gnpdrm.pkg';assert pkg.is_file() and pkg.stat().st_size>0
header='BattleUi316.hpp' if PROFILE==316 else 'Controls312.hpp' if PROFILE==312 else 'Settings311.hpp'
assert pkg.stat().st_mtime>=(ROOT/'PS3Native/WoTLegacy/Renderer'/header).stat().st_mtime
with pkg.open('rb') as f:assert f.read(4)==b'\x7fPKG'
params=sfo(CURRENT/'pkg/PARAM.SFO');assert params['TITLE_ID']=='WOTL00001'
if PROFILE==316:assert params['RESOLUTION']==4 and params['TITLE']=='World of Tanks Legacy'
if PROFILE==316:
    memory_sources=['RsxMain27.cpp','ImageStream364.hpp','GeometryMemory364.hpp','Outline316.hpp','RsxScene.cpp','RsxScene.hpp','Environment22.hpp','ImageData316.hpp']
    assert pkg.stat().st_mtime>=max((ROOT/'PS3Native/WoTLegacy/Renderer'/name).stat().st_mtime for name in memory_sources)
    assert b'memory364 phase=' in (CURRENT/'wot_rsx316.elf').read_bytes()
    memory_metrics=re.search(r'PASS memory364 scenarios=(\d+) max_geometry_before=(\d+) max_retained=(\d+) max_host_cpp_requested=(\d+) budget=67108864 resident_pressure=33554432 repeated_cleanup=PASS',host)
    assert memory_metrics and int(memory_metrics[1])==160 and int(memory_metrics[4])<=64*1024*1024
    assert 'PASS memory364 outline normals bit-identical: 253 stock vehicles' in host
    assert 'PASS memory364 streamed pixels identical for 1667 textures' in host
art={}
for name in ('ICON0.PNG','PIC1.PNG','SND0.AT3'):
    sha=digest(ROOT/'PKGpng'/name)
    assert digest(CURRENT/'package_assets'/name)==sha
    assert digest(CURRENT/'pkg'/name)==sha
    art[name]=sha
old=BUILD/f'RSX{PREVIOUS}/package_assets/USRDIR/Runtime';new=CURRENT/'package_assets/USRDIR/Runtime'
oldnames={p.name for p in old.iterdir() if p.is_file()}
if PROFILE==316:
    assert not new.exists() and not (CURRENT/'pkg/USRDIR/Runtime').exists()
    new=CURRENT/'package_assets/USRDIR'
    newnames={p.relative_to(new/d).as_posix() for d in ('Model','Texture','Sound','Map','Data','Shader') for p in (new/d).rglob('*') if p.is_file()}
    for d in ('Save','Log'):assert not list((new/d).glob('*.dat')) and not list((CURRENT/'pkg/USRDIR'/d).glob('*.dat'))
else:newnames={p.name for p in new.iterdir() if p.is_file()}
def asset(name):return new/category(name)/name if PROFILE==316 else new/name
added=sorted(newnames-oldnames)
if PROFILE==316:
    from sounds316 import SOUNDS
    expected=sorted(['ammo316.hbs','outline316.fpo','outline316.vpo']+['a316_'+name+'.hba' for name,_,_ in SOUNDS])
    vehicles=json.loads((ROOT/'Reports/vehicles320_conversion.json').read_text(encoding='utf-8'))
    assert vehicles['ready']==vehicles['count']==253 and not vehicles['errors']
    assert sum(g['count'] for g in vehicles['groups'])==253 and all(5<=g['count']<=8 for g in vehicles['groups'])
    vehicle_assets={v['mesh'] for v in vehicles['vehicles']}|{t['file'] for v in vehicles['vehicles'] for t in v['textures']}
    modules=json.loads((ROOT/'Reports/loadouts340_conversion.json').read_text(encoding='utf-8'))
    research=json.loads((ROOT/'Reports/research340_sources.json').read_text(encoding='utf-8'))
    assert len(modules['loadouts'])==1808 and not modules['errors']
    assert len(research['nodes'])==1670 and len(research['edges'])==1498 and all(e['to']>=0 for e in research['edges'])
    module_assets={v['mesh'] for v in modules['loadouts']}|{p['file'] for p in modules['parts'] if p['file']}|{t['file'] for p in modules['parts'] for t in p['textures']}
    from maps356 import validate as validate_maps
    maps=validate_maps()
    map_assets={p.split('/',1)[1] for m in maps['maps'] for p in m['files']}
    water=json.loads((ROOT/'Reports/water361_conversion.json').read_text(encoding='utf-8'))
    assert len(water['maps'])==6
    water_assets={p.split('/',1)[1] for m in water['maps'] for p in m['files']}
    for m in water['maps']:
        for p,h in m['files'].items():assert digest(new/p)==h
    map_assets|=water_assets
    restored=json.loads((ROOT/'Reports/models361_conversion.json').read_text(encoding='utf-8'))
    assert len(restored['restored_models'])==restored['added_colliders']==3
    for p,h in restored['files'].items():assert digest(new/p)==h
    map_assets|={p.split('/',1)[1] for p in restored['files'] if p.split('/',1)[1] not in oldnames}
    previews=json.loads((ROOT/'Reports/ui316_conversion.json').read_text(encoding='utf-8'))['map_previews']
    assert len(previews)==6
    for preview in previews:assert digest(asset(preview['file']))==preview['sha256']
    expected=sorted(set(expected)|vehicle_assets|module_assets|map_assets|{'minimap356_a001.hbtx'}|{p['file'] for p in previews})
    locale=json.loads((ROOT/'Reports/languages363_conversion.json').read_text(encoding='utf-8'))
    assert locale['languages']==['ru','en'] and not locale['missing']
    assert 'PASS languages363 English UI:' in host and 'PASS languages363 save:' in host
    assert 'PASS maps356: six arenas' in host
    assert 'PASS maps356: six arenas' in (ROOT/'Reports/stage316_maps356_maps_host.log').read_text(encoding='utf-8')
    assert 'PASS uifix357:' in (ROOT/'Reports/stage316_uifix357_targeted.log').read_text(encoding='utf-8',errors='replace')
    for v in modules['loadouts']:assert digest(asset(v['mesh']))==v['mesh_sha256']
    for p in modules['parts']:
        if p['file']:assert digest(asset(p['file']))==p['sha256']
        for t in p['textures']:assert digest(asset(t['file']))==t['sha256']
    assert 'PASS research loadouts: 1808' in host and 'PASS economy340:' in host
    assert 'PASS teams350: 168' in host and 'PASS chat350:' in host
    assert 'PASS arcade economy/armor:' in host and 'PASS arcade chat/sound:' in host
    assert 'PASS ai351 U trap:' in host and 'PASS ai351 real Murovanka:' in host and 'PASS ai351 firing:' in host
    assert 'PASS original research: 58 authored positions' in host and 'PASS feedback chat:' in host and 'PASS actor chat hooks:' in host
    research=json.loads((ROOT/'Reports/research352_layout.json').read_text(encoding='utf-8'))
    assert len(research['nodes'])==58 and len(research['links'])==54 and len(research['hidden_roster'])==7
    assert len(research['nations']['germany']['nodes'])==54
    assert len(research['nations']['usa']['nodes'])==58 and len(research['nations']['usa']['links'])==56
    assert len(research['nations']['france']['nodes'])==38 and len(research['nations']['france']['links'])==35
    assert len(research['nations']['uk']['nodes'])==25 and len(research['nations']['uk']['links'])==22
    assert len(research['nations']['china']['nodes'])==4 and not research['nations']['china']['links']
    assert research['nations']['china']['authored_tree'] is False
    assert 'PASS nations355 migration:' in host and 'PASS nations355 UI/play:' in host
    assert 'PASS usa354 migration:' in host and 'PASS usa354 play/UI:' in host
    assert 'PASS germany353 migration:' in host and 'PASS germany353 play/UI:' in host
    assert '-DWOT_FRONTEND340=1' in (CURRENT/'build.ninja').read_text() and '-DWOT_TEAMS350=1' in (CURRENT/'build.ninja').read_text()
    assert b'hudMode' in asset('wot.vpo').read_bytes()
    chat=json.loads((ROOT/'Reports/chat350_sources.json').read_text(encoding='utf-8'))
    assert len(chat['rows'])==200 and digest(ROOT/chat['source'])==chat['sha256']
    assert '-DWOT_USSR320=1' in (CURRENT/'build.ninja').read_text()
    assert host.count('PASS STOCK ')==253 and 'PASS 253-stock six-country roster' in host
    assert 'PASS native texture upload contract:' in host and 'PASS startup hangars:' in host
    assert pkg.stat().st_mtime>=(ROOT/'PS3Native/WoTLegacy/Renderer/ImageData316.hpp').stat().st_mtime
    for v in vehicles['vehicles']:
        assert digest(ROOT/'OriginProject/WorldOfTanks/Client_0.8.2/res/scripts/item_defs/vehicles'/v['nation']/(v['id']+'.xml'))==v['definition_sha256']
        assert digest(asset(v['mesh']))==v['mesh_sha256']
        for t in v['textures']:assert digest(asset(t['file']))==t['sha256']
else:expected=['controls312.hbc'] if PROFILE==312 else []
assert added==expected and not oldnames-newnames
changed=[]
for name in sorted(oldnames):
    if digest(old/name)!=digest(asset(name)):changed.append(name)
assert changed==(['collision23.hcl','damage24.hds','environment.hbe','hud26_a128.hbtx','wot.fpo','wot.vpo'] if PROFILE==316 else [] if PROFILE==312 else ['hud26_a128.hbtx'])
for name in newnames:assert digest(asset(name))==digest(CURRENT/'pkg/USRDIR'/(category(name) if PROFILE==316 else 'Runtime')/name)
log=(ROOT/f'Reports/stage{PROFILE}_resume.log').read_text(errors='replace')
warnings=[line for line in log.splitlines() if 'warning:' in line]
# Incremental packaging may reuse compiled objects without echoing CXX flags.
configured=(CURRENT/'build.ninja').read_text(encoding='utf-8')
build_flags=log+'\n'+configured
assert not any('Settings311.hpp:' in line or 'SettingsMenu311.hpp:' in line or 'Controls312.hpp:' in line for line in warnings)
if PROFILE in (312,316):
    assert 'PASS actual prepared Murovanka/IS' in host and '-DWOT_CONTROLS312=1' in build_flags
    assert asset('controls312.hbc').stat().st_size==20
    controls=json.loads((ROOT/'Reports/controls312_conversion.json').read_text())
    for source in controls['sources']:assert digest(ROOT/source['path'])==source['sha256']
if PROFILE==316:
    assert '-DWOT_BLOCK316=1' in build_flags and 'PASS fixed 30 FPS deadlines' in host and 'PASS progress:' in host and ('PASS supplied save fixtures' in host or 'PASS synthetic save fixtures' in host)
    assert not (CURRENT/'wot_rsx316.pkg').exists()
    gui=json.loads((ROOT/'Reports/ui316_conversion.json').read_text())
    assert len(gui['sprites'])>=40 and gui['atlas_size']==[2048,1024]
    assert gui['font']['source'].startswith('gui/flash/gfxfontlib.swf') and gui['nine_slice_source'] and gui['damage_layout_source']
    assert asset('ammo316.hbs').stat().st_size==60
    assert 'PASS original UI symbols/Scale9Grid corners' in host
    assert 'PASS native suspension acceleration/braking/recoil decay' in host and 'PASS detached original turret assembly' in host
    assert b'trackMotion' in asset('wot.vpo').read_bytes()
    assert pkg.stat().st_mtime>=(ROOT/'PS3Native/WoTLegacy/Shaders/wot316.vcg').stat().st_mtime
    assert not any('Buttons PS3/' in x['source'] for x in gui['sprites'].values())
    assert gui['sprites']['PS3Triangle']['source'].startswith('PS3Native/WoTLegacy/UI/PS3/')
    battle=json.loads((ROOT/'Reports/battle316_sources.json').read_text())
    assert len(battle['teams']['1'])==len(battle['teams']['2'])==30
    assert digest(ROOT/battle['vehicle_source'])==battle['vehicle_sha256']
    assert 'PASS spotted enemy retention at least ten seconds' in host and 'PASS hundred supplied nicknames' in host
    assert len(battle['bot_names']['names'])==100 and digest(ROOT/battle['bot_names']['source'])==battle['bot_names']['sha256']
    for name in ('outline316.vpo','outline316.fpo'):assert asset(name).stat().st_size>32
    assert b'screenScale' in asset('outline316.vpo').read_bytes()
    sound=json.loads((ROOT/'Reports/sounds316_conversion.json').read_text())
    assert sound['total_pcm_bytes']<=28*1024*1024 and len(sound['clips'])==9
    for clip in sound['clips']:
        assert digest(ROOT/clip['source'])==clip['source_sha256'] and digest(asset('a316_'+clip['id']+'.hba'))==clip['sha256']
    assert 'PASS real turret/gun mesh contacts' in host and 'PASS eight new original sounds' in host



    for name in ('Progress316.hpp:','LocalStore316.hpp:','BattleUi316.hpp:','FramePacer316.hpp:'):assert not any(name in line for line in warnings)
    for previous in (311,312):
        record=json.loads((ROOT/f'Reports/stage{previous}_release_checks.json').read_text())['pkg'];assert digest(ROOT/record['path'])==record['sha256']
report={'stage':('RSX316 Memory364 / Languages363 / Title362 / Water361 / Feedback360 / Collision359 / Video358 2026-12-11' if PROFILE==316 else f'31.{PROFILE%10} / RSX{PROFILE}'),'build_entry':f'BUILD_PS3.bat {PROFILE} resume','build_exit_code':0,
        'pkg':{'path':pkg.relative_to(ROOT).as_posix(),'bytes':pkg.stat().st_size,'sha256':digest(pkg)},
        'title':params['TITLE'],'title_id':params['TITLE_ID'],'baseline_rsx300_pkg_unchanged':True,'previous_profile':PREVIOUS,'previous_pkg_unchanged':True,'artwork_matches_user_files':art,
        'runtime_files_verified':len(newnames),'runtime_changes_from_previous':changed,'runtime_added':added,'staged_runtime_matches_pkg_tree':True,
        'host_tests':f'PASS; Reports/stage{PROFILE}_host_tests.log','compile_warning_count':len(warnings),
        'new_control_settings_header_warnings':0,'rpcs3_tested':False,'physical_ps3_tested':False,'fps_measured':False}
if PROFILE==316:report.update(nation_expansion_revision=355,france_stock_vehicles=38,uk_stock_vehicles=25,china_stock_vehicles=4,chinese_tree_authored=False,shared_dead_contours=True,usa_stock_vehicles=61,usa_archived_records=["T23"],random_roster_eligible_vehicles=252,original_usa_nation_nodes=58,original_usa_nation_links=56,german_stock_vehicles=60,original_german_nation_nodes=54,research_ui_revision=352,original_nation_nodes=58,original_nation_links=54,ui_atlas_dimensions=[2048,1024],ui_gpu_texture_delta_from_previous_316=0,bot_ai_revision=351,ai_search_nodes_per_frame=96,ai_vision_checks_per_frame=8,ai_tactical_memory_seconds=12,offline_economy_record_bytes=16384,economy_version=4,legacy_economy_migration=True,research_nodes=1670,research_edges=1498,loadout_manifests=1808,module_component_files=sum(bool(p["file"]) for p in modules["parts"]),chat_source_lines=200,chat_dialogues=0,chat_random_attempt_seconds=[35,70],chat_position="16px above damage panel",chat_event_probability=0.5,chat_nicknames=100,hud_capacity_quads=3072,ussr_stock_vehicles=65,vehicle_groups=vehicles['groups'],vehicle_save_record_bytes=28,vehicle_save_independent_from_career=True,frame_limit=30,frame_limit_host_test='PASS; actual console cadence unmeasured',original_ui_sprites=len(gui['sprites']),original_minimap=gui['minimap'],ui_gpu_texture_extra_bytes=gui['extra_gpu_bytes'],hud_buffer_extra_bytes=235520,unsigned_intermediate_removed=True,progress_schema_version=1,progress_record_bytes=112,organized_asset_folders=True,supplied_save_fixture_tests='PASS supplied save fixtures' in host,synthetic_save_fixture_tests='PASS synthetic save fixtures' in host,original_ctf_spawn_points=60,training_team_sizes={"minimum":[3,3],"maximum":[10,10]},native_suspension_and_recoil=True,differential_track_uv_animation=True,world_depth_tested_effects=True,detached_gun_meshes=True,detached_turret_assembly=True,spotted_outline_seconds=10,outline_normals_shared_per_model=True,random_bot_nickname_count=100,centred_battle_timer=True,mesh_ground_contact_verified=True,corner_minimap=True,uniform_ammo_dpad_icons=True,new_original_sounds=9,audio_pcm_bytes=sound['total_pcm_bytes'])
if PROFILE==316:report.update(map_revision=356,playable_maps=['11_murovanka']+[m['id'] for m in maps['maps']],random_maps=6,map_cache_hashes_verified=True)
if PROFILE==316:report.update(ui_revision=357,user_ui_annotations=10,horizontal_modal_hints=True,map_preview_images=6,map_preview_dimensions=[256,160],map_preview_extra_gpu_bytes=0,live_dead_team_diamonds=True)
if PROFILE==316:report.update(collision_revision=359,feedback_revision=360,spectator_live_switching=True,bot_ai_improvement_revision=360,language_revision=363,interface_languages=['ru','en'],first_run_language_selection=True,language_profile_bytes=12,water_revision=361,water_maps=4,restored_original_boats=3,muzzle_socket_cache=True,geometry_bounds_visibility=True,video_revision=358,param_sfo_resolution_mask=params['RESOLUTION'],render_resolution=[1280,720],render_aspect='16:9')
if PROFILE==316:report.update(memory_revision=364,texture_upload_workspace_bytes=49152,streamed_world_geometry=True,cpu_geometry_release_after_upload=True,retained_turret_gun_vertices=True,retained_damage_indices=True,memory_host_scenarios=int(memory_metrics[1]),memory_host_max_geometry_before=int(memory_metrics[2]),memory_host_max_retained=int(memory_metrics[3]),memory_host_max_cpp_requested=int(memory_metrics[4]),memory_host_synthetic_resident_pressure=33554432,memory_host_allocation_limit=67108864,memory_console_verified=False)
if PROFILE==316:
    compile_log=ROOT/'Reports/stage316_memory364_compile.log'
    compile_warnings=[line for line in compile_log.read_text(errors='replace').splitlines() if 'warning:' in line]
    report.update(memory_incremental_compile_log=compile_log.relative_to(ROOT).as_posix(),memory_incremental_compile_warning_count=len(compile_warnings))
(ROOT/f'Reports/stage{PROFILE}_release_checks.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(report,ensure_ascii=False))
