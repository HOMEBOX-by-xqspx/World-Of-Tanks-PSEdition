"""Targeted native memory regression. No asset conversion or packaging."""
from pathlib import Path
import os
import subprocess

ROOT = Path(__file__).resolve().parents[2]
TMP = ROOT / 'Temp/memory364_tests'
TMP.mkdir(parents=True, exist_ok=True)
renderer = ROOT / 'PS3Native/WoTLegacy/Renderer'
engine = ROOT / 'PS3Native/WoTLegacy/Engine'
vswhere = Path(os.environ.get('ProgramFiles(x86)', 'C:/Program Files (x86)')) / 'Microsoft Visual Studio/Installer/vswhere.exe'
vs = Path(subprocess.check_output([str(vswhere), '-latest', '-products', '*', '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath'], text=True).strip())
defines = ['WOT_FRONTEND340', 'WOT_TEAMS350', 'WOT_USSR320', 'WOT_BLOCK316', 'WOT_CONTROLS312', 'WOT_SETTINGS311', 'WOT_HANGAR273', 'WOT_BATTLE295', 'WOT_ARMOR291']
sources = [renderer / 'MemoryHostCheck364.cpp', renderer / 'RsxScene.cpp', engine / 'Terrain.cpp', engine / 'TankMesh.cpp']
exe = TMP / 'memory364.exe'
compile_cmd = 'cl /nologo /std:c++17 /EHsc /utf-8 /O2 /W3 /D_CRT_SECURE_NO_WARNINGS '
compile_cmd += ' '.join('/D' + name + '=1' for name in defines)
compile_cmd += f' /I"{renderer}" /I"{engine}" ' + ' '.join(f'"{s}"' for s in sources) + f' /Fe:"{exe}"'
runner = TMP / 'run.cmd'
runner.write_text('\n'.join(['@echo off', f'call "{vs / "VC/Auxiliary/Build/vcvars64.bat"}" >nul', 'if errorlevel 1 exit /b 1', f'cd /d "{TMP}"', compile_cmd, 'if errorlevel 1 exit /b 1', f'"{exe}" "{TMP}"', 'exit /b %errorlevel%']) + '\n', encoding='utf-8')
log = ROOT / 'Reports/stage316_memory364_host.log'
with log.open('w', encoding='utf-8') as output:
    result = subprocess.run(['cmd', '/c', str(runner)], cwd=ROOT, stdout=output, stderr=subprocess.STDOUT)
print(f'Memory364 host exit={result.returncode}; log={log}', flush=True)
raise SystemExit(result.returncode)
