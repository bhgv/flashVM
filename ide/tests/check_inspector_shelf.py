# Copyright (c) 2026 bhgv
"""Check both languages and the compiled AS3 inspector shelf bindings.
Проверить оба языка и привязки полки инспекторов, включённые в сборку AS3.
"""
from pathlib import Path
import re
from xml.etree import ElementTree

SOURCE = Path(__file__).resolve().parents[1] / "as3"  # EN/RU: AS3 inputs / исходники AS3.


# EN: Require distinct labels among siblings. Check button rows and collect nested actions.
# RU: Проверить уникальность соседних подписей, строки кнопок и вложенные команды.
def commands(profile, root, depth=0):
    if not 1 <= len(root) <= 14 or depth > 4:
        raise ValueError(f"{profile}: invalid debugger menu dimensions")
    actions = set()
    for attribute in ("label", "label_ru"):
        labels = [item.get(attribute, "").strip() for item in root if item.tag != "row"]
        if "" in labels or len(set(labels)) != len(labels):
            raise ValueError(f"{profile}: missing or duplicate {attribute}")
    for item in root:
        if item.tag == "menu":
            actions.update(commands(profile, item, depth + 1))
        elif item.tag == "row" and 1 <= len(item) <= 4 and all(child.tag != "row" for child in item):
            actions.update(commands(profile, item, depth))
        elif item.tag == "command" and len(item) == 0 and item.get("action"):
            if item.get("action") in actions:
                raise ValueError(f"{profile}: duplicate command {item.get('action')}")
            actions.add(item.attrib["action"])
        else:
            raise ValueError(f"{profile}: invalid debugger control")
    return actions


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
    available = set().union(*(commands(profile, ElementTree.parse(SOURCE / "shelf" / (profile + ".xml")).getroot())
                              for profile in profiles))
    if len(set(actions)) != len(actions) or available != set(actions):
        raise ValueError(f"duplicate or unmatched inspector bindings: {available ^ set(actions)}")
    print(f"PASS {len(profiles)} bilingual inspector profiles, {len(actions)} distinct actions")


if __name__ == "__main__":
    main()
