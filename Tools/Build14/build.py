import os, sys, subprocess, shutil
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
STAGE=int(os.environ.get('WOT_STAGE','24'))
if STAGE not in (*range(18,25),221,222,223,224): raise SystemExit('WOT_STAGE must be 18..24 or 221..224')
os.environ['WOT_STAGE']=str(STAGE)
PERF=os.environ.get('WOT_PERF','0') if STAGE==24 else '0'
PROFILE={'1':241,'2':242,'3':243,'4':244,'5':25,'6':26,'7':27,'8':273,'9':28,'10':282,'11':291,'12':295,'13':296,'14':300,'15':311,'16':312,'17':316}.get(PERF,STAGE)
TARGET=f'wot_rsx{PROFILE}'
SDK=ROOT/'Tools/PS3DK'; GAME=ROOT/'PS3Native/WoTLegacy'; BUILD=GAME/f'Build/RSX{PROFILE}'; ASSETS=BUILD/'package_assets/USRDIR/Runtime'
mode=sys.argv[1] if len(sys.argv)>1 else 'all'
def run(*args):
    print('>', subprocess.list2cmdline([str(a) for a in args]),flush=True)
    subprocess.run([str(a) for a in args],check=True)
def require(p):
    if not p.is_file(): raise RuntimeError(f'Missing: {p}')
    return p
def tool(name): return require(SDK/'bin'/f'{name}.exe')
def check():
    for name in ('powerpc64-ps3-elf-gcc','powerpc64-ps3-elf-g++'):
        run(require(SDK/'ppu/bin'/f'{name}.exe'),'--version')
    run(require(SDK/'spu/bin/spu-elf-gcc.exe'),'--version')
    for name in ('rsx-cg-compiler','sprxlinker','make_self','fself','make_self_npdrm','pkg','sfo','package_finalize'): tool(name)
    require(SDK/'cmake/ps3-ppu-toolchain.cmake')
    for name in ('cmake','ninja'):
        if not shutil.which(name): raise RuntimeError(f'Missing {name}. Install with winget: Kitware.CMake or Ninja-build.Ninja')
        run(name,'--version')
def shaders():
    ASSETS.mkdir(parents=True,exist_ok=True)
    jobs=[('sce_vp_rsx','wot316.vcg' if PROFILE==316 else 'wot.vcg','wot.vpo'),('sce_fp_rsx','wot340.fcg' if PROFILE==316 else 'wot.fcg','wot.fpo')]
    if PROFILE in (273,28,282,291,295,296,300,311,312,316):jobs += [('sce_vp_rsx','hangar273.vcg','hangar273.vpo'),('sce_fp_rsx','hangar273.fcg','hangar273.fpo')]
    if PROFILE==316:jobs += [('sce_vp_rsx','outline316.vcg','outline316.vpo'),('sce_fp_rsx','outline316.fcg','outline316.fpo')]
    for flag,src,dst in jobs:
        target=ASSETS/dst
        if target.exists(): target.unlink()
        run(tool('rsx-cg-compiler'),'-p',flag,'--emit-container',target,require(GAME/'Shaders'/src))
        if not require(target).stat().st_size: raise RuntimeError('Empty shader '+dst)
