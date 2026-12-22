#!/usr/bin/env python3
"""Check the official PortMaster catalog without opening its graphical app."""

import datetime as dt
import hashlib
import json
import os
import pathlib
import subprocess
import sys
import time
import urllib.error
import urllib.request


CATALOG_URL = "https://github.com/PortsMaster/PortMaster-New/releases/latest/download/ports.json"
CHECK_INTERVAL = 6 * 60 * 60
MAX_NAMES = 3


def clean_name(value):
    value = str(value or "").strip().casefold()
    if value.endswith(".zip"):
        value = value[:-4]
    return value


def title_for(record, fallback):
    attr = record.get("attr") if isinstance(record, dict) else {}
    if isinstance(attr, dict):
        title = str(attr.get("title") or "").replace("\n", " ").strip()
        if title:
            return title
    return fallback


def read_installed_ports(roots):
    installed = {}
    for root in roots:
        ports_dir = root / "ports"
        if not ports_dir.is_dir():
            continue
        candidates = list(ports_dir.glob("*/.port.json")) + list(ports_dir.glob("*/port.json"))
        for path in candidates:
            try:
                info = json.loads(path.read_text(encoding="utf-8", errors="replace"))
            except (OSError, ValueError):
                continue
            if not isinstance(info, dict):
                continue
            name = clean_name(info.get("name")) or clean_name(path.parent.name)
            status = info.get("status")
            if not isinstance(status, dict):
                continue
            installed_md5 = str(status.get("md5") or "").strip().lower()
            if name and installed_md5:
                installed[name] = {
                    "md5": installed_md5,
                    "title": title_for(info, path.parent.name),
                }
    return installed


def refresh_harbourmaster(roots):
    """Refresh PortMaster's own source cache through its non-graphical CLI."""
    candidates = [
        pathlib.Path("/opt/system/Tools/PortMaster/harbourmaster"),
        pathlib.Path("/opt/tools/PortMaster/harbourmaster"),
    ]
    for root in roots:
        candidates.append(root / "ports" / "PortMaster" / "harbourmaster")
    for command in candidates:
        if command.is_file() and os.access(command, os.X_OK):
            try:
                subprocess.run([str(command), "--quiet", "update"],
                               stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                               stderr=subprocess.DEVNULL, timeout=50, check=False)
            except (OSError, subprocess.TimeoutExpired):
                pass
            return


def catalog_records(document):
    ports = document.get("ports") if isinstance(document, dict) else None
    if not isinstance(ports, dict) or not ports:
        raise ValueError("El catálogo de PortMaster no contiene ports válidos.")
    records = {}
    for filename, record in ports.items():
        if not isinstance(record, dict):
            continue
        source = record.get("source")
        if not isinstance(source, dict):
            source = {}
        package_id = clean_name(filename)
        if not package_id:
            continue
        records[package_id] = {
            "md5": str(source.get("md5") or "").strip().lower(),
            "date_added": str(source.get("date_added") or ""),
            "date_updated": str(source.get("date_updated") or ""),
            "title": title_for(record, package_id),
        }
    if not records:
        raise ValueError("El catálogo de PortMaster está vacío.")
    return records


def read_cache(path):
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
        if isinstance(value, dict) and isinstance(value.get("ports"), dict):
            return value
    except (OSError, ValueError):
        pass
    return {"checked_at": 0, "etag": "", "ports": {}}


