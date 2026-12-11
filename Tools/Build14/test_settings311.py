"""Bounded host checks; reuse installed MSVC, no dependency downloads."""
from pathlib import Path
import hashlib, json, os, subprocess, struct, zipfile, sys
from PIL import Image
from settings311 import prepare, BOX

ROOT=Path(__file__).resolve().parents[2]
PROFILE=int(sys.argv[1]) if len(sys.argv)>1 else 311
assert PROFILE in (311,312,316)
TMP=ROOT/f'Temp/settings{PROFILE}_tests';TMP.mkdir(parents=True,exist_ok=True)
R=ROOT/'PS3Native/WoTLegacy/Renderer';E=ROOT/'PS3Native/WoTLegacy/Engine'
vswhere=Path(os.environ.get('ProgramFiles(x86)','C:/Program Files (x86)'))/'Microsoft Visual Studio/Installer/vswhere.exe'
vs=Path(subprocess.check_output([str(vswhere),'-latest','-products','*','-requires','Microsoft.VisualStudio.Component.VC.Tools.x86.x64','-property','installationPath'],text=True).strip())
vcvars=vs/'VC/Auxiliary/Build/vcvars64.bat'
if not vcvars.is_file():raise RuntimeError('Installed MSVC C++ host toolchain not found')
jobs=[('settings311','SettingsHostCheck311.cpp',['WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True),
      ('session300','SessionHostCheck27.cpp',['WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],False),
      ('loading311','LoadingHostCheck30.cpp',['WOT_SETTINGS311=1','WOT_HANGAR273=1'],False),
      ('battle311','BattleHostCheck295.cpp',['WOT_BATTLE295=1','WOT_ARMOR291=1','WOT_HANGAR273=1'],False)]
if PROFILE in (312,316):
    from controls312 import prepare as prepare_controls
    prepare_controls(ROOT,TMP)
    jobs.append(('controls312','ControlsHostCheck312.cpp',['WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
if PROFILE==316:
    from legacy353_fixtures import prepare as prepare_legacy
    prepare_legacy(ROOT)
    from legacy354_fixtures import prepare as prepare_legacy2
    prepare_legacy2(ROOT)
    from legacy355_fixtures import prepare as prepare_legacy3
    prepare_legacy3(ROOT)
    from frontend340 import prepare as prepare_frontend
    prepare_frontend(ROOT)
    from water361 import prepare as prepare_water
    prepare_water()
    from models361 import prepare as prepare_models
    prepare_models()
    from languages363 import prepare as prepare_languages
    prepare_languages()
    from loadouts340 import Loadouts
    if not Loadouts(ROOT).run():raise RuntimeError('Module preparation failed')
    from sounds316 import prepare as prepare_sounds
    prepare_sounds(ROOT)
    from battle316 import prepare as prepare_battle
    prepare_battle(ROOT)
    from ui316 import prepare as prepare_ui
    prepare_ui(ROOT,TMP/'ui')
    from ammo316 import prepare as prepare_ammo
    prepare_ammo(ROOT,TMP)
    jobs.append(('block316','BlockHostCheck316.cpp',['WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('user_fixes316','UserFixHostCheck316.cpp',['WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('motion316','MotionHostCheck316.cpp',['WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('outline316','OutlineHostCheck316.cpp',['WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('ground_sound316','GroundSoundHostCheck316.cpp',['WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('stock_ussr320','StockUssrHostCheck320.cpp',['WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('texture_upload320','TextureUploadHostCheck320.cpp',['WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('startup320','StartupHostCheck320.cpp',['WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('frontend340','FrontendHostCheck340.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('teams350','TeamsHostCheck350.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('feedback316','FeedbackHostCheck316.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('arcade316','ArcadeHostCheck316.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('ai351','AIHostCheck351.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('germany353','GermanyHostCheck353.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('usa354','UsaHostCheck354.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('nations355','NationsHostCheck355.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('maps356','MapsHostCheck356.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('collision359','CollisionHostCheck359.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('feedback360','FeedbackHostCheck360.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('water361','WaterPerfHostCheck361.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('languages363','LanguagesHostCheck363.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
    jobs.append(('memory364','MemoryHostCheck364.cpp',['WOT_FRONTEND340=1','WOT_TEAMS350=1','WOT_USSR320=1','WOT_BLOCK316=1','WOT_CONTROLS312=1','WOT_SETTINGS311=1','WOT_HANGAR273=1','WOT_BATTLE295=1','WOT_ARMOR291=1'],True))
lines=['@echo off',f'call "{vcvars}" >nul','if errorlevel 1 exit /b 1',f'cd /d "{TMP}"']
for name,src,defines,arg in jobs:
    sources=[R/src,R/'RsxScene.cpp',E/'Terrain.cpp',E/'TankMesh.cpp']
    exe=TMP/(name+'.exe')
    cmd='cl /nologo /std:c++17 /EHsc /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS '+ ' '.join('/D'+d for d in defines)
    if name=='memory364':cmd+=' /O2'
    cmd+=f' /I"{R}" /I"{E}" '+ ' '.join(f'"{s}"' for s in sources)+f' /Fe:"{exe}"'
    lines += [cmd,'if errorlevel 1 exit /b 1',f'"{exe}"'+(f' "{TMP}"' if arg else ''),'if errorlevel 1 exit /b 1']
lines=[line.replace('if errorlevel 1 exit /b 1','if not "%errorlevel%"=="0" exit /b 1') for line in lines]
runner=TMP/'run.cmd';runner.write_text('\n'.join(lines)+'\n',encoding='utf-8')
with (ROOT/f'Reports/stage{PROFILE}_host_tests.log').open('w',encoding='utf-8') as log:
    rc=subprocess.run(['cmd','/c',str(runner)],cwd=ROOT,stdout=log,stderr=subprocess.STDOUT).returncode
if rc:raise RuntimeError(f'C++ checks failed ({rc}); see Reports/stage{PROFILE}_host_tests.log')

# Original-asset overlay changes only its reserved rectangle, including alpha.
out=TMP/'atlas';out.mkdir(exist_ok=True)
src=ROOT/'PS3Native/WoTLegacy/Build/RSX300/package_assets/USRDIR/Runtime/hud26_a128.hbtx'
before=src.read_bytes();(out/src.name).write_bytes(before)
prepare(ROOT,out,report_name=f'settings{PROFILE}_test_conversion.json');after=(out/src.name).read_bytes()
assert len(before)==len(after) and before[:8]==after[:8]
with zipfile.ZipFile(ROOT/'OriginProject/WorldOfTanks/Client_0.8.2/res/packages/gui.pkg') as z:
    import io
    icon=Image.open(io.BytesIO(z.read('gui/maps/icons/buttons/settings.png'))).convert('RGBA')
atlas=Image.frombytes('RGBA',(512,512),after[8:]);assert atlas.crop(BOX).tobytes()==icon.tobytes()
for y in range(512):
    start=8+y*512*4
    if BOX[1]<=y<BOX[3]:
        assert before[start:start+BOX[0]*4]==after[start:start+BOX[0]*4]
        assert before[start+BOX[2]*4:start+512*4]==after[start+BOX[2]*4:start+512*4]
    else:assert before[start:start+512*4]==after[start:start+512*4]
prepare(ROOT,out,report_name=f'settings{PROFILE}_test_conversion.json');assert (out/src.name).read_bytes()==after
baseline=json.loads((ROOT/'Reports/stage301_baseline.json').read_text(encoding='utf-8'))['pkg']
with (ROOT/baseline['path']).open('rb') as f:assert hashlib.file_digest(f,'sha256').hexdigest()==baseline['sha256']
with (ROOT/f'Reports/stage{PROFILE}_host_tests.log').open('a',encoding='utf-8') as log:log.write('PASS original icon alpha, unchanged atlas outside reserved cells, idempotence and baseline PKG SHA256\n')
if PROFILE==316:
    from test_ui316 import check
    check(ROOT,TMP)
print(f'PASS profile {PROFILE}: settings/menu/audio, session/loading/battle, original atlas, baseline PKG'+(', controls/camera' if PROFILE in (312,316) else '')+(', progress/flow/30FPS/original UI' if PROFILE==316 else ''))
