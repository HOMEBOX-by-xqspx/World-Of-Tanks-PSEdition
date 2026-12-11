from pathlib import Path
from collections import Counter
import json
import zipfile

root = Path(__file__).resolve().parent.parent
client = root / "OriginProject/WorldOfTanks/Client_0.8.2"
files = sorted(p for p in client.rglob("*") if p.is_file())
report = {
    "expected_version": "0.8.2",
    "version_verified": False,
    "file_count": len(files),
    "total_bytes": sum(p.stat().st_size for p in files),
    "executables": [p.relative_to(client).as_posix() for p in files if p.name.lower() == "worldoftanks.exe"],
    "resource_directories": [p.relative_to(client).as_posix() for p in client.rglob("res") if p.is_dir()],
    "extensions": dict(Counter(p.suffix.lower() or "[none]" for p in files)),
    "version_files": [],
    "packages": [],
}
for p in files:
    rel = p.relative_to(client).as_posix()
    if p.name.lower() in {"version.xml", "version.txt"}:
        report["version_files"].append({"path": rel, "content": p.read_bytes()[:4096].decode("utf-8", errors="replace")})
    if p.suffix.lower() == ".pkg":
        info = {"path": rel, "bytes": p.stat().st_size, "zip_readable": False}
        try:
            with zipfile.ZipFile(p) as z:
                entries = z.infolist()
                info.update(zip_readable=True, entries=len(entries), extensions=dict(Counter(Path(e.filename).suffix.lower() for e in entries if not e.is_dir())), sample=[e.filename for e in entries[:12]] )
        except (OSError, zipfile.BadZipFile, NotImplementedError) as exc:
            info["note"] = str(exc)
        report["packages"].append(info)
report["status"] = "inventory_ready" if files else "client_missing"
out = root / "Reports/client_inventory.json"
out.parent.mkdir(exist_ok=True)
out.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
print("Status:", report["status"])
print("Files:", len(files), "Packages:", len(report["packages"]))
print("Report: Reports/client_inventory.json")
