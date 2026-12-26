#!/usr/bin/env python3
"""Madora Shop catalog and PortMaster installation bridge."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import urllib.request

URL = "https://github.com/PortsMaster/PortMaster-New/releases/latest/download/ports.json"

def write(path, text):
    temp = path.with_suffix(path.suffix + ".new")
    temp.write_text(text, encoding="utf-8")
    os.replace(temp, path)

def clean(value):
    return " ".join(str(value or "").split()).replace("\t", " ")

def main():
    root = Path(sys.argv[1])
    action = sys.argv[2]
    root.mkdir(parents=True, exist_ok=True)
    status = root / "status.txt"
    try:
        write(status, "busy\n" + ("Consultando catálogo" if action == "catalog" else "Instalando con PortMaster") + "\n")
        if action == "catalog":
            req = urllib.request.Request(URL, headers={"User-Agent": "Madora-Shop"})
            with urllib.request.urlopen(req, timeout=45) as response:
                data = json.load(response)
            rows = []
            for key, record in data.get("ports", {}).items():
                if not isinstance(record, dict) or not key.endswith(".zip") or "/" in key or "\\" in key:
                    continue
                attr = record.get("attr") or {}
                rows.append((clean(key), clean(attr.get("title") or key), clean(attr.get("desc")),
                             clean(attr.get("availability")), clean(attr.get("inst")), clean((record.get("source") or {}).get("size"))))
            if not rows:
                raise ValueError("Catálogo vacío")
            rows.sort(key=lambda row: row[1].casefold())
            write(root / "catalog.tsv", "".join("\t".join(row) + "\n" for row in rows))
            write(status, "ok\nCatálogo actualizado\n")
        elif action == "install":
            name = sys.argv[3]
            valid = {line.split("\t", 1)[0] for line in (root / "catalog.tsv").read_text(encoding="utf-8").splitlines()}
            if name not in valid:
                raise ValueError("Port fuera del catálogo")
            candidates = [Path("/opt/system/Tools/PortMaster/harbourmaster"), Path("/opt/tools/PortMaster/harbourmaster")]
            for base in (Path(sys.argv[4]), Path("/roms"), Path("/roms2")):
                candidates.append(base / "ports" / "PortMaster" / "harbourmaster")
            cli = next((str(p) for p in candidates if p.is_file() and os.access(p, os.X_OK)), None) or shutil.which("harbourmaster")
            if not cli:
                raise ValueError("PortMaster no está instalado")
            with (root / "install.log").open("w", encoding="utf-8") as log:
                result = subprocess.run([cli, "install", "pm/" + name], stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT)
            if result.returncode:
                raise ValueError("PortMaster no pudo instalar el port. Revisa install.log")
            write(status, "ok\nPort instalado. Actualiza la biblioteca.\n")
        else:
            raise ValueError("Acción desconocida")
    except Exception as exc:
        write(status, "error\n" + clean(exc) + "\n")
        return 1
    return 0

if __name__ == "__main__":
    sys.exit(main())