def assets():
    prepare_vehicles()
    runtime=GAME/'Assets/Runtime'
    run(sys.executable,require(ROOT/'Tools/WoTAssetConverter/check_runtime12.py'),'--runtime',runtime)
    ASSETS.mkdir(parents=True,exist_ok=True)
    for p in ASSETS.iterdir():
        if p.is_file(): p.unlink()
    for p in [runtime/'murovanka.hbw',runtime/'is.hbm',*runtime.glob('*.hbtx')]: shutil.copy2(require(p),ASSETS/p.name)
    # Only package copies are replaced, never Assets/Runtime or the client.
    try:
        import numpy, PIL
    except ImportError as e:
        raise RuntimeError('Install bake dependencies: python -m pip install numpy Pillow') from e
    from bake_terrain17 import run as bake
    res=ROOT/'OriginProject/WorldOfTanks/Client_0.8.2/res'
    if PROFILE in (300,311,312,316):
        from loading30 import prepare as prepare_loading
        print('Original loading artwork:',prepare_loading(res,ASSETS,ROOT/f'Reports/loading{PROFILE}_sources.json',ROOT/'Tools/Build14/loading30_sources.json'),flush=True)
    size=512
    report=bake(res/'packages/11_murovanka.pkg',res,runtime,ASSETS,ROOT/f'Reports/terrain{PROFILE}_base.json',size)
    from world22 import run as prepare
    result=prepare(res/'packages/11_murovanka.pkg',res,runtime,ASSETS,ROOT/f'Reports/world{PROFILE}.json',STAGE>=19,STAGE>=20,STAGE>=21,STAGE>=22)
    if PROFILE in (26,27,273,28,282,291,295,296,300,311,312,316):
        from hud26 import prepare as prepare_hud
        print('HUD atlas:',prepare_hud(ASSETS,garage=PROFILE in (273,28,282,291,295,296,300,311,312,316),effects=PROFILE in (296,300,311,312,316)),flush=True)
    if PROFILE in (27,273,28,282,291,295,296,300,311,312,316):
        from hangar27 import prepare as prepare_hangar
        import json
        hangar=prepare_hangar(ASSETS,res,lit=PROFILE in (273,28,282,291,295,296,300,311,312,316))
        (ROOT/f'Reports/hangar{PROFILE}_conversion.json').write_text(json.dumps(hangar,indent=2),encoding='utf-8')
        print('Original separate garage:',hangar,flush=True)
    if PROFILE in (242,243,244,25,26,27,273,28,282,291,295,296,300,311,312,316):
        import json
        from terrain242 import prepare as pack_terrain
        packed=pack_terrain(ASSETS,result['tiles'])
        report_path=ROOT/f'Reports/world{PROFILE}.json'
        report_data=json.loads(report_path.read_text(encoding='utf-8'))
        report_data['streaming242']=packed
        report_path.write_text(json.dumps(report_data,indent=2),encoding='utf-8')
        print('Packed terrain:',packed,flush=True)
    if PROFILE in (28,282,291,295,296,300,311,312,316):
        from audio28 import prepare as prepare_audio
        print('Original audio PCM bytes:',prepare_audio(ROOT,res,ASSETS,extended=PROFILE in (282,291,295,296,300,311,312,316)),flush=True)
    if PROFILE==295:
        from effects295 import prepare as prepare_effects
        print('Battle effects VRAM bytes:',prepare_effects(ASSETS),flush=True)
    if PROFILE in (311,312,316):
        from settings311 import prepare
        print('Settings GUI:',prepare(ROOT,ASSETS,report_name=f'settings{PROFILE}_conversion.json'),flush=True)
    if PROFILE in (312,316):
        from controls312 import prepare as prepare_controls
        print('Original controls:',prepare_controls(ROOT,ASSETS),flush=True)
    if PROFILE==316:
        from ammo316 import prepare as prepare_ammo
        print('Original ammo:',prepare_ammo(ROOT,ASSETS)['counts'],flush=True)
        from ui316 import prepare as prepare_ui
        print('Original UI sprites:',len(prepare_ui(ROOT,ASSETS)['sprites']),flush=True)
    (ASSETS/'features22.txt').write_text(str(STAGE)+'\n',encoding='ascii')
    print('Terrain cache VRAM bytes:',result['texture_pool_bytes'],flush=True)
    print('World counts:',result['counts'],flush=True)
    print('Unconverted object references:',len(result['object_errors']),flush=True)

_vehicles_ready=False
def prepare_vehicles():
    global _vehicles_ready
    if PROFILE==316 and not _vehicles_ready:
        from vehicles320 import Converter
        if not Converter().run(7):raise RuntimeError('Six-country stock vehicle conversion failed')
        from frontend340 import prepare as prepare_frontend
        print('Frontend data:',prepare_frontend(ROOT),flush=True)
        from loadouts340 import Loadouts
        if not Loadouts(ROOT).run(7):raise RuntimeError('Module loadout preparation failed')
        _vehicles_ready=True

