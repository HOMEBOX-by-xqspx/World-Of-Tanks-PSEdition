"""Stage optional XMB media without changing source files or SDK defaults."""
from pathlib import Path
import shutil
import struct

MEDIA = ('ICON0.PNG', 'PIC1.PNG', 'SND0.AT3')

def stage_artwork(root, overlay):
    source = Path(root) / 'PKGpng'
    overlay = Path(overlay)
    overlay.mkdir(parents=True, exist_ok=True)
    files = {}
    if source.is_dir():
        for p in source.iterdir():
            name = p.name.upper()
            if p.is_file() and name in MEDIA:
                if name in files:
                    raise ValueError(f'Duplicate artwork name: {name}')
                files[name] = p
    # Validate before touching previous staging files.
    for name, p in files.items():
        if p.stat().st_size == 0:
            raise ValueError(f'Empty PKG artwork: {p}')
        if name.endswith('.PNG'):
            with p.open('rb') as f:
                h = f.read(24)
            if len(h)!=24 or h[:8]!=b'\x89PNG\r\n\x1a\n' or h[12:16]!=b'IHDR':
                raise ValueError(f'Not a PNG image: {p}')
            wh=struct.unpack('>II',h[16:24])
            if not all(wh): raise ValueError(f'Invalid PNG dimensions: {p}')
            expected=(320,176) if name=='ICON0.PNG' else (1920,1080)
            if wh!=expected: print(f'PKG artwork warning: {name} is {wh[0]}x{wh[1]}, recommended {expected[0]}x{expected[1]}',flush=True)
        else:
            with p.open('rb') as f: head=f.read(12)
            if not (head.startswith(b'RIFF') and head[8:12]==b'WAVE'):
                print(f'PKG artwork warning: {name}: ATRAC3 RIFF/WAVE format not confirmed',flush=True)
    for name in MEDIA:
        dest=overlay/name
        if name in files:
            shutil.copy2(files[name],dest)
            print(f'PKG artwork: {files[name]} -> {dest} ({dest.stat().st_size} bytes)',flush=True)
        else:
            if dest.is_file(): dest.unlink()
            print(f'PKG artwork: {name} absent; '+('SDK default icon' if name=='ICON0.PNG' else 'not included'),flush=True)
    return sorted(files)
