"""Organize only the generated stage316 overlay; originals/old builds stay intact."""
from pathlib import Path
import json

def category(name):
    ext=Path(name).suffix
    if ext in ('.hbtx','.hbar'):return 'Texture'
    if ext=='.hba':return 'Sound'
    if ext in ('.hbm','.hbe','.htr'):return 'Model'
    if ext=='.hbw':return 'Map'
    if ext in ('.vpo','.fpo'):return 'Shader'
    return 'Data'

def prepared(root,name):
    root=Path(root);flat=root/'Runtime'/name
    return flat if flat.is_file() else root/category(name)/name

def organize(project,root):
    root=Path(root).resolve();build=Path(project)/'PS3Native/WoTLegacy/Build/RSX316';allowed={(build/'package_assets/USRDIR').resolve(),(build/'pkg/USRDIR').resolve()}
    if root not in allowed:raise ValueError('Unexpected generated overlay root')
    for name in ('Model','Texture','Sound','Map','Data','Shader','Save','Log'):(root/name).mkdir(parents=True,exist_ok=True)
    flat=root/'Runtime'
    if flat.exists():
        for p in flat.iterdir():
            if not p.is_file():raise ValueError('Unexpected runtime directory: '+str(p))
            dest=root/category(p.name)/p.name
            if dest.parent.parent!=root:raise ValueError('Invalid destination')
            p.replace(dest)
        flat.rmdir()
    files={d:sorted(p.relative_to(root/d).as_posix() for p in (root/d).rglob('*') if p.is_file()) for d in ('Model','Texture','Sound','Map','Data','Shader')}
    if root==(build/'package_assets/USRDIR').resolve():
        (Path(project)/'Reports/runtime316_layout.json').write_text(json.dumps(files,indent=2),encoding='utf-8')
        for report,name in (('controls312_conversion.json','controls312.hbc'),('ui316_conversion.json','hud26_a128.hbtx')):
            path=Path(project)/'Reports'/report
            if path.is_file():
                record=json.loads(path.read_text(encoding='utf-8'))
                record['destination']=str(root/category(name)/name)
                path.write_text(json.dumps(record,indent=2),encoding='utf-8')
    return {d:len(names) for d,names in files.items()}