def build():
    prepare_vehicles()
    if PROFILE==316:
        from maps356 import validate as validate_maps
        validate_maps()
        from water361 import prepare as prepare_water
        prepare_water()
        from models361 import prepare as prepare_models
        prepare_models()
        from languages363 import prepare as prepare_languages
        prepare_languages()
        from sounds316 import prepare as prepare_sounds
        print('Additional original sound PCM bytes:',prepare_sounds(ROOT)['new_pcm_bytes'],flush=True)
        from battle316 import prepare as prepare_battle
        print('Original battle spawn counts:',{k:len(v) for k,v in prepare_battle(ROOT)['teams'].items()},flush=True)
        from runtime_layout316 import prepared
        vertex=GAME/'Shaders/wot316.vcg';target=prepared(BUILD/'package_assets/USRDIR','wot.vpo')
        if not target.exists() or vertex.stat().st_mtime>target.stat().st_mtime:
            target.parent.mkdir(parents=True,exist_ok=True)
            run(tool('rsx-cg-compiler'),'-p','sce_vp_rsx','--emit-container',target,vertex)
        fragment=GAME/'Shaders/wot340.fcg';fragment_target=prepared(BUILD/'package_assets/USRDIR','wot.fpo')
        if not fragment_target.exists() or fragment.stat().st_mtime>fragment_target.stat().st_mtime:
            run(tool('rsx-cg-compiler'),'-p','sce_fp_rsx','--emit-container',fragment_target,fragment)
        for profile,source,name in [('sce_vp_rsx','outline316.vcg','outline316.vpo'),('sce_fp_rsx','outline316.fcg','outline316.fpo')]:
            shader=GAME/'Shaders'/source;dest=prepared(BUILD/'package_assets/USRDIR',name)
            if not dest.exists() or shader.stat().st_mtime>dest.stat().st_mtime:
                dest.parent.mkdir(parents=True,exist_ok=True)
                run(tool('rsx-cg-compiler'),'-p',profile,'--emit-container',dest,shader)
        from runtime_layout316 import organize
        print('Organized runtime:',organize(ROOT,BUILD/'package_assets/USRDIR'),flush=True)
        if (BUILD/'pkg/USRDIR/Runtime').exists():organize(ROOT,BUILD/'pkg/USRDIR')
    from pkg_artwork import stage_artwork
    stage_artwork(ROOT, BUILD/'package_assets')
    # SDK CMake helper does not depend on overlay files; force package regeneration.
    for name in (TARGET+'.pkg',TARGET+'.gnpdrm.pkg'):
        p=BUILD/name
        if p.exists(): p.unlink()
    ninja=Path(shutil.which('ninja')).resolve()
    run('cmake','-S',GAME/'BuildSupport14','-B',BUILD,'-G','Ninja',f'-DCMAKE_MAKE_PROGRAM={ninja.as_posix()}',f'-DCMAKE_TOOLCHAIN_FILE={SDK.as_posix()}/cmake/ps3-ppu-toolchain.cmake','-DCMAKE_BUILD_TYPE=Release',f'-DWOT_STAGE={PROFILE}')
    if PROFILE==316:run(ninja,'-C',BUILD,'-j','2','-v',TARGET+'_pkg')
    else:run('cmake','--build',BUILD,'--target',TARGET+'_pkg','--verbose')
    for name in (TARGET+'.pkg',TARGET+'.gnpdrm.pkg'):
        p=require(BUILD/name)
        print(f'OUTPUT {p}: {p.stat().st_size} bytes')
    if PROFILE==316:
        final=require(BUILD/(TARGET+'.gnpdrm.pkg'))
        with final.open('rb') as f:
            if f.read(4)!=b'\x7fPKG': raise RuntimeError('Invalid final PKG; keeping unsigned intermediate')
        unsigned=BUILD/(TARGET+'.pkg')
        if unsigned.resolve().parent!=BUILD.resolve(): raise RuntimeError('Unexpected intermediate path')
        unsigned.unlink()
        print('Kept final GNPDRM PKG; removed only new unsigned intermediate to save disk space',flush=True)
try:
    if mode=='clean':
        if BUILD.exists(): shutil.rmtree(BUILD)
    elif mode=='check': check()
    elif mode=='shaders': shaders()
    elif mode=='resume':
        check()
        if PROFILE not in (300,311,312,316): raise RuntimeError('Resume is intended for profiles 300/311/312/316')
        if PROFILE in (311,312,316) and not ASSETS.exists() and not (PROFILE==316 and (BUILD/'package_assets/USRDIR/Texture/hud26_a128.hbtx').exists()):
            source=GAME/f'Build/RSX{312 if PROFILE==316 else 311 if PROFILE==312 else 300}/package_assets'
            require(source/'USRDIR/Runtime/hud26_a128.hbtx')
            shutil.copytree(source,BUILD/'package_assets',dirs_exist_ok=True)
        for name in ('murovanka.hbw','is.hbm','hud26_a128.hbtx','loading30_battle.hbtx','loading30_hangar.hbtx','wot.vpo','wot.fpo','hangar273.vpo','hangar273.fpo','features22.txt'):
            if PROFILE==316:
                from runtime_layout316 import prepared
                require(prepared(BUILD/'package_assets/USRDIR',name))
            else: require(ASSETS/name)
        if PROFILE in (311,312):
            from settings311 import prepare
            print('Settings GUI:',prepare(ROOT,ASSETS,report_name=f'settings{PROFILE}_conversion.json'),flush=True)
        if PROFILE in (312,316):
            from controls312 import prepare as prepare_controls
            print('Original controls:',prepare_controls(ROOT,ASSETS),flush=True)
        if PROFILE==316:
            prepare_vehicles()
            from ammo316 import prepare as prepare_ammo
            print('Original ammo:',prepare_ammo(ROOT,ASSETS)['counts'],flush=True)
            from ui316 import prepare as prepare_ui
            print('Original UI sprites:',len(prepare_ui(ROOT,ASSETS)['sprites']),flush=True)
        build()
    elif mode in ('all','pkg'): check(); assets(); shaders(); build()
    else: raise RuntimeError('Unknown mode '+mode)
except (OSError,ValueError,RuntimeError,subprocess.CalledProcessError) as e:
    print('ERROR:',e,flush=True); sys.exit(1)
