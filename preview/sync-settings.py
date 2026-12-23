"""Export the visible settings labels from the native settings definitions."""
import json
import re
from pathlib import Path

root = Path(__file__).resolve().parent.parent
source = (root / "src/ui/SettingsView.hpp").read_text(encoding="utf-8")
groups = {}
for match in re.finditer(r'SettingCategory\s+(\w+)\{"([^"]+)",\s*"([^"]+)"', source):
    variable, key, title = match.groups()
    groups[variable] = {"id": key, "title": title, "options": []}
for line in source.splitlines():
    match = re.search(r'(\w+)\.options\.push_back\(\{"([^"]+)",\s*"([^"]+)"', line)
    if not match:
        match = re.search(r'addSaved(?:Toggle|Cycle)\((\w+),\s*"([^"]+)",\s*"([^"]+)"', line)
    if match and match[1] in groups:
        groups[match[1]]["options"].append({"id": match[2], "label": match[3]})
for category in groups.values():
    for other in groups.values():
        if other["id"] == category["id"]:
            break
order = ["display", "network", "controllers", "ui", "portmaster", "emulators", "games", "tools", "system", "quit"]
by_id = {group["id"]: group for group in groups.values()}
for dest, sources in {"display":["sound"], "ui":["lockscreen","account"], "system":["advanced"], "games":["collections","scraper"]}.items():
    if dest in by_id:
        for source_id in sources:
            if source_id in by_id:
                by_id[dest]["options"].extend(by_id[source_id]["options"])
titles = {"display":"Pantalla y audio", "network":"Red y Wi-Fi", "controllers":"Controles", "ui":"Personalización", "portmaster":"PortMaster y ports", "games":"Más ajustes", "tools":"Ajustes dArkOS", "system":"Sistema", "quit":"Apagado"}
for key, title in titles.items():
    if key in by_id: by_id[key]["title"] = title
output = [by_id[key] for key in order if key in by_id]
(root / "preview/settings.json").write_text(json.dumps(output, ensure_ascii=False, indent=2), encoding="utf-8")
