"""Select original CTF spawn transforms and stock IS motion data, without world rebaking."""
import hashlib
import json
import math
import re
import sys
import zipfile
import xml.etree.ElementTree as ET
from pathlib import Path


def prepare(root):
    root = Path(root)
    sys.path.insert(0, str(root/'Tools/WoTAssetConverter'))
    from decode import packed
    archive = root/'OriginProject/WorldOfTanks/Client_0.8.2/res/packages/11_murovanka.pkg'
    vehicle = root/'OriginProject/WorldOfTanks/Client_0.8.2/res/scripts/item_defs/vehicles/ussr/is.xml'
    def xml(data):
        return ET.fromstring(packed(data) if data[:4] == b'EN\xa1b' else data)
    teams = {1: [], 2: []}
    sources = []
    with zipfile.ZipFile(archive) as z:
        for name in sorted(n for n in z.namelist() if n.endswith('.chunk')):
            raw = z.read(name)
            tree = xml(raw)
            points = [n for n in tree.findall('UserDataObject')
                      if n.findtext('type') == 'SpawnPoint' and int(n.findtext('visibilityMask')) & 1]
            if not points:
                continue
            dest = root/'OriginProject/WorldOfTanks/Extracted'/name
            dest.parent.mkdir(parents=True, exist_ok=True)
            if not dest.exists() or dest.read_bytes() != raw:
                dest.write_bytes(raw)
            sources.append({'entry': name, 'sha256': hashlib.sha256(raw).hexdigest()})
            chunk = Path(name).name
            def signed(s):
                v = int(s, 16)
                return v-65536 if v >= 32768 else v
            cx, cz = signed(chunk[:4])*100, signed(chunk[4:8])*100
            for n in points:
                a = [float(v) for v in n.findtext('transform').split()]
                team = int(n.findtext('properties/team'))
                assert len(a) == 12 and all(math.isfinite(v) for v in a) and team in teams
                # BigWorld row-vector local +Z becomes native (sin(yaw),cos(yaw)).
                teams[team].append([cx+a[9], cz+a[11], math.atan2(a[6], a[8])])
    assert len(teams[1]) == len(teams[2]) == 30
    tree = xml(vehicle.read_bytes())
    chassis = tree.find('chassis/IS-1')
    pitch = [float(v) for v in tree.findtext('hull/swinging/pitchParams').split()]
    values = {'Forward': float(tree.findtext('speedLimits/forward'))/3.6,
              'Reverse': float(tree.findtext('speedLimits/backward'))/3.6,
              'Traverse': math.radians(float(chassis.findtext('rotationSpeed'))),
              'MaxClimb': math.radians(float(chassis.findtext('maxClimbAngle'))),
              'TrackScale': -float(chassis.findtext('tracks/textureScale')),
              'Spring': pitch[1], 'Damping': 2*pitch[2]*math.sqrt(pitch[1]),
              'Impulse': float(tree.findtext('hull/swinging/sensitivityToImpulse'))}
    assert all(math.isfinite(v) and v > 0 for v in values.values())
    header = ['#pragma once', '// Generated from original Murovanka CTF SpawnPoint transforms and stock IS-1.',
              'struct BattleData316 {', ' struct Spawn {float x,z,yaw;};']
    header += [f' static constexpr float {k}={v:.9f}f;' for k, v in values.items()]
    for team in (1, 2):
        header.append(f' static const Spawn* team{team}(){{static const Spawn p[]={{')
        header += ['  {'+','.join(f'{v:.9f}f' for v in p)+'},' for p in teams[team]]
        header.append(' };return p;}')
    header += [' static constexpr unsigned Count=30;', '};', '']
    dest = root/'PS3Native/WoTLegacy/Renderer/BattleData316.hpp'
    data = '\n'.join(header)
    if not dest.exists() or dest.read_text(encoding='utf-8') != data:
        dest.write_text(data, encoding='utf-8')
    report = {'map': str(archive.relative_to(root)), 'mode': 'ctf', 'visibility_bit': 1,
              'source_chunks': sources, 'teams': teams, 'stock_is': values,
              'vehicle_source': str(vehicle.relative_to(root)), 'vehicle_sha256': hashlib.sha256(vehicle.read_bytes()).hexdigest(),
              'adaptation': 'Native damped spring uses original stiffness and damping-ratio fields; acceleration/traction/recoil are native approximations, not the proprietary engine.'}
    from chat350 import prepare as prepare_chat
    chat=prepare_chat(root)
    report['bot_names']={'source':chat['source'],'sha256':chat['sha256'],'names':chat['names']}
    (root/'Reports/battle316_sources.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    return report