def atomic_json(path, value):
    temp = path.with_suffix(path.suffix + ".new")
    temp.write_text(json.dumps(value, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    os.replace(temp, path)


def write_status(path, status, message="", event_id="", counts=(0, 0, 0)):
    new_count, changed_count, installed_count = counts
    safe_message = " ".join(str(message).replace("\t", " ").splitlines()).strip()
    content = "\n".join((status, safe_message, event_id, str(new_count), str(changed_count), str(installed_count))) + "\n"
    temp = path.with_suffix(path.suffix + ".new")
    temp.write_text(content, encoding="utf-8")
    os.replace(temp, path)


def fetch_catalog(etag):
    headers = {"User-Agent": "Madora-OS-3-PITAYA", "Accept": "application/json"}
    if etag:
        headers["If-None-Match"] = etag
    request = urllib.request.Request(CATALOG_URL, headers=headers)
    try:
        with urllib.request.urlopen(request, timeout=30) as response:
            payload = response.read()
            return json.loads(payload.decode("utf-8")), response.headers.get("ETag", etag), payload
    except urllib.error.HTTPError as exc:
        if exc.code == 304:
            return None, etag, None
        raise


def main():
    roms_root = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "/roms")
    force = "--force" in sys.argv[2:]
    state_dir = roms_root / "madora"
    state_dir.mkdir(parents=True, exist_ok=True)
    cache_path = state_dir / "portmaster-catalog-cache.json"
    status_path = state_dir / "portmaster-check.txt"
    cache = read_cache(cache_path)
    now = int(time.time())
    if not force and now - int(cache.get("checked_at", 0) or 0) < CHECK_INTERVAL and status_path.is_file():
        return 0

    try:
        roots = [roms_root, pathlib.Path("/roms"), pathlib.Path("/roms2")]
        refresh_harbourmaster(roots)
        document, etag, payload = fetch_catalog(str(cache.get("etag") or ""))
        if document is None:
            document = {"ports": {}}
            cached_records = cache.get("ports")
            if not isinstance(cached_records, dict) or not cached_records:
                raise ValueError("GitHub indicó que el catálogo no cambió, pero falta la copia local.")
            records = cached_records
        else:
            records = catalog_records(document)
        previous = cache.get("ports") if isinstance(cache.get("ports"), dict) else {}
        first_run = not bool(previous)

        new_ids = []
        changed_ids = []
        for package_id, record in records.items():
            old = previous.get(package_id)
            if not isinstance(old, dict):
                if not first_run:
                    new_ids.append(package_id)
            elif record.get("md5") and old.get("md5") and record["md5"] != old["md5"]:
                changed_ids.append(package_id)

        if first_run:
            cutoff = (dt.datetime.now(dt.timezone.utc).date() - dt.timedelta(days=14)).isoformat()
            new_ids = [package_id for package_id, record in records.items() if record.get("date_added", "") >= cutoff]

        installed = read_installed_ports(roots)
        installed_updates = []
        for package_id, local in installed.items():
            remote = records.get(package_id)
            if remote and remote.get("md5") and remote["md5"] != local["md5"]:
                installed_updates.append((remote.get("title") or local["title"], package_id))
        installed_updates.sort(key=lambda row: row[0].casefold())

        new_titles = sorted((records[key].get("title") or key for key in new_ids), key=str.casefold)
        changed_titles = sorted((records[key].get("title") or key for key in changed_ids), key=str.casefold)
        installed_titles = [title for title, _ in installed_updates]
        pieces = []
        if installed_titles:
            shown = ", ".join(installed_titles[:MAX_NAMES])
            remainder = len(installed_titles) - MAX_NAMES
            if remainder > 0:
                shown += f" y {remainder} más"
            pieces.append(f"PortMaster: hay {len(installed_titles)} actualización(es) de ports instalados: {shown}.")
        if new_titles:
            shown = ", ".join(new_titles[:MAX_NAMES])
            remainder = len(new_titles) - MAX_NAMES
            if remainder > 0:
                shown += f" y {remainder} más"
            pieces.append(f"Llegaron {len(new_titles)} ports nuevos al catálogo oficial: {shown}.")
        if changed_titles and not installed_titles:
            pieces.append(f"El catálogo oficial actualizó {len(changed_titles)} ports. Abre PortMaster para revisar novedades.")

        if pieces:
            message = " ".join(pieces)
            event_parts = ["new:" + ",".join(sorted(new_ids)), "changed:" + ",".join(sorted(changed_ids)),
                           "installed:" + ",".join(sorted(package_id for _, package_id in installed_updates))]
            event_id = hashlib.sha256("|".join(event_parts).encode("utf-8")).hexdigest()[:20]
        else:
            message = f"PortMaster revisado: {len(records)} ports en el catálogo; no hay actualizaciones pendientes de tus ports."
            event_id = ""

        cached_ports = {key: {"md5": value.get("md5", ""), "date_added": value.get("date_added", ""),
                              "date_updated": value.get("date_updated", ""), "title": value.get("title", key)}
                        for key, value in records.items()}
        atomic_json(cache_path, {"checked_at": now, "etag": etag, "ports": cached_ports})
        write_status(status_path, "ok", message, event_id, (len(new_ids), len(changed_ids), len(installed_updates)))
        return 0
    except Exception as exc:
        write_status(status_path, "offline", f"No se pudo revisar PortMaster en GitHub: {exc}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
