# Copyright (c) 2026 bhgv
"""Check both languages and the compiled AS3 inspector shelf bindings.
Проверить оба языка и привязки полки инспекторов, включённые в сборку AS3.
"""
from pathlib import Path
import re
from xml.etree import ElementTree

SOURCE = Path(__file__).resolve().parents[1] / "as3"  # EN/RU: AS3 inputs / исходники AS3.


# EN: Require each translated command to have a distinct label and fit its visible column.
# RU: Проверить различимость переведённых подписей и размещение команд в видимой колонке.
def commands(profile):
    root = ElementTree.parse(SOURCE / "shelf" / (profile + ".xml")).getroot()
    if root.tag != "shelf" or not 1 <= len(root) <= 14:
        raise ValueError(f"{profile}: expected one to fourteen button rows")
    if any(item.tag != "command" for item in root):
        raise ValueError(f"{profile}: expected direct commands")
    for attribute in ("action", "label", "label_ru"):
        values = {item.get(attribute, "").strip() for item in root}
        if "" in values or len(values) != len(root):
            raise ValueError(f"{profile}: missing or duplicate {attribute}")
    return {item.attrib["action"] for item in root}


# EN: Compare all debugger descriptors against the build manifest and the actual handler table.
# RU: Сопоставить описания отладчика со списком сборки и фактической таблицей обработчиков.
def main():
    profiles = {path.stem for path in (SOURCE / "shelf").glob("debug-*.xml")}
    manifest = (SOURCE / "build.b").read_text(encoding="utf-8")
    compiled = set(re.findall(r'"(debug-[a-z-]+)"', manifest))
    if compiled != profiles or not profiles:
        raise ValueError(f"unmatched debugger profiles: {compiled ^ profiles}")
    handler = (SOURCE / "InspectorShelf.as3").read_text(encoding="utf-8")
    actions = re.findall(r'\["([a-z-]+)", [0-9]+, (?:true|false), (?:true|false)\]', handler)
    available = set().union(*(commands(profile) for profile in profiles))
    if len(set(actions)) != len(actions) or available != set(actions):
        raise ValueError(f"duplicate or unmatched inspector bindings: {available ^ set(actions)}")
    print(f"PASS {len(profiles)} bilingual inspector profiles, {len(actions)} distinct actions")


if __name__ == "__main__":
    main()
